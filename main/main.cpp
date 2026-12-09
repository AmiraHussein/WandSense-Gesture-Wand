#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "edge-impulse-sdk/classifier/ei_run_classifier.h"

// accel.h is a C header: extern "C" keeps the C names of accel_init and accel_read
extern "C" {
#include "accel.h"
}

// Chosen from the live test: README.md, Live test: threshold selection.
// Change it only in a commit that updates that table.
#define CONFIDENCE_THRESHOLD 0.80f

#define I2C_SDA_GPIO 8
#define I2C_SCL_GPIO 9

// Live sampling: the same values as the impulse (README.md, Pipeline contract)
#define SAMPLE_HZ 100
#define WINDOW_MS 2000
#define WINDOW_SAMPLES (SAMPLE_HZ * WINDOW_MS / 1000)   // 200 samples per axis
#define AXES 3                                          // x, y, z
#define WINDOW_VALUES (WINDOW_SAMPLES * AXES)           // 600 floats
#define SAMPLE_PERIOD_MS (1000 / SAMPLE_HZ)             // 10 ms

// Pipeline contract: the exported model must expect exactly this
static_assert(EI_CLASSIFIER_RAW_SAMPLE_COUNT == 200, "Window must be 200 samples per axis");
static_assert(EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME == 3, "Axes must be x, y, z");
static_assert(EI_CLASSIFIER_LABEL_COUNT == 3, "Labels must be circle, idle, wave");
static_assert(WINDOW_SAMPLES == EI_CLASSIFIER_RAW_SAMPLE_COUNT, "WINDOW_SAMPLES must match the impulse window");
static_assert(SAMPLE_HZ == (int)EI_CLASSIFIER_FREQUENCY, "SAMPLE_HZ must match the impulse frequency");
static_assert(WINDOW_VALUES == EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, "One window must fill the model input");
static_assert((SAMPLE_PERIOD_MS * configTICK_RATE_HZ) % 1000 == 0, "The sample period must be a whole number of ticks");

typedef struct {
    float *buf;        // the full buffer
    int64_t fill_us;   // time it took to fill it
} window_msg_t;

// The sampler fills one buffer while the other is classified
static float s_window[2][WINDOW_VALUES];
static QueueHandle_t s_window_queue;   // length 1: xQueueOverwrite keeps the newest window
static volatile uint32_t s_read_errors = 0;

static void sampler_task(void *arg)
{
    int n = 0;             // samples in this window
    int write_index = 0;   // the buffer being filled: 0 or 1
    float x = 0, y = 0, z = 0;
    TickType_t last_wake = xTaskGetTickCount();
    int64_t start_us = esp_timer_get_time();

    while (true) {
        // Wake exactly every 10 ms, counted from the last wake, not from now
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SAMPLE_PERIOD_MS));

        // A failed read keeps x, y, z from the last sample, so the timing stays exact
        if (accel_read(&x, &y, &z) != ESP_OK) { s_read_errors++; }

        float *buf = s_window[write_index];
        buf[n * AXES + 0] = x;
        buf[n * AXES + 1] = y;
        buf[n * AXES + 2] = z;
        n++;

        if (n == WINDOW_SAMPLES) {
            int64_t now = esp_timer_get_time();
            window_msg_t msg = { buf, now - start_us };
            xQueueOverwrite(s_window_queue, &msg);
            write_index = 1 - write_index;
            n = 0;
            start_us = now;
        }
    }
}

static void inference_task(void *arg)
{
    window_msg_t msg;
    unsigned id = 0;

    while (true) {
        if (xQueueReceive(s_window_queue, &msg, portMAX_DELAY) != pdTRUE) { continue; }
        id++;

        // Expected: 200 samples in 2000 ms. Same limit as the forwarder check: 97 to 103 Hz
        float fill_ms = msg.fill_us / 1000.0f;
        float rate_hz = WINDOW_SAMPLES * 1000.0f / fill_ms;
        bool rate_ok = rate_hz >= SAMPLE_HZ - 3 && rate_hz <= SAMPLE_HZ + 3;
        printf("RATE,%.1f,%.1f,%s\n", fill_ms, rate_hz, rate_ok ? "ok" : "CHECK_RATE");

        signal_t signal;
        int err = numpy::signal_from_buffer(msg.buf, WINDOW_VALUES, &signal);
        if (err != 0) {
            printf("LOG,%u,error,%d\n", id, err);
            continue;
        }

        ei_impulse_result_t result = {};
        int64_t t0 = esp_timer_get_time();
        EI_IMPULSE_ERROR res = run_classifier(&signal, &result, false);
        int64_t total_us = esp_timer_get_time() - t0;
        if (res != EI_IMPULSE_OK) {
            printf("LOG,%u,error,%d\n", id, (int)res);
            continue;
        }

        // The LOG columns assume the label order circle, idle, wave
        if (id == 1 && (strcmp(result.classification[0].label, "circle") != 0 ||
                        strcmp(result.classification[1].label, "idle") != 0 ||
                        strcmp(result.classification[2].label, "wave") != 0)) {
            printf("LOG,%u,error,label order\n", id);
            continue;
        }

        size_t best = 0;
        for (size_t i = 1; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
            if (result.classification[i].value > result.classification[best].value) { best = i; }
        }
        float best_value = result.classification[best].value;

        // Confidence is a fraction from 0 to 1, the same scale as the scores
        const char *prediction = (best_value < CONFIDENCE_THRESHOLD)
                                     ? "uncertain" : result.classification[best].label;

        printf("TIME,%d,%d,%lld\n", (int)result.timing.dsp, (int)result.timing.classification, (long long)total_us);
        printf("LOG,%u,%s,%.2f,%.2f,%.2f,%.2f,%d,%d,%lld\n", id, prediction, best_value,
               result.classification[0].value, result.classification[1].value,
               result.classification[2].value, (int)result.timing.dsp_us,
               (int)result.timing.classification_us, (long long)total_us);
        printf("MEM,%u,%u,%u\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT),
               (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT),
               (unsigned)uxTaskGetStackHighWaterMark(NULL));
    }
}

// ESP-IDF startup code is C and calls app_main by this exact name:
// extern "C" stops C++ from changing (mangling) the name
extern "C" void app_main(void)
{
    printf("WandSense: %d labels, %d values per window\n",
           EI_CLASSIFIER_LABEL_COUNT, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE);
    printf("WandSense: CONFIDENCE_THRESHOLD %.2f\n", CONFIDENCE_THRESHOLD);
    printf("COLUMNS,LOG,window_id,predicted,confidence,circle,idle,wave,dsp_us,classify_us,total_us\n");
    printf("COLUMNS,TIME,dsp_ms,nn_ms,total_us\n");
    printf("COLUMNS,MEM,free_heap,min_free_heap,stack_left\n");
    printf("COLUMNS,RATE,fill_ms,rate_hz,status\n");

    ESP_ERROR_CHECK(accel_init(I2C_SDA_GPIO, I2C_SCL_GPIO));

    s_window_queue = xQueueCreate(1, sizeof(window_msg_t));
    // The sampler has the higher priority (5 > 4): classifying never delays a sample
    xTaskCreate(inference_task, "inference", 8192, NULL, 4, NULL);
    xTaskCreate(sampler_task, "sampler", 4096, NULL, 5, NULL);
}
