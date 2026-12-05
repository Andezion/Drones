# 9. Resources: data, software, models, hardware

For each resource: purpose, source, why it fits, limitations, licence.
Marks: **[VERIFIED]** - checked by us against the primary source, **[TO VERIFY]** - to be checked before submission.

## 9.1 Data

| Resource | Purpose | Source | Why it fits | Limitations | Licence |
|---|---|---|---|---|---|
| **MIMII** (Malfunctioning Industrial Machine Investigation and Inspection) | C1 - separability of normal/abnormal on real sounds | Purohit et al., 2019; Zenodo | real recordings of fans, pumps, valves, slide rails in factory noise; SNR variants +6/0/-6 dB | recorded with a stationary 8-channel array, not from a drone; only normal/abnormal label, no fault type | CC BY-SA 4.0 [TO VERIFY] |
| **DCASE 2020 Task 2** (dev set) | anomaly detection benchmark and baseline | dcase.community | ready baseline (autoencoder), comparable metrics | partly overlaps with MIMII/ToyADMOS | [TO VERIFY] |
| **DREGON** (Strauss et al., 2018) | C5 - real propeller noise on onboard microphones | IROS 2018, project site | recordings of drone noise at various RPM from an onboard array | specific drone and mounting, not our geometry | [TO VERIFY] |
| **CWRU Bearing Data** | 6205 bearing parameters (BPFO/BPFI) for the model | Case Western Reserve Univ. | widely accepted reference defect frequencies | this is **vibration**, not sound; used only for frequencies | open data [TO VERIFY] |
| **Synthetic signatures** | competition scenarios | our generator ([acoustic_model](acoustic_model.md)) | full control, known ground truth | **synthetic** - does not by itself confirm realism | ours |

**Measured vs synthetic data:** documents and plots always state the source (`MIMII`, `synthetic`, `pyroomacoustics`).

## 9.2 Models

| Model | What it represents | Inputs -> outputs | Simplifications |
|---|---|---|---|
| Sound propagation | spherical attenuation + absorption + shadow | positions, source spectrum -> spectrum at microphone | no reverberation (v1), point sources |
| Machine signatures | normal + 5 faults | type, RPM, severity -> signal | synthetic, parametric |
| Drone noise | BPF harmonics + broadband | RPM of 4 motors, thrust -> signal | ignores airframe vibration and turbulence at the microphone |
| Drone dynamics | point mass + cascaded PID | target -> trajectory | no aerodynamics, no ground effect |
| Battery | constant power per mode | mode, time -> charge | no dependence on temperature and voltage |

## 9.3 Software

| Software | Purpose | Licence | Version |
|---|---|---|---|
| **raylib** | 3D visualisation, window, input | zlib | pin in `CMakeLists.txt` |
| C++17, CMake | simulator core | - | - |
| **pyroomacoustics** | independent acoustics check (C2) | MIT | record when used |
| numpy, scipy | DSP, least squares, statistics | BSD | record |
| librosa | mel spectra (C1) | ISC | record |
| scikit-learn / PyTorch | ML baseline (C1, optional) | BSD / BSD-style | record |
| yaml-cpp, nlohmann/json | scenarios, protocol | MIT | record |

For reproducibility, every result record states the git hash, package versions (`pip freeze`) and seed.

## 9.4 Proposed hardware (for a future physical version)

We buy and build nothing. Below are the **required capabilities**; specific models are given as examples.

| Component | Required capability | Example | Status |
|---|---|---|---|
| Indoor quadcopter | ~1 kg, propeller guards, GPS-denied flight, open autopilot | PX4 / ArduPilot platform (e.g. Holybro PX4 Vision) | design assumption |
| Indoor positioning | error <= 0.1-0.2 m | optical flow + ToF / UWB / arena motion capture | design assumption |
| Microphone | digital MEMS, >= 48 kHz, SNR >= 60 dB | InvenSense ICS-43434 (I²S) | specifications [TO VERIFY] against datasheet |
| Onboard computer | audio + telemetry recording | Raspberry Pi 4/5 class | design assumption |
| Ultrasonic rangefinder | 0.2-5 m | typical 40 kHz sonars | design assumption |
| Reference sound level meter | class 1 (IEC 61672) | - | for organisers |
| Machine simulators | playback of signatures at a calibrated level | active monitors | design assumption |

## 9.5 Regulatory references

| Document | Used for |
|---|---|
| Directive 2003/10/EC (noise at work) | 80 / 85 dB(A) action values, 87 dB(A) limit -> scenario motivation |
| ISO 9613-1 | atmospheric sound absorption |
| IEC 61672-1 | sound level meter class for ground truth |
| ISO 17359 / ISO 20816 | condition monitoring and vibration diagnostics context |
| Regulation (EU) 2019/947 + ULC rules (Poland) | flight regulation, applicability to indoor [TO VERIFY] |
