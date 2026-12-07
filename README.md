# Acoustic Drone Inspector - documentation

[![Build](https://github.com/Andezion/Drones/actions/workflows/build.yml/badge.svg)](https://github.com/Andezion/Drones/actions/workflows/build.yml)

Supported systems: **Linux x64**, **Windows x64**. How each platform is built and checked: [build/README.md](build/README.md).

In short: a drone without a camera inspects an industrial hall **using sound only**, finds the equipment, determines its condition and submits a report to the maintenance service. The competition runs in our 3D simulator (C++ / raylib). The simulator is both the competition arena and the tool for demonstrating feasibility.

> Status - **draft (INVESTIGATE)**. All figures marked `[ASSUMPTION]` are assumptions that still need to be verified. The `[DEMONSTRATED]` mark appears only after an actual simulation or analysis.

## Document map

| # | File | Contents | Task requirement |
|---|------|----------|------------------|
| 0 | [main_idea.md](docs/main_idea.md) | The main idea on one screen | - |
| 1 | [industrial_scenario.md](docs/industrial_scenario.md) | Hall, equipment, problem, who needs it | 1. Industrial scenario |
| 2 | [mission.md](docs/mission.md) | Objective, role of the drone, mission sequence, success conditions | 2. Competition mission |
| 3 | [rules.md](docs/rules.md) | Rules, constraints, safety, penalties, disqualification | 3. Rules and constraints |
| 4 | [scoring.md](docs/scoring.md) | Points system, verification, 3+ hypothetical examples, ties | 4. Scoring system |
| 5 | [proposed_solution.md](docs/proposed_solution.md) | Reference solution - platform, sensors, processing, assumptions | 5. Proposed solution |
| 6 | [drone.md](docs/drone.md) | Drone - modes, sensors, self-noise, energy | 5. Proposed solution |
| 7 | [acoustic_model.md](docs/acoustic_model.md) | Model of noise sources, faults and sound propagation | 5/6 |
| 8 | [simulator.md](docs/simulator.md) | Internal: simulator architecture, team API, logging | 5/6 |
| 9 | [resources.md](docs/resources.md) | Data, software, models, hardware - source, licence, limitations | Resources |
| 10 | [drone_wear.md](docs/drone_wear.md) | Drone wear and failures, maintenance between rounds | 3/4 Rules, Scoring |

## Key decisions (summary)

1. **Everything is fully simulated.** There are no physical flights, and none are required. A physical version of the competition is described as an outlook, with a separate list of what would need to be solved for it.
2. **Drone without a camera.** All information comes from the microphone, the acoustic rangefinder (echo) and telemetry. Hence the main engineering challenge: the drone has to "listen" through its own propeller noise.
3. **The "listen while hovering or land" trade-off.** If the drone lands on a perch pad and stops its motors, the measurement is cleaner, but it costs time and energy. This choice is the basis of team tactics.
4. **Points are tied to evidence.** A diagnosis counts only if the telemetry contains a valid measurement next to the machine. Guessing without flying up to it is impossible.
5. **The drone wears out too.** The longer and more aggressive the flight and the more rounds played, the higher the chance of a failure. Random numbers are shared by all teams, so failures are fair. Repairs between rounds cost tokens.
6. **Independent ground truth.** The correct answers are defined by the organisers' scenario (seed + fault table) before the run and are not derived from team answers.
