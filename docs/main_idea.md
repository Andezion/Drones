# Acoustic Drone Inspector - main idea

## In one paragraph

We are building a 3D simulator of an industrial room and of a drone flying in it. Inside are electric motors, pumps, fans, compressors and other industrial units, each with its own acoustic profile. Some units are healthy, others have artificially modelled faults. The participant controls a drone that has **no camera** - it learns about its surroundings only through an acoustic sensor. The task is to explore the hall, find the equipment, determine its condition and write a report.

The visual style is a dark room, simple geometry, glowing acoustic waves, colour indicators and spectrograms. The space "appears" as the drone hears it (echoes, sound sources).

## What kind of competition this is

- **Format:** the same hidden arena (scenario) for all teams, 3 official scored attempts, each with different faults. Teams know in advance that the hall contains healthy and faulty machines, but not which ones. Results are judged by the number of faults found, the accuracy of their localisation and the correctness of their classification. See [scoring.md](scoring.md).
- **What teams do:** play our game and see what happens. Either play manually or plug in their own code.
- **What is scored:** whether faulty machines are found correctly, whether the fault type is correct, coordinate accuracy, measurement quality, efficiency, safety and speed. Details in [scoring.md](scoring.md).

## Why this is interesting and fair

| Task question | Our answer |
|---|---|
| What is the industrial problem? | Equipment inspection rounds "by ear" are slow, take place in noise above 85 dB(A) and in hard-to-reach places. See [industrial_scenario.md](industrial_scenario.md) |
| Why a drone? | A mobile measurement point - it reaches equipment under the ceiling, behind guards and in hazardous zones, and measures at several points, which makes source localisation possible |
| How is the drone's own noise handled? | Propeller noise is modelled in the simulator. Teams choose whether to listen while hovering (with filtering) or to land and stop the motors. See [drone.md](drone.md) |
| How do we prove feasibility? | Real recordings (MIMII dataset) + independent acoustic model (pyroomacoustics) + time and energy analysis. See [validation_plan.md](validation_plan.md) |

## What we do NOT claim

- We do not claim that a real drone capable of this already exists - that has to be verified separately on hardware.
- Results in a simplified simulation do not prove that it works in a real hall. We explicitly list what the simulation omits (see [industrial_scenario.md](industrial_scenario.md#what-the-simulation-represents-and-what-it-omits)).
