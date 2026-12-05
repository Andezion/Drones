# 3. Rules and constraints

Principle: **general conditions are the same for everyone, while the solution (algorithms, tactics, processing) is chosen freely by the team.** Every constraint below has a reason, given in the "Why" column.

## 3.1 General conditions (identical for all)

| What | Rule | Why |
|---|---|---|
| Platform | official simulator version, identical drone parameters | comparability |
| Scenarios | 2 scored scenarios, identical for all teams, hidden until the start | fairness, no preparing for a specific map |
| Run hardware | organiser's PC | removes any advantage in computing power |
| Time | 15 min of simulation time per attempt | limit of an inspection "shift" |
| Energy | drone battery ≈ 40 Wh `[ASSUMPTION]` | realistic trade-off between airtime and measurement quality |

## 3.2 What is allowed

- **Two control methods:**
  - *Autonomous*: the team's program controls the drone through the API
  - *Manual*: a pilot controls it through an interface that shows **only** acoustic information (spectrogram, level indicators, "echo map"), with no top-down view
  Both categories share one ranking. No bonus is awarded for autonomy, but it pays off because it saves time. *(It may be worth having two separate rankings, see [risks.md](risks.md))*
- Any languages, libraries, DSP methods and ML models
- Training on any open datasets, on the training scenarios and on own recordings
- Preprocessing, filters, own drone noise models

## 3.3 What is prohibited

| Prohibited | Consequence |
|---|---|
| Reading scenario files or simulator memory, any access to ground-truth answers | disqualification |
| Modifying the simulator or its configuration | disqualification |
| Help from people outside the team during an attempt | disqualification |
| Using data from the "organiser view" (spectator view) | disqualification |
| Manual after-the-fact editing of measurements in the report | attempt scores zero |

Inputs allowed during an attempt: microphone audio, echo rangefinder, IMU / position estimate (with noise), motor telemetry (RPM, current), battery level.

## 3.4 Time and attempts

| Stage | Duration |
|---|---|
| Preparation (dev kit) | 2 weeks before the competition |
| On-site setup | 30 min on the organiser's PC |
| Attempt | 15 min of simulation time |
| Report submission | <= 10 min after the end of the attempt |
| Number of attempts | 1 training (optional) + 2 scored, on **different** scenarios; the result is the **average** of the scored ones |
| Drone | one for the whole tournament, **wear carries over** between rounds, including the training one (see [drone_wear.md](drone_wear.md)) |
| Maintenance | between rounds, 3 tokens per tournament (replace propellers / motor / battery) |

Averaging over two different scenarios reduces the role of luck with a particular layout. We do not use "best of two" because it encourages risky tactics.

**Drone failures** are random but fair - random numbers are shared by all teams, so identical behaviour gives identical failures. The wear model is published in advance.

**Lockstep mode (for autonomous).** The simulator waits for the program's response on every tick, but the program may not spend more than 50 ms of real time per tick (average budget). This way the result does not depend on PC speed, and heavy computation cannot be hidden "for free" in a pause.

## 3.5 Restart and end of an attempt

| Situation | Decision |
|---|---|
| Simulator / organiser PC failure (not the team's fault) | restart of the same scenario from scratch, no penalty |
| Team program crash in the first 2 min | 1 restart, penalty -5 points |
| Team program crash later | the attempt continues, the drone goes to Hold mode (hover, then auto-landing), manual control can be taken |
| Battery < 5% | forced Return-to-home; if the drone cannot make it, an emergency landing is recorded |
| Severe collision / fall | attempt over, data up to that moment counts |
| Soft failure due to wear | drone in Hold, the team decides whether to continue or return. No restart |
| Hard failure due to wear | attempt over, data counts, safety penalty only if warnings were ignored ([section 13.4](drone_wear.md#134-how-a-failure-affects-the-attempt-and-score)). **No restart** - a failure is part of the task, not an organiser fault |
| Preventive abort (returned and landed at base early) | attempt over, data counts |
| Team announces "stop" itself | attempt over, data counts |
| 15 min limit expired | attempt over; if the drone is not on the pad, return points are not awarded |

## 3.6 Safety (in simulation - a prototype of physical rules)

| Rule | Value | Justification for a real hall |
|---|---|---|
| Geofence (ceiling) | <= 4 m above the floor | avoid crane beams and lighting |
| Minimum distance to a machine | >= 1.0 m from the casing | rotating parts, hot surfaces |
| Speed | <= 2 m/s | indoor braking distance |
| No-fly zones | entry prohibited | personnel walkway, exhaust, exposed belts |
| Landing | only on the start pad or perch pads | no landing on running equipment |
| Emergency stop | the organiser's "kill" command is executed immediately | standard for any testing |

## 3.7 Penalties and disqualification

| Violation | Penalty |
|---|---|
| Touching an obstacle (light, speed < 0.5 m/s) | -2 safety points |
| Entering a no-fly zone | -3 safety points per entry |
| Violating the minimum distance to a machine (> 2 s) | -1 safety point |
| Exceeding speed / geofence (> 2 s) | -1 safety point |
| Severe collision / fall | safety = 0, attempt over |
| Did not return to the pad | efficiency = 0 |
| Report late by <= 5 min | -5 points from the total; later -> report not accepted |
| Accessing ground truth / modifying software | **disqualification** |
| >= 3 severe violations during the competition, or ignoring the "kill" command | **disqualification** |

## 3.8 What needs to be solved for a future physical version

Currently everything is simulated. **The physical scenario described is not a permission to fly.** A real competition would require:
- agreement with the organisers and the owner of the premises; checking how indoor flights are regulated in Poland and the EU (Regulation (EU) 2019/947, ULC). Preliminarily, indoor flights are outside the EASA scope, but this is `[ASSUMPTION, verify]`
- propeller guards, a netted arena enclosure, a kill switch held by the judge
- machine simulators (loudspeakers playing prepared signatures) instead of real equipment
- reference measurements with a class 1 sound level meter, made by the organisers before the competition
