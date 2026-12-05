# 2. Competition mission

## Team objective

> With limited time and limited energy, inspect the hall, find all units, determine which of them are faulty and how, and submit a verifiable report **without safety violations**.

## Role of the drone

The drone serves as a **mobile acoustic laboratory**:
- carries the microphone to the equipment and measures at several points
- "sees" the space only through echoes (acoustic rangefinder) and the map it builds itself
- records telemetry that proves where and how each measurement was made

The drone has **no camera**, and **the machine layout map is not provided in advance** (only the hall outline, no-fly zones and start point are known).

## What teams receive

**Before the competition:**
- simulator + API (see [simulator.md](simulator.md))
- drone and microphone specifications (see [drone.md](drone.md))
- **catalogue of machine and fault types** with descriptions and sound examples (see [acoustic_model.md](acoustic_model.md))
- 5 **training scenarios** with open answers
- report format and scoring script (so teams can check themselves)

**Before an attempt:**
- hall outline, take-off / landing point, no-fly zones, perch pad positions
- range of the number of machines (e.g. "6 to 10")

**Not disclosed:** machine positions, their exact number, which are faulty, fault type

## Mission sequence

```mermaid
flowchart LR
    S0["0. Start<br/>Pre-check"] --> S1["1. Survey<br/>Flight + Ping"] --> S2["2. Localisation<br/>Measurements at<br/>several points"] --> S3["3. Measurement<br/>Listen: hover/perch"] --> S4["4. Return<br/>and landing"] --> S5["5. Report<br/>JSON"]
```

| Step | What happens | Drone mode |
|---|---|---|
| 0. Pre-flight | battery and sensor check, background calibration at the start point (drone on the ground, motors off) | Listen (on the ground) |
| 1. Survey | fly around the hall, build an obstacle map from echoes, find directions where it is louder | Flight + Ping |
| 2. Localisation | level measurements at several points around a suspicious area, source coordinate estimate | Flight + Listen (hover) |
| 3. Measurement | quality recording at each machine (>= 5 s hovering, or landing on a perch pad) | Listen |
| 4. Return | return to the start pad before time or energy runs out | Flight |
| 5. Report | upload the report in the defined format within 10 minutes after landing | - |

## Report format (machine-readable)

```json
{
  "team": "team_id",
  "run": 1,
  "machines": [
    {
      "id": "A",
      "position_m": [12.4, 5.1, 0.0],
      "level_db_at_1m": 86.2,
      "dominant_freq_hz": 148.0,
      "state": "abnormal",
      "fault": "bearing_defect",
      "confidence": 0.82,
      "evidence": "spectra/A.csv"
    }
  ],
  "inspection_priority": ["A", "D"]
}
```

The team assigns `id`. Matching with ground-truth machines is done by nearest position. Details in [scoring.md](scoring.md).

## Successful completion conditions

An attempt is **valid** if:
1. the drone returned and landed in the landing zone before the time limit (15 min of simulation time)
2. there were no severe safety violations (see [rules.md](rules.md))
3. the report was submitted on time and parses correctly

The mission is **successful from a maintenance point of view** if the report **finds all faulty machines** and every conclusion has a measurement confirmed by telemetry. This is exactly what the scoring weights reflect.

If the drone did not return (battery, crash), the attempt is not zeroed completely: measurements made before that count, but the team loses points for safety and efficiency. In other words, partial data from a real inspection round also has value.
