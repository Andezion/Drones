# 1. Industrial scenario

## Environment

**Utility hall of a manufacturing plant**: pumps + compressors + ventilation. A typical place with a lot of rotating equipment and few people.

| Parameter | Value in the scenario | Comment |
|---|---|---|
| Hall size | 30 * 20 m, height 6 m | `[ASSUMPTION]` typical small hall |
| Equipment | 6-10 units | motors, pumps, fans, compressors, conveyor |
| Background noise | 70–80 dB(A), diffuse | ventilation, distant lines `[ASSUMPTION]` |
| Noise near machines | 80–95 dB(A) at 1 m | `[ASSUMPTION]`, check against literature |
| Obstacles | pipelines, racks, guards | create acoustic "shadows" and reflections |
| No-fly zones | personnel walkway, hot exhaust, exposed belt | modelled as no-fly zones |
| Lighting | not used | the drone has no camera, this is a task condition |

## Problem

Rotating equipment degrades gradually - bearing wear, imbalance, pump cavitation, compressed air leaks, belt slip. Many of these defects **change the sound** before they cause a stoppage.

Current practice:
- **Critical equipment** is fitted with stationary vibration sensors (online monitoring). This is expensive, so it covers only part of the fleet
- **The rest** is checked by technicians on regular rounds (route-based inspection) - by ear, with a handheld vibrometer, with an ultrasonic leak detector

Problems with inspection rounds:
1. **Time.** A round of a large hall takes hours, so it is done rarely
2. **Noise and safety.** Staff work at levels above 85 dB(A). Under Directive 2003/10/EC this is the upper exposure action value; the exposure limit value is 87 dB(A)
3. **Access.** Fans under the ceiling, equipment behind guards, areas with hot surfaces or explosive atmospheres (ATEX)
4. **Subjectivity.** "By ear" depends on the person's experience, and results are hard to compare between rounds

## What information the mission provides

For each unit:
- **where it is** (coordinates, check against the hall plan)
- **noise level** at a reference point (dB)
- **dominant frequencies / spectrum** as evidence
- **condition**: normal / anomaly
- **assumed fault type** and confidence

Plus a **priority list of "where to send the technician"**

## Who uses the result

| User | What they do with the result |
|---|---|
| Reliability engineer | decides which machines to check with vibration diagnostics |
| Maintenance planner | creates work orders, plans shutdowns |
| Occupational safety specialist (HSE) | gets a noise level map by zone |

## Why a drone

- **Movable measurement point.** Measurements at several points make it possible to localise a source even with a single microphone (from level decay with distance)
- **Access** to places that are difficult or dangerous for a person (height, guards, ATEX `[in reality requires a special certified design]`)
- **Repeatability.** The same route and the same measurement points on every round make results comparable over time
- **Screening, not replacement.** The drone quickly filters out "suspicious" machines, while precise diagnostics is done with traditional methods. We honestly position the solution as a **primary screening tool**

**Main counter-argument:** the drone itself is loud. That is exactly why it is a good basis for a competition: teams have to solve a real engineering problem, not just fly from point A to point B.

## What the simulation represents and what it omits

| Represented | Simplified or omitted |
|---|---|
| Hall geometry, obstacles, no-fly zones | Complex reverberation (only a simple model or first reflections) |
| Point sources with spectral signatures | Directivity of machine emission |
| Spherical attenuation, air absorption | Wind noise from propeller flow on the microphone (only as additive noise) |
| Hall background noise | People, forklifts, non-stationary events (partly, as an option) |
| Drone self-noise (BPF harmonics + broadband) | Electromagnetic interference, airframe vibration on the microphone |
| Drone positioning errors (position estimate noise) | Real GPS-denied navigation (SLAM), communication failures |
| Battery model | Temperature, battery ageing |
