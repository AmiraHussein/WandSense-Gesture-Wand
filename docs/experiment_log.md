# WandSense Experiment Log

One change per entry. Every entry names its settings, its data and its evidence.
The test set (S03) is locked and is never used in this log before the final evaluation.

## E01: Spectral features, first generation

- Data: Training set only (S01, S02)
- Settings: as in README.md, Impulse design (2000 ms window, 200 ms increase, 100 Hz, low-pass 20 Hz, FFT length 16, log of spectrum on)
- Evidence: ../screenshots/feature_explorer.png
- Reading (accX RMS, accY RMS, accZ RMS): idle, wave and circle form three separate coloured groups. wave and circle touch at their border with a few points, so wave versus circle is the pair to watch when training.

### If wave and circle overlap: checks in this order

1. Labels: click the overlapping points, open each sample and compare its label with data/session_log.csv
2. Window size: check that 2000 ms holds one full wave and one full circle
3. Cut-off frequency: check that the 20 Hz low-pass filter keeps the gesture shape

Rules: one change per entry, Generate features after every change and before training, and update README.md in the same commit.

## E02: Baseline model, default settings

- Data: Training set only (S01, S02). Validation: 20% of the training set, chosen by Edge Impulse
- Settings: impulse as in README.md (low-pass 20 Hz). Classifier defaults: 30 training cycles, learning rate 0.0005, validation set size 20%, Dense 20 neurons, Dense 10 neurons
- Model version read: Unoptimized (float32)
- Validation accuracy: 93.4%
- Validation loss: 0.21
- Validation confusion matrix (true label: predicted): idle 98.1% idle, 1.9% wave; wave 90.2% wave, 9.8% circle; circle 92.3% circle, 7.7% wave
- Evidence: ../screenshots/training_output.png

## E03: Cut-off frequency 20 Hz to 10 Hz

- Change (only this): Spectral Analysis cut-off frequency 20 Hz to 10 Hz. Everything else as in E02
- Data: Training set only (S01, S02). Same validation setting as E02
- Keep rule (written before training): keep only if validation accuracy rises by at least 2 points and both wave-circle confusions fall
- Model version read: Unoptimized (float32)
- Validation accuracy: 92.7% (E02: 93.4%)
- Validation loss: 0.24 (E02: 0.21)
- Validation confusion matrix (true label: predicted): idle 98.1% idle, 1.9% wave; wave 88.6% wave, 11.4% circle; circle 91.5% circle, 8.5% wave
- Decision: rejected. Accuracy fell 0.7 points and both wave-circle confusions rose. The cut-off stays 20 Hz
- After the decision: Studio returned to 20 Hz, features generated again and the E02 settings retrained. README.md unchanged

## AI review: suggestions are hypotheses

- Assistant: ChatGPT (free plan), one review chat
- Prompt input: a summary only. The test confusion matrix counts from model_report.md and docs/data_collection_protocol.md sections 3, 4, 5 and 10. No API keys, passwords or real names
- Rule: every answer is a hypothesis until it is checked against our data, Studio or a calculation from the counts

### AI-1: wave recall

- Source: ChatGPT, review chat, answer 1
- Claim: wave recall is 91.4% (117 / 128), so wave passes the 85% target
- Verified: recomputed by hand from the test confusion matrix in model_report.md, section 1
- Result: 117 / 128 divides by the wave column total, so 91.4% is wave precision. Wave recall divides by the row total: 117 / 140 = 83.6%, under the 85% target
- Decision: rejected. wave fails the 85% recall target (model_report.md, section 2)

### AI-2: too few slow and fast waves in training

- Source: ChatGPT, review chat, answer 2
- Claim: wave is confused with circle because training has few slow and fast waves. Record more of them with both hands
- Verified: counted the training wave rows (S01, S02) in data/session_log.csv
- Result: 7 training waves: 4 normal, 2 slow, 1 fast. Only one slow left-hand wave and one fast wave. The two failing test samples (model_report.md, section 4) are a slow wave and a fast wave
- Decision: accepted as a plan for new training sessions. Not applied to this model. A retrained model needs a fresh test session (S04, a new participant)

### AI-3: most errors are wave predicted as circle

- Source: ChatGPT, review chat, answer 3
- Claim: wave windows are predicted as circle more often than circle windows are predicted as wave, so the fix should target wave
- Verified: Studio, Classifier, Unoptimized (float32), E02 validation confusion matrix. Read only: no setting changed, no retraining
- Result: validation wave to circle 9.8%, circle to wave 7.7%. Test counts in model_report.md agree: wave to circle 16 of 140, circle to wave 9 of 136
- Decision: confirmed. It supports AI-2: collect more wave variety first

### AI-4: validation accuracy is 98%, so deploy

- Source: ChatGPT, review chat, answer 4
- Claim: validation accuracy is 98%, so the model is ready to deploy
- Verified: E02 in this log, model_report.md and model_budget.md
- Result: the prompt held no validation accuracy, and E02 validation accuracy is 93.4%, not 98%. Validation is not the evidence: on the held-out test set wave recall is 83.6%, under the 85% target
- Decision: rejected. A deployment decision uses the held-out test results, the int8 rule and the budget in model_budget.md, never validation accuracy

### AI review summary

| ID | Verified by | Decision |
| --- | --- | --- |
| AI-1 | recall recomputed by hand from the counts | rejected |
| AI-2 | count of training rows in data/session_log.csv | accepted as a data plan |
| AI-3 | Studio validation confusion matrix (read only) | confirmed |
| AI-4 | test results and model_budget.md rules | rejected |
