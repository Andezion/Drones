# 13. Drone wear and failures

The drone is equipment just like the machines in the hall - **the more and the more aggressively it flies, the higher the chance of a failure.** Wear accumulates during an attempt and **carries over between rounds** - a team flies the same drone for the whole tournament.

This creates a second, "mirror" maintenance task: the team diagnoses not only the hall machines but also **its own drone**. It is worth listening to it too.

> The parameters below are `[ASSUMPTION]`, and wear is deliberately **accelerated** - in reality a motor bearing wears out over hundreds of hours, here over tens of minutes. This is a game assumption and must be stated explicitly.

## 13.1 What wears out

| Component | What drives wear `W` | Early signs (the team can notice) | Soft failure (degraded) | Hard failure |
|---|---|---|---|---|
| **Motor ×4** (bearing) | running time * (rpm / rpm_hover)^3 - sharp manoeuvres and high thrust wear faster | a bearing tone and sidebands appear in the drone's own noise, motor current rises | -15...-30% thrust, louder noise -> Hold | motor stops -> emergency descent (Failure) |
| **Propellers** | collisions (by impact speed), touches | propeller 1× rotation component grows (imbalance), IMU vibration grows -> position estimate noise | vibration, position noise ×2 | propeller breaks -> Failure |
| **Battery** | cycles (each round), deep discharge < 15% | lower capacity in the pre-flight report, voltage sags faster | -5...-20% capacity | voltage sag -> forced Return-to-home |
| **Microphone** | vibration (from propeller and motor wear) | level drop, clicks | -6 dB sensitivity, 0.1-0.5 s dropouts | - |
| **Rangefinder** | vibration, impacts | missed Ping responses | 20–50% misses | no echo -> flying "blind" |

## 13.2 Failure model (formulas taken from reliability engineering)

For each component `c`:

```
hazard rate:        λ_c(t) = λ0_c * exp(α_c * W_c(t))
cumulative hazard:  H_c(t) = ∫ λ_c dt
failure occurs when:  H_c(t) ≥ E_c,   E_c = -ln(u_c)
```

- `W_c` grows with load (table 13.1). The more wear, the faster the risk grows
- Thresholds are **soft first, then hard** - usually the drone degrades first and gives the team a chance to react

### Fairness: common random numbers

The random numbers `u_c` for each round and component come from a **tournament seed common to all teams**. Hence:
- **identical behaviour gives identical failures** for all teams
- if one team's failure happened earlier than another's, it is only because its drone is **more worn**, not because of bad luck
- randomness remains (a team does not know `u_c` in advance), but "luck" is distributed equally

The model (formulas, `λ0`, `α`, wear rates) is **published in the dev kit**, just as equipment service life is known in a real plant. Only `u_c` are hidden.

### Calibration (target, checked in C7)

| Flying style | P(hard failure in 1 round), fresh drone | After 3 rounds without maintenance |
|---|---|---|
| Careful (reference solution) | ~ 2% | ~ 10% |
| Aggressive (max speed, many touches) | ~ 10% | ~ 35% |

## 13.3 Rounds and maintenance

A tournament consists of **1 training + 2 scored rounds**, wear carries over through all of them. The training round is optional - it gives experience but wears the drone.

**Between rounds** the team receives a **pre-flight report** with an estimate of component wear (±20% error) and can spend **maintenance tokens**:

| Action | Price | Effect |
|---|---|---|
| Replace propellers | 1 token | `W_props = 0` |
| Replace a motor (one) | 1 token | `W_motor = 0` |
| Replace battery | 1 token | `W_battery = 0` |
| Full drone replacement | 3 tokens | everything to 0 |

**3 tokens per tournament.** The team decides where to spend them - a real maintenance planner's decision.

**During an attempt** the team can return to base, land and **end the attempt early** (preventive abort). All measurements count, and the drone does not get worn out further.

## 13.4 How a failure affects the attempt and score

| What happened | Drone mode | Points |
|---|---|---|
| Soft failure | Hold -> team decision (continue / return) | no penalty, data counts |
| Hard failure, **controlled** landing (not in a no-fly zone, not on a machine) | Failure (controlled) | data before the failure counts, E = 0 (did not return), **no safety penalty** |
| Hard failure after **ignoring** warnings (soft failure was > 30 s ago and the team continued aggressive flight), or a fall into a no-fly zone | Failure (crash) | safety = 0 |
| Preventive abort at base | - | data counts, E computed from actual time (if A + B pass the gate) |

The "repair / replace" idea is implemented through maintenance tokens between rounds.

## 13.5 Optional: self-diagnosis bonus

A `drone_health` field can be added to the report, e.g. `{"motor_3": "bearing_wear", "props": "ok"}`. If it matches the actual state in the wear model, the team gets **up to +3 bonus points** (above 100). *Open question: introduce the bonus, or keep self-diagnosis only as an advantageous tactic.*

## 13.6 Limitations

- Accelerated wear is a game assumption, not a model of real reliability
- Real drone failures (ESC, link, firmware) are not modelled
- Acoustic signs of the drone's own wear are synthetic - the same bearing model as for the machines (see [acoustic_model.md](acoustic_model.md))
