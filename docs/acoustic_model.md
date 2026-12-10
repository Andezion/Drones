# 6. Acoustic model

Describes **how the simulator generates the sound** heard by the drone's microphone. This same document (without hidden scenario parameters) is given to teams as the "catalogue of machines and faults".

## 6.1 Signal at the microphone

```
x(t) = Σ_i  g_i · s_i(t − r_i/c)          // machines
     + b(t)                                // hall background (diffuse)
     + d(t; rpm_1..4)                       // drone self-noise
     + n(t)                                // microphone noise
```

| Term | Model |
|---|---|
| `s_i(t)` | signature of machine i (6.2), normalised to the level at 1 m |
| `g_i` | attenuation: `20 * log10(r_i)` (spherical) + air absorption (ISO 9613-1, simplified) + obstacle shadow (-5...-15 dB if the direct line is blocked) |
| `r_i`, `c` | distance, c = 343 m/s |
| `b(t)` | pink noise + low-frequency hum, 70-80 dB(A), the same everywhere in the hall |
| `d(t)` | BPF harmonics of each motor (from current RPM) + broadband noise growing with thrust |
| `n(t)` | white microphone noise (MEMS self-noise ~30 dB(A)) |

**Optional (v2):** first reflections from walls and floor using the image source method. For validation we use an independent implementation in pyroomacoustics (see [validation_plan.md](validation_plan.md)).

## 6.2 Machine catalogue (normal profiles)

All frequencies for 50 Hz mains. `[ASSUMPTION]` - typical values, to be checked against literature.

| Type | Speed | Key tonal components | Level at 1 m |
|---|---|---|---|
| Electric motor (4-pole) | ~1480 rpm -> 1× ~ 24.7 Hz | 1×, 2×; magnetic hum 100 Hz (2× mains frequency), cooling fan noise | 80-85 dB(A) |
| Centrifugal pump (5 vanes) | ~2950 rpm -> 1× ~ 49 Hz | 1×, vane pass frequency 5× ~ 246 Hz | 82–88 dB(A) |
| Axial fan (6 blades) | ~1480 rpm | BPF = 6 * 24.7 ≈ 148 Hz and harmonics, broadband aerodynamic | 85–90 dB(A) |
| Reciprocating compressor | ~740 rpm -> 12.3 Hz | stroke impulses, rich harmonics | 88-95 dB(A) |
| Belt conveyor | rollers ~3 Hz | low-frequency knocks, broadband | 75-80 dB(A) |
| Air receiver (compressed air tank + pipework) | - (static) | weak 100 Hz hum carried by the pipework, broadband flow noise 200 Hz - 2 kHz, main candidate for `air_leak` | 70–75 dB(A) `[ASSUMPTION]` |

## 6.3 Fault catalogue

| Code | Fault | Where | Acoustic signature in the model | Real-world basis |
|---|---|---|---|---|
| `bearing_defect` | bearing outer race defect | motor, pump, fan | impact pulses at **BPFO** modulating a 2–5 kHz resonance | BPFO = (n/2) * f_r * (1 - (d/D) * cos of contact angle); for a 6205 bearing BPFO ~ 3.585 * f_r -> ~ 88.5 Hz at 24.7 Hz |
| `imbalance` | rotor imbalance | fan, motor | 1× component +8...+15 dB | 1× dominates in vibration diagnostics; it shows more weakly in acoustics `[ASSUMPTION]` |
| `cavitation` | cavitation | pump | broadband "crackle" 1–10 kHz, +6...+12 dB, random pulses | known acoustic sign of cavitation |
| `air_leak` | compressed air leak | compressor, pipeline | stationary hiss > 8 kHz (+6...+15 dB) | real detectors work in ultrasound (~40 kHz); the model takes the audible "tail" |
| `blade_damage` | blade damage | fan | BPF + ± 1× sidebands, increased 1× | rotor asymmetry |

**Fault strength** is set by the severity parameter {weak, medium, strong}, which determines the excess over normal. Scored scenarios use **medium and strong**; weak exists only in training scenarios (for those who want a harder task).

## 6.4 Scenario generation

Scenario = `seed` + YAML file:

```yaml
hall: {size: [30, 20, 6], background_dba: 75}
no_fly: [{rect: [0, 9, 30, 11]}]          # personnel walkway
perch_pads: [[5, 3], [15, 3], [25, 3], [5, 17], [15, 17], [25, 17]]
machines:
  - {id: M1, type: motor, pos: [4, 6],  level_1m: 83, state: normal}
  - {id: M2, type: motor, pos: [10, 6], level_1m: 84, state: bearing_defect, severity: medium}
  - {id: M5, type: pump,  pos: [20, 14], level_1m: 86, state: cavitation, severity: strong}
  # ...
```

Generation rules (identical for all scenarios):
- machines >= 4 m apart, >= 1.5 m from walls
- 6–10 machines, 1-4 faulty, at least 3 different types
- every machine has an accessible point within 3 m outside no-fly zones
- every perch pad is <= 3 m from some machine (not necessarily every machine has one)

## 6.5 Model limitations

- Point, omnidirectional sources. Real machines are extended and directional
- No reverberation (in v1), so levels at distance >= 5 m are **underestimated** compared with a real hall. Localisation in simulation is therefore easier than in reality
- Fault signatures are **synthetic** and simplified. That is why claim C1 is checked on **real** recordings (MIMII), not on our generator
- Drone noise is parametric. Comparison with real recordings (e.g. DREGON) has to be done separately
