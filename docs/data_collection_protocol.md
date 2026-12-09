# WandSense Data Collection Protocol

## 1. Product needs

- Reacts immediately to a gesture
- Works without Wi-Fi
- Never sends raw motion data to a server

## 2. What is and is not machine learning

- ML input: 3-axis accelerometer data (MPU-6050): x, y, z
- ML output: one label per window: idle, wave or circle
- Not ML (normal deterministic code): reading the sensor, timing, printing, the confidence threshold

## 3. Problem statement

Recognize idle, wave and circle gestures in real time on an ESP32-S3 with an MPU-6050 accelerometer, without a network connection.

## 4. Success criteria (written before any data exists)

- Held-out test windows: every class (idle, wave, circle) has at least 85% recall
- Live test: at most 3 wrong actions per 100 live windows
- Live test: at most 10 uncertain results per 100 live windows
- Latency: at most 100 ms per window on the ESP32-S3
- ML RAM: at most 40 KB
- ML flash: at most 150 KB

## 5. Labels

- idle: no gesture. Includes resting, walking, and picking the device up or putting it down
- wave: a side-to-side wave of the wand
- circle: one circle drawn in the air with the wand
- uncertain: not a label. When the highest confidence is below the threshold, the device prints uncertain and does nothing

## 6. Changes to the success criteria

A target may change only in a new commit that states the reason in this section. The criteria are never edited to match the results.

## 7. Collection constraints

- Board: the same ESP32-S3 board for every sample
- Sensor: the same MPU-6050, fixed to the wand in the same place and orientation
- Hold: the wand is held with the USB cable pointing down
- Sample length: 10 seconds per sample
- Sampling settings: see the pipeline contract in README.md

## 8. Collection rules

- Participants: at least 3, recorded only as IDs (P01, P02, P03)
- Sessions: at least 2, numbered (S01, S02) and logged in data/session_log.csv
- Balanced counts: the same number of samples for idle, wave and circle
- Rotating class order: a different class order in every session (S01: idle, wave, circle; S02: wave, circle, idle)
- idle samples include resting, walking, and picking the device up or putting it down

## 9. Bias checks (answer after collection, not before)

- Different people: does every class have samples from every participant?
- Hands: were both left and right hands recorded?
- Speeds and postures: are slow, normal and fast, and sitting and standing, present in every class?
- Sessions: is any class recorded in only one session?
- Class order: did the order rotate in every session?
- Test set: does it hold a person never seen in training and all three labels?

## 10. Train/test split

- Method: whole sessions only, moved by hand in Edge Impulse Studio. The automatic Perform train / test split is never used.
- Training: S01 (P01) and S02 (P02)
- Test: S03 (P03). P03 is not in the training set.
- Test samples (from data/session_log.csv): idle 4, wave 4, circle 4
- Check: every Test sample name is an S03 row in data/session_log.csv, and no S03 name is in Training. No session is in both sets.
- Lock: the test set is locked until the final evaluation. It is not used for training, tuning or choosing settings, and it is evaluated once.
- A change to this split needs a new commit that states the reason in this section.
