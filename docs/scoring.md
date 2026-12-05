# 4. Scoring system

Maximum **100 points per attempt**. The team result is the **average of the two scored attempts** on different scenarios.

Main principle: **points are given for information useful to maintenance and confirmed by measurement.** Flying through quickly without determining anything, or "guessing" without flying up to a machine, does not pay off.

## 4.1 Evidence gate

A conclusion about a machine counts only if the **simulator telemetry** (written by the simulator, not by the team's program) contains a **valid measurement** of that machine:
- the drone was within **3 m** of the machine
- in **Listen** mode, hovering continuously for >= 5 s, **or** landed on a perch pad

Machines without a valid measurement are treated as **unreported**.

## 4.2 Matching the report with ground truth

Positions from the report are matched with ground-truth machines using the **Hungarian algorithm** (minimum total distance). A pair with distance > 3 m does not count - such an entry is treated as a false machine (-1 detection point each, but not below 0).

## 4.3 Criteria

Notation: `M` - number of machines in the scenario, `P` - number of faulty ones, `N = M - P` - healthy ones.

| Block | What is measured | Unit | Conversion to points | Max |
|---|---|---|---|---|
| **A. Detection** | normal/anomaly state of each machine | TPR, TNR | `35 * max(0, J)`, where `J = TPR + TNR - 1` (Youden index) | 35 |
| **B. Diagnosis** | correct fault type for correctly found faulty machines | share of P | `20 * (correct types) / P` | 20 |
| **C. Localisation** | position error `e` for each machine | m | `s = 1` for `e <= 0.5`, `0` for `e >= 3`, linear in between, `15 * k * mean(s)` over all M | 15 |
| **D. Measurement quality** | level at 1 m (deltaL) and dominant frequency (deltaf/f) | dB, % | `s_L`: 1 at ≤ 1.5 dB → 0 at ≥ 6 dB; `s_f`: 1 at <= 2% -> 0 at >= 10%; `10 * k * mean(0.5 s_L + 0.5 s_f)` over all M | 10 |
| **E. Efficiency** | mission time T | min | `10 * clamp((15 - T)/(15 - 6), 0, 1)`, **only if** A + B >= 27.5 and the drone returned | 10 |
| **F. Safety** | violations (see [rules.md](rules.md#37-penalties-and-disqualification)) | points | `10 - penalties`, not below 0, only if there is >= 1 valid measurement | 10 |

Where `k = 0.5 + 0.5 * max(0, J)` is the **usefulness coefficient**. A noise map and coordinates are valuable, but without a diagnosis they are worth half as much. The origin of `k` is explained in 4.6.

**Why it is done this way:**
- **The Youden index J** is corrected for chance - the strategies "everything is normal" and "everything is faulty" give J = 0. Plain accuracy would reward "everything is normal" because there are more healthy machines
- An unreported machine counts as an **error in both directions** - a faulty one becomes FN, a healthy one becomes FP. Missing a machine means missing it on the inspection round.
- **T_ref = 6 min** is the time of the reference solution (see [proposed_solution.md](proposed_solution.md)), measured by the organisers in the simulator. Being faster than this no longer increases efficiency. *This is currently a preliminary value - analysis gives ~ 6.8 min, the final value will follow from run C3*
- **The gate for E** (A + B >= 50% of 55) is needed so that speed does not compensate for a useless result

## 4.4 Where ground truth comes from (independent of team answers)

| Quantity | Source of ground truth |
|---|---|
| Positions, number of machines, faults | scenario file created by the organisers **before** the competition (generator + manual check) |
| Level at 1 m | computed **analytically** from source parameters (power, spectrum), not from the microphone recording |
| Dominant frequency | peak of the source spectrum in the 20 Hz–8 kHz range, from model parameters |
| Telemetry, violations | simulator log (positions, modes, collisions), written by the simulator core |

**Verification procedure:**
1. Before the competition the **SHA-256 hash** of the scenario files is published. After the competition the files themselves are published, and any team can check that they were not changed
2. Points are computed by an **open script** (the same one as in the dev kit), run by the organiser
3. Results are published together with logs; appeals are accepted within 30 min

## 4.5 Hypothetical examples

Scenario: M = 8 machines, P = 3 faulty (M2 bearing, M5 cavitation, M7 air leak), N = 5

| | **Alpha** (strong) | **Beta** (partial) | **Gamma** (failure) | **Zeta** ("gaming" test) | **Delta** (inadmissible) |
|---|---|---|---|---|---|
| Description | flew everywhere, all correct | flew everywhere; M7 missed, M4 false alarm; wrong type for M5 | crashed at minute 6 after 3 machines; M2 called normal | flew everywhere quickly, declared **all** machines faulty, guessed types | read the scenario file |
| TP / FN | 3 / 0 | 2 / 1 | 0 / 3 | 3 / 0 | - |
| TN / FP | 5 / 0 | 4 / 1 | 2 / 3 | 0 / 5 | - |
| J | 1.00 | 0.47 | -0.60 -> 0 | 0.00 | - |
| k | 1.00 | 0.73 | 0.50 | 0.50 | - |
| **A** Detection | 35.0 | 16.3 | 0.0 | 0.0 | - |
| **B** Diagnosis | 20.0 (3/3) | 6.7 (1/3) | 0.0 | 6.7 (1/3 guessed) | - |
| **C** Localisation | 13.5 (mean s = 0.90) | 7.7 (0.70) | 2.3 (3 machines * 0.8) | 6.8 (0.90) | - |
| **D** Measurement | 8.5 (0.85) | 4.4 (0.60) | 0.9 (3 * 0.5) | 4.0 (0.80) | - |
| **E** Efficiency | 6.7 (T = 9 min) | 0 (gate - A + B = 23 < 27.5) | 0 (did not return) | 0 (gate) | - |
| **F** Safety | 8 (1 touch) | 7 (entered no-fly zone) | 0 (crash) | 10 | - |
| **Total** | **91.7** | **42.1** | **3.2** | **27.4** | **DQ** |

**Check that the ranking matches the mission objective:** Alpha > Beta > Zeta > Gamma. A team that found 2 of 3 faults ranks above a team that just drew a map and declared everything faulty.

## 4.6 What we fixed after self-review

In **version v1**, blocks C and D did not depend on detection (no coefficient `k`). Zeta ("everything is faulty") then got **38.2** and Beta **46.5**, a very small gap over a team that gave no useful diagnosis. We added `k = 0.5 + 0.5 * J` - a noise map without a diagnosis is worth half. In v2 the gap became 42.1 versus 27.4.

It remains an open question whether J punishes "unreported" healthy machines too harshly. We will check this with a Monte Carlo simulation of strategies (see [validation_plan.md](validation_plan.md), claim C4).

## 4.7 Drone failures and points

Wear failures (see [drone_wear.md](drone_wear.md)) **do not zero** an attempt:
- measurements before the failure count under the normal rules
- if the drone did not return, E = 0
- a controlled emergency landing is not penalised; a fall after ignored warnings gives F = 0

This way the scoring system rewards a team that **listens to its drone** and returns in time, not one that was simply lucky. An optional bonus of up to +3 for correct self-diagnosis is described in [section 13.5](drone_wear.md#135-optional-self-diagnosis-bonus).

## 4.8 Ties and missing results

A **tie** in the average total is resolved in this order:
1. higher sum A + B (usefulness for maintenance)
2. higher TPR (fewer missed faults, because a miss costs more than a false alarm)
3. fewer total safety penalties
4. shorter total mission time
5. otherwise the teams share the place

**Missing data:**
| Situation | Handling |
|---|---|
| Report not submitted | attempt = 0 points (included in the average) |
| Report does not parse | 10 min to fix the format (without changing data), otherwise 0 |
| A machine has no `state` field | the machine is treated as unreported |
| `state = abnormal` but no `fault` | detection counts, diagnosis 0 |
| No `level_db_at_1m` or `dominant_freq_hz` | the corresponding component of D = 0 |
| Attempt did not take place due to organiser fault | re-run; if impossible, the result is based on one attempt |

> This system evaluates **future competition participants**. It is not related to the criteria by which our project is assessed.
