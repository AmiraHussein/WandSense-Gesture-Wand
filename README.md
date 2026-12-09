# WandSense Gesture Wand

On-device gesture recognition (idle, wave, circle) on an ESP32-S3 with an MPU-6050 accelerometer. The int8 model is exported from Edge Impulse as a C++ library inside an ESP-IDF project. No Wi-Fi, and no raw motion data leaves the device. The prediction is only printed on the serial monitor.

Status: complete (own data, live device test done).

## Hardware and versions

- ESP32-S3 board, MPU-6050 (GY-521): VCC to 3V3, GND to GND, SDA to GPIO 8, SCL to GPIO 9, AD0 unconnected (address 0x68). Wand held with the USB cable pointing down
- ESP-IDF v5.3.1, Node v20.17.0, edge-impulse-cli 1.27.1
- Serial port: COM3 (Windows), /dev/cu.usbmodem1101 (macOS), /dev/ttyACM0 (Linux)

## Pipeline contract

These settings must be identical in training (Edge Impulse) and on the device. Change a value only in a commit that updates every place that uses it.

| Setting | Value |
| --- | --- |
| SAMPLE_HZ | 100 |
| Window | 2000 ms (200 samples per axis) |
| Units | m/s^2 |
| Axis order | x,y,z interleaved (x0,y0,z0,x1,y1,z1,...) |
| Accelerometer range | ±4 g |

## Repository structure

- data/: session log (session_log.csv, one row per recording)
- docs/: data_collection_protocol.md, experiment_log.md
- main/: firmware of the final on-device classifier (project wandsense)
- logger/: separate ESP-IDF project that streams x,y,z at 100 Hz for the data forwarder
- components/accel/: MPU-6050 driver shared by both projects
- edge-impulse-sdk, model-parameters, tflite-model: exported from Studio next to main

## Build and flash

- Logger: cd logger, idf.py set-target esp32s3, idf.py -p PORT flash monitor
- Live firmware, from the repository root: idf.py set-target esp32s3, idf.py build, idf.py -p PORT flash monitor. After moving the three Edge Impulse folders run idf.py fullclean

## Data forwarder

| Setting | Value |
| --- | --- |
| Studio project | wand-gestures |
| Device name | wand-01 |
| Axis names | accX,accY,accZ |
| Required detection | 3 axes, 97 to 103 Hz |
| Detected (last check) | 3 axes, 100 Hz |

## Dataset and split

Source: recorded by the author with the wand (31 samples of 10 s, logged in data/session_log.csv). Training: S01 (P01) and S02 (P02), 19 samples. Test: S03 (P03), 12 samples (idle 4, wave 4, circle 4). Whole sessions only, moved by hand in Studio.

## Impulse design (Edge Impulse Studio)

| Block | Setting | Value |
| --- | --- | --- |
| Time series data | Window size | 2000 ms (200 samples per axis) |
| Time series data | Window increase | 200 ms |
| Time series data | Frequency | 100 Hz (same as SAMPLE_HZ) |
| Time series data | Axes | accX, accY, accZ |
| Spectral Analysis | Scale axes | 1 |
| Spectral Analysis | Filter type | low |
| Spectral Analysis | Cut-off frequency | 20 Hz |
| Spectral Analysis | FFT length | 16 |
| Spectral Analysis | Take log of spectrum | on |
| Classification | Output features | 3 (circle, idle, wave) |

## Deployment (Edge Impulse Studio)

| Setting | Value |
| --- | --- |
| Deployment | C++ library |
| Model optimization | Quantized (int8), chosen in model_budget.md |
| Folders copied to the root | edge-impulse-sdk, model-parameters, tflite-model |
| Deployment version | 1 |

## Static-input check

Pass rule (written before flashing): the same top label as Studio, and a top confidence within 0.05 of Studio. It is an integration check, not an evaluation.

| Item | Value |
| --- | --- |
| Deployment version | 1 (EI_CLASSIFIER_PROJECT_DEPLOY_VERSION in model-parameters/model_metadata.h) |
| Model | Quantized (int8) |
| Input | Raw features of wave.7v3l0qdm, window starting at 4000 ms, copied from Live classification |
| Values | 600 (200 samples x 3 axes) |
| Studio | wave 0.94 (circle 0.05, idle 0.01) |
| Device | wave 0.93750 (circle 0.05078, idle 0.01172) |
| Result | pass: same top label, confidence difference under 0.01 |

## Results

| Item | Result | Source |
| --- | --- | --- |
| Test accuracy float32 / int8 | 90.5% (380 / 420) / 89.5% (376 / 420) | model_budget.md |
| Recall idle / wave / circle (int8) | 95.8% / 82.9% / 89.7% | model_budget.md |
| Largest latency per window | 14.3 ms (14,277 us), budget 100 ms | measured, live_test_log.csv |
| Firmware size | 351,904 bytes (343.7 KB), whole firmware | measured, idf.py size |
| Threshold | 0.80 | live test below |

Wave recall is under the 85% criterion on the held-out test.

## Live test: threshold selection

Requirement: at most 3 wrong actions and at most 10 uncertain per 100 live windows, both together. Printed result at threshold T: the top class if its confidence is T or more, otherwise uncertain. Wrong action: a printed class that differs from true_label (unknown and mixed windows have no correct class). Choice rule: choose a threshold that meets both; if none does, choose the one meeting the wrong-action limit with the fewest uncertain and report the requirement as not met.

Selection log: window_id 58 to 140 (83 windows, recorded at 0.60), counted in Calc on a copy: =IF($F2>=M$1,$E2,"uncertain") (valid for thresholds of 0.60 or more).

| Threshold | Wrong actions | Uncertain | Wrong per 100 (limit 3) | Uncertain per 100 (limit 10) | Both limits met |
| --- | --- | --- | --- | --- | --- |
| 0.60 | 15 | 15 | 18.1 | 18.1 | no |
| 0.80 | 1 | 29 | 1.2 | 34.9 | no |
| 0.95 | 0 | 65 | 0.0 | 78.3 | no |

No threshold meets both limits. 0.95 has no wrong actions but is uncertain on 65 of 83 windows. Choice: 0.80. Uncertain at 0.80: 19 unknown, 3 mixed, 7 real gestures. 20 of the 83 windows are unknown movements, so uncertain cannot fall below 24.1 per 100 even for a perfect wand; the criterion is not changed.

### Fresh confirmation session: window_id 141 to 220 (80 windows, recorded at 0.80)

New gestures in a new order (new unknown movement: point), not used to choose the threshold.

| Threshold | Windows | Wrong actions | Uncertain | Wrong per 100 (limit 3) | Uncertain per 100 (limit 10) | Both limits met |
| --- | --- | --- | --- | --- | --- | --- |
| 0.80 | 80 | 2 | 24 | 2.5 | 30.0 | no |

The wrong-action limit is met, the uncertain limit is not: the live requirement is not met at 0.80. Wrong actions: window_id 172 (wave printed as circle, 0.81) and 187 (stir printed as circle, 0.82). Uncertain: 19 unknown and 5 real gestures. The floor is 25.0 per 100.

## Live demo

A short video (idle, wave, circle, stir printed as uncertain), not stored in Git. It shows behaviour, not accuracy.

## Privacy, secrets and limitations

- Participants appear only as IDs (P01, P02, P03). No keys, passwords or Wi-Fi credentials; local secrets stay in .env, excluded by .gitignore
- Limitations: 3 participants, one board, one sensor placement, only 7 training waves (2 slow, 1 fast), no unknown movements in training, small test set
