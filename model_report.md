# WandSense Model Report

## 1. Held-out test evaluation (run once)

- Test set: S03 (P03), 12 samples: idle 4, wave 4, circle 4. Split as in docs/data_collection_protocol.md, section 10
- Model version: Unoptimized (float32), trained with the E02 settings in docs/experiment_log.md
- Rules written first: model_budget.md and the success criteria in docs/data_collection_protocol.md
- Studio: Model testing, Classify all, run once. Confidence threshold 0.6 (windows below it are counted as uncertain)
- Evidence: screenshots/test_confusion_matrix.png

### Confusion matrix (window counts: rows = actual, columns = predicted)

| Actual | idle | wave | circle | uncertain | Row total |
| --- | --- | --- | --- | --- | --- |
| idle | 139 | 2 | 0 | 3 | 144 |
| wave | 2 | 117 | 16 | 5 | 140 |
| circle | 0 | 9 | 124 | 3 | 136 |
| Column total | 141 | 128 | 140 | 11 | 420 |

Accuracy: 380 correct of 420 windows = 90.5% (Studio: 90.5%)

### Recall per class (row: diagonal / row total)

| Class | Recall | From the counts | Studio diagonal |
| --- | --- | --- | --- |
| idle | 96.5% | 139 / 144 | 96.5% |
| wave | 83.6% | 117 / 140 | 83.6% |
| circle | 91.2% | 124 / 136 | 91.2% |

### Precision per class (column: diagonal / column total)

| Class | From the counts | Precision |
| --- | --- | --- |
| idle | 139 / 141 | 98.6% |
| wave | 117 / 128 | 91.4% |
| circle | 124 / 140 | 88.6% |

Uncertain windows are in no class column, so they lower recall only.

## 2. Against the success criteria

- Target (written before any data existed): every class has at least 85% recall on held-out test windows
- idle 96.5%: pass. circle 91.2%: pass. wave 83.6%: fail, 1.4 points under the target
- Result: the test criterion is not met because of wave. The target is not changed (docs/data_collection_protocol.md, section 6)

## 3. Validation versus test (overfitting and leakage check)

| Set | Data | Accuracy | wave recall |
| --- | --- | --- | --- |
| Validation (E02) | 20% of S01 and S02, chosen by Edge Impulse | 93.4% | 90.2% |
| Test | S03 (P03, not in training) | 90.5% | 83.6% |

- Test accuracy is 2.9 points below validation. A small drop is expected: validation windows come from the same people and sessions as training
- Overfitting: no strong sign. The same pair (wave and circle) is confused in both sets
- Leakage: every Test sample is an S03 row in data/session_log.csv, no S03 sample is in Training, and P03 is not in Training
- A test result far above validation, or close to 100%, would point to leakage. This result shows neither

## 4. Failure cases (wave: recall under 85%)

| Sample | Conditions (data/session_log.csv) | Wrong windows | What the windows show | Likely cause (hypothesis) |
| --- | --- | --- | --- | --- |
| wave.9p2f4xun | S03, P03, left hand, slow, standing | 11 of 36: 9 circle, 2 uncertain | The circle windows form one block where the slow wave swings in a wide arc | Training has only one slow left-hand wave (wave.8s4x1gde, sitting) |
| wave.5h1q6esy | S03, P03, right hand, fast, sitting | 9 of 34: 5 circle, 3 uncertain, 1 idle | Wrong windows are spread over the sample, at the short fast swings | Training has only one fast wave (wave.1p6z4hvk, left hand, standing) |

- Next step: record more slow and fast waves with both hands in new training sessions, and judge each change on validation only
- A retrained model needs a fresh test session (S04, a new participant)

## 5. Test set use

- Classify all on S03 was run once, after model_budget.md was committed
- No setting was changed after reading the test results
- The only other use is the int8 versus float32 comparison required by model_budget.md. It changes no setting

## 6. Live test on the device (confirmation session)

- Data: live_test_log.csv, window_id 141 to 220 (80 windows), recorded with the int8 model at CONFIDENCE_THRESHOLD 0.80
- Not counted: the selection log (window_id 58 to 140), recorded at 0.60 and used to choose the threshold
- Counted in Calc on a copy of live_test_log.csv outside the repository: COUNTIFS($B$85:$B$164,$Q2,$E$85:$E$164,R$1)

### Live confusion matrix (window counts: rows = actual, columns = predicted)

| Actual | idle | wave | circle | uncertain | Row total |
| --- | --- | --- | --- | --- | --- |
| idle | 19 | 0 | 0 | 1 | 20 |
| wave | 0 | 17 | 1 | 2 | 20 |
| circle | 0 | 0 | 18 | 2 | 20 |
| unknown | 0 | 0 | 1 | 19 | 20 |
| Column total | 19 | 17 | 20 | 24 | 80 |

- Check: 80 windows, 2 wrong actions (wave to circle, unknown to circle) and 24 uncertain, the same as README.md
- unknown has no correct class: uncertain is the wanted result for it

### Live recall and precision (from the counts)

| Class | Recall | Precision |
| --- | --- | --- |
| idle | 95.0% (19 / 20) | 100.0% (19 / 19) |
| wave | 85.0% (17 / 20) | 100.0% (17 / 17) |
| circle | 90.0% (18 / 20) | 90.0% (18 / 20) |

One window is 5 points of recall here, so small differences are not meaningful.

### Live versus Studio test

Rule (written before comparing): a gap is large when live recall is more than 10 points below the Studio int8 test recall. If every class is far below, check the pipeline first: rate, units, axis order, range, and only then participants and placement.

| Class | Studio test recall, int8 | Live recall | Live minus Studio (points) | Large gap |
| --- | --- | --- | --- | --- |
| idle | 95.8% | 95.0% | -0.8 | no |
| wave | 82.9% | 85.0% | +2.1 | no |
| circle | 89.7% | 90.0% | +0.3 | no |

- Result: no large gap. The static-input check (README.md) already passed
- The held-out criterion (section 2) is judged on the Studio test: wave stays a fail
- Live circle precision 90.0% includes one unknown stir

### Live failure cases

| ID | window_id | Gesture (note) | Expected | Predicted | Confidence (circle / idle / wave) | Probable cause | Next experiment |
| --- | --- | --- | --- | --- | --- | --- | --- |
| F1 | 172 | wave | wave | circle | 0.81 (0.81 / 0.01 / 0.18) | A wave that swings in a wide arc looks like part of a circle; training holds only 2 slow and 1 fast wave (docs/experiment_log.md, AI-2). The live log has no hand or speed note, so the condition is unknown | Write hand and speed in the note column of the next live session, repeat 10 waves at each speed, and add slow and fast waves to a new training session |
| F2 | 187 | unknown (stir) | uncertain | circle | 0.82 (0.82 / 0.04 / 0.14) | Stirring is a small circular wrist motion close to circle, and no training sample contains stirring. Windows 75, 78 and 121 printed circle too | Record stirring, propose it as part of idle in a new commit to the protocol, retrain, and check circle precision on a fresh live session |
| F3 | 177 | idle (pickup) | idle | uncertain | 0.63 (0.07 / 0.63 / 0.30) | Pick-up edge: the fast lift looks like the start of a wave (wave 0.30). Selection window 112 shows the same pattern | Find the pick-up windows of the training samples (S01, S02 only) in the feature explorer; if they sit near wave, record pick-ups at more speeds |
| F4 | 182 | circle | circle | uncertain | 0.66 (0.66 / 0.02 / 0.32) | The same wave-circle pair in the other direction (window 143 too: 0.71, wave 0.27). No hand, speed or size note | Write hand, speed and circle size in the note column and repeat 10 circles at each speed |

- Also opened: 143, 153 and 194: the same wave-circle pair
- live_test_log.csv: the note column of window_id 172, 177, 182 and 187 names its failure case. No true_label, prediction or number was changed
