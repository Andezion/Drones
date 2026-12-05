# 5. Proposed (reference) solution

Purpose of this document: to show that the mission **can be completed** with reasonable means at student-team level. The same solution defines **T_ref** for the efficiency score (see [scoring.md](scoring.md)).

The solution is deliberately simple - **DSP without neural networks + classic PID flight**. ML is an optional improvement.

## 5.1 Platform and sensors

The standard drone from [drone.md](drone.md) and **one** microphone (no array) are used. If the mission can be solved with one microphone, it can certainly be solved with an array.

## 5.2 Mission algorithm

1. Calibration (on the ground, 10 s): hall background spectrum. Then take-off and 10 s hover in an empty area - drone noise profile versus RPM
2. Survey - lawnmower pattern over the hall at 2.5 m height, 5 m spacing:
     - every 0.5 s: level in 1/3-octave bands (after BPF notch filters)
     - every 1 s: Ping in 4 directions -> obstacle occupancy grid
3. Level map -> local maxima -> machine candidates
4. For each candidate - 4-6 level measurements on a circle r ~ 2–3 m -> least-squares fit of the model L(r) = L1 - 20 * log10(r) -> position (x, y) and L at 1 m
5. Quality measurement - land on the nearest perch pad (if <= 3 m) or 8 s hover-listen -> spectrum (Welch), envelope
6. Classification (rules on features, see 5.3) -> state, type, confidence
7. Return to base, build the JSON report

## 5.3 Signal processing

| Step | Method | Why |
|---|---|---|
| Drone noise suppression | notch filters at BPF * k (k = 1..10) from RPM telemetry + spectral subtraction | propeller frequencies are known precisely |
| Spectrum | Welch, Hann window 4096 points @ 48 kHz (delta f ~ 11.7 Hz), 50% overlap | stable estimate |
| Level | RMS -> dB (calibrated microphone in the simulator) | scoring block D |
| Rotation frequency | search for 1× in the 10-60 Hz range + harmonic check | reference frequency for bearings |
| Envelope analysis | 2-5 kHz band-pass -> Hilbert -> envelope spectrum | bearing - peaks at BPFO/BPFI |
| Broadband features | spectral slope, energy in 1–10 kHz, kurtosis | cavitation, leak, impacts |

### Classification rules (baseline)

Comparison is made with a **catalogue of normal profiles** (given to teams, see [acoustic_model.md](acoustic_model.md)):

| Feature | Conclusion |
|---|---|
| Peaks in the envelope spectrum at BPFO / BPFI (± 3%) above threshold | `bearing_defect` |
| 1× component >= 8 dB above normal, weak harmonics | `imbalance` |
| 1-10 kHz energy >= 6 dB above normal with a flat spectrum (pump) | `cavitation` |
| Energy > 8 kHz >= 6 dB above normal, stationary noise | `air_leak` |
| Fan BPF with ± 1× sidebands | `blade_damage` |
| None of the above and level within ± 3 dB of normal | `normal` |

Confidence is the normalised threshold excess, clipped to [0, 1].

**Improvement (optional):** an autoencoder or classifier on MIMII, trained on normal sounds (anomaly detection in the style of DCASE Task 2).

## 5.4 Time and energy budget (analytical estimate, `[ASSUMPTION]`)

Hall 30 * 20 m, 8 machines

| Stage | Calculation | Time |
|---|---|---|
| Calibration | 10 + 10 s | 0.3 min |
| Lawnmower survey | 4 passes * 30 m + transitions ~ 140 m / 1.5 m/s | 1.6 min |
| Localisation | 8 machines * 5 points * (2 m transit + 2 s measurement) ~ 8 * 5 * 3.3 s | 2.2 min |
| Quality measurements | 8 * (5 s landing + 8 s recording + 5 s take-off) | 2.4 min |
| Return | ~25 m / 1.5 m/s | 0.3 min |
| **Total** | | **~ 6.8 min** |

Energy: ~5.5 min of flight * 140 W ~ 13 Wh + perch ~ 0.1 Wh -> **~33% of the battery**. The margin in time (15 min) and energy (40 Wh) is twofold, so the mission is **feasible with margin**, but not with careless hovering.

This is an analytical estimate, not a simulation result. Verification is claim C3 in [validation_plan.md](validation_plan.md).

## 5.5 Reference solution assumptions

1. The sound field 1-3 m from a machine is close to the direct field of a point source (reverberation radius greater than 1–3 m) `[ASSUMPTION]`
2. Drone noise is stationary at stable RPM, so it can be subtracted `[ASSUMPTION]`
3. Healthy machines of the same type have similar profiles (± 3 dB), so the catalogue of normal profiles is representative `[ASSUMPTION]`
4. Machines are spaced >= 4 m apart, so neighbouring sources do not merge during localisation. This is a **scenario generation rule**
5. A drone position estimate with ~0.1 m error is sufficient for localisation accuracy <= 0.5 m `[ASSUMPTION]`
