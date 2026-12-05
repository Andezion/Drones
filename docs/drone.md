# Drone

The drone has **no camera**. It "sees" the world through an acoustic sensor (microphone + spectrogram) and through the echo of its own signal. The participant (or their program) controls the drone, explores the room, finds equipment and determines its condition.

> All numerical parameters below are `[ASSUMPTION]` for the simulation. They are chosen close to a small indoor quadcopter (~1 kg class) and must be checked against manufacturer data (see [resources.md](resources.md)).

## Platform (in simulation)

| Parameter | Value | Comment |
|---|---|---|
| Type | quadcopter, 4 × two-blade propellers, propeller guards | indoor |
| Mass | 1.2 kg | |
| Max speed | 2 m/s (rule limit) | physically capable of more |
| Battery | 40 Wh | |
| Hover power | ~140 W | ~15-17 min of hover |
| Power on perch (motors off) | ~3 W | electronics and recording |
| Perch take-off / landing | ~5 s each | price of a "clean" measurement |
| Control | cascaded PID (position - velocity - attitude) | topic of the PID Control workshop |
| Position estimate | true position + noise = 0.1 m + slow drift | imitates indoor navigation |

## Sensors

| Sensor | Parameters | What it provides |
|---|---|---|
| Microphone (main) | omnidirectional MEMS, 48 kHz, on a boom 0.3 m above the body | audio stream for spectrum / level |
| Microphone array (optional) | 4 MEMS in a 10 cm square | direction to source (TDOA / GCC-PHAT) |
| Acoustic rangefinder | ultrasonic ~40 kHz, cone 30°, range 0.2-5 m | distance to obstacles ("echo map") |
| Motor telemetry | RPM of each motor, current | propeller noise frequencies are known - they can be cut out |
| Battery | charge %, voltage | return planning |

## Drone self-noise (the most important part)

The propellers produce:
- **tonal components** at the blade pass frequency `BPF = (number of blades) * (rpm) / 60` and its harmonics. At ~6000 rpm and 2 blades, BPF is ~200 Hz, then 400 Hz, 600 Hz and so on `[ASSUMPTION]`
- **broadband noise** (turbulence, propeller flow on the microphone)
- level at the microphone in hover `[ASSUMPTION]` ~75–85 dB. This is **comparable** to a machine at 1-2 m, i.e. SNR about 0 dB

How teams deal with it (their choice):
1. **Perch-listen**: land on a pad and stop the motors. Drone noise is 0, but ~10 s and take-off energy are spent
2. **Hover-listen + notch filters** at frequencies from motor telemetry (frequencies are known precisely)
3. **Spectral subtraction** using a drone noise profile recorded in an empty part of the hall
4. **Microphone on a boom** or pointed away from the propellers (geometry fixed by the rules, identical for all)

## Operating modes

| # | Mode | What it does | When used |
|---|---|---|---|
| 1 | **Listen** | the drone does not move (hover or landed) and accumulates a spectrum | accurate spectrogram and acoustic profile of a machine. Valid measurement for points (>= 5 s) |
| 2 | **Ping** (sound / echo) | emits an ultrasonic pulse and listens for the reflection | distance to obstacles, map building to avoid collisions. During Ping the Listen recording is "dirty" |
| 3 | **Flight** | flies and estimates on the move where the "bad" sound comes from (level, unusual frequencies) | survey - "hear an anomaly - fly there - switch to Listen" |
| 4 | **Hold** | something went wrong - hover in place, alarm signal, waits for instructions | team program crash, low charge, loss of position estimate. After 30 s without a command, auto-landing starts |
| 5 | **Failure** | the drone cannot fly - controlled descent or fall | severe collision, battery depleted **or hard failure due to wear** (see [drone_wear.md](drone_wear.md)) |

### Mode transitions

```mermaid
stateDiagram-v2
    [*] --> Flight : take-off
    Flight --> Listen : stop at machine
    Listen --> Flight : measurement done
    Flight --> Ping : pulse ≤ 0.2 s
    Ping --> Flight
    Listen --> Hold : software crash / soft failure
    Flight --> Hold : software crash / soft failure / battery < 10%
    Hold --> Flight : continue command
    Hold --> Landing : 30 s without command / RTH
    Hold --> Failure : hard failure
    Flight --> Failure : collision / hard failure / 0% battery
    Landing --> [*]
    Failure --> [*] : attempt over
```

### Failures

The drone wears out - the longer and more aggressively it flies and the more rounds are played, the higher the chance of a failure. To keep this fair, all teams have **common random numbers** - identical behaviour gives identical failures. Between rounds the drone can be repaired for a limited number of maintenance tokens. The full model is described in [drone_wear.md](drone_wear.md).
