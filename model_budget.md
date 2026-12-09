# WandSense Model Budget

Written and committed before the test set (S03) is evaluated and before any Studio estimate or device measurement is read.
The rule and the budget are not edited to match the results. A change needs a new commit that states the reason.

## 1. int8 acceptance rule

Compare the int8 (Quantized) model with the float32 (Unoptimized) model on the same held-out test set (S03).

- Accuracy: int8 test accuracy is at most 2 percentage points below float32 test accuracy
- Recall: no class (idle, wave, circle) loses more than 3 percentage points of recall compared with float32
- The int8 model is accepted only if both conditions are met

## 2. Device budget

| Item | Budget |
| --- | --- |
| ML RAM (DSP + classifier) | 40 KB |
| ML flash (DSP + classifier) | 150 KB |
| Latency per window (DSP + classifier) | 100 ms |

These are design targets for this project, taken from the success criteria in docs/data_collection_protocol.md. They are not Espressif or Edge Impulse limits.

## 3. Studio target for estimates

- Target: ESP32 (Espressif ESP-EYE, 240 MHz), the nearest Espressif target, which is not an ESP32-S3

## 4. Estimates and measurements

Estimates come from Studio for the target above. Measurements come from our ESP32-S3 (deployment version 1). They are never mixed in one column.

| Item | Budget | Studio estimate (int8) | Measured on ESP32-S3 |
| --- | --- | --- | --- |
| ML RAM (DSP + classifier) | 40 KB | 8.0 KB (DSP 6.2 + classifier 1.8) | not measured separately; minimum free heap stable (example 319,516 bytes, whole firmware) |
| ML flash | 150 KB | 15.6 KB (classifier only) | not measured separately; idf.py size total 351,904 bytes (whole firmware) |
| Latency per window | 100 ms | 19 ms (DSP 18 + classifier 1) | 14.3 ms (largest total_us 14,277 us) |

Status: estimates and measurements are listed separately. The idf.py size total is the whole firmware (343.7 KB: ESP-IDF, FreeRTOS, drivers, printf and the model) and is never compared with the 150 KB ML flash budget. The measured latency does not equal the estimate.

## 5. int8 versus float32 on the held-out test set (S03)

- Test set: S03 (P03), 420 windows, the same set for both models
- Studio confidence threshold: 0.6 for both (uncertain windows count as wrong)
- float32 (Unoptimized): model_report.md, section 1. Not run again
- int8 (Quantized): Model testing, Model version Quantized (int8), Classify all, run once. No setting changed after it
- Drop = float32 minus int8, in percentage points, from the window counts

| Metric | float32 | int8 | Drop (points) | Limit | Result |
| --- | --- | --- | --- | --- | --- |
| Accuracy | 90.5% (380 / 420) | 89.5% (376 / 420) | 1.0 | 2.0 | pass |
| idle recall | 96.5% (139 / 144) | 95.8% (138 / 144) | 0.7 | 3.0 | pass |
| wave recall | 83.6% (117 / 140) | 82.9% (116 / 140) | 0.7 | 3.0 | pass |
| circle recall | 91.2% (124 / 136) | 89.7% (122 / 136) | 1.5 | 3.0 | pass |

- Rule result: accuracy drop 1.0 (limit 2.0). Every class checked: largest recall drop 1.5 (circle, limit 3.0)
- int8 passes the rule in section 1
- Evidence: Studio, Model testing, Quantized (int8) results, values copied above

## 6. Decision

- int8 rule (section 1): passed. Accuracy drop 1.0 point, largest class recall drop 1.5 points (circle)
- Budget (section 2), int8 estimates: RAM 8.0 KB of 40 KB, flash 15.6 KB of 150 KB (classifier only), latency 19 ms of 100 ms. Measured latency 14.3 ms of 100 ms
- Decision: int8 (Quantized) is the model exported to the device
- Not fixed by int8: wave recall is 82.9% (float32 83.6%), still under the 85% success criterion (model_report.md, section 2)
