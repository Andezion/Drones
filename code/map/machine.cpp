#include "map/machine.h"

#include "raymath.h"
#include "rlgl.h"

#include <algorithm>
#include <cmath>

using namespace acoustics;

namespace {

const Color MOTOR_BLUE = {  60,  90, 140, 255 };
const Color PUMP_GREEN = {  50, 120,  90, 255 };
const Color FAN_GRAY = { 120, 125, 130, 255 };
const Color COMP_RED = { 150,  60,  50, 255 };
const Color DARK = {  45,  45,  50, 255 };
const Color PIPE = { 160, 150, 120, 255 };
const Color TANK = { 170, 170, 165, 255 };
const Color BELT = {  30,  30,  30, 255 };

constexpr float BPFO_RATIO = 3.585f; 
constexpr int FAN_BLADES = 6;
constexpr int PUMP_VANES = 5;

float severity_excess_db(Severity s) {
    switch (s) {
    case Severity::Weak:   return 4.0f;
    case Severity::Medium: return 8.0f;
    case Severity::Strong: return 12.0f;
    }
    return 8.0f;
}

Vector3 shrink(Vector3 size, float inset) {
    return { fmaxf(size.x - 2.0f * inset, 0.01f), fmaxf(size.y - 2.0f * inset, 0.01f), fmaxf(size.z - 2.0f * inset, 0.01f) };
}

void draw_box(Vector3 c, Vector3 size, Color color, bool wire) {
    if (wire) {
        DrawCubeWiresV(c, size, color);
    } else {
        DrawCubeV(c, size, color);
    }
}

void boost_tone(Spectrum &s, float freq, float db) {
    for (Tone &t : s.tones) {
        if (fabsf(t.freq_hz - freq) < 0.01f) {
            t.level_db += db;
            return;
        }
    }
}

}

const char *machine_type_name(MachineType t) {
    switch (t) {
    case MachineType::Motor:       return "motor";
    case MachineType::Pump:        return "pump";
    case MachineType::Fan:         return "fan";
    case MachineType::Compressor:  return "compressor";
    case MachineType::Conveyor:    return "conveyor";
    case MachineType::AirReceiver: return "air_receiver";
    }
    return "?";
}

const char *machine_state_name(MachineState s) {
    switch (s) {
    case MachineState::Normal:        return "normal";
    case MachineState::BearingDefect: return "bearing_defect";
    case MachineState::Imbalance:     return "imbalance";
    case MachineState::Cavitation:    return "cavitation";
    case MachineState::AirLeak:       return "air_leak";
    case MachineState::BladeDamage:   return "blade_damage";
    }
    return "?";
}

Machine::Machine(const MachineDef &def) : def_(def) {
    build_parts();
    build_spectrum();
    build_colors();
}

void Machine::add_box(Vector3 center, Vector3 size, Color color) {
    parts_.push_back({ Kind::Box, center, size, 0.0f, color, false });
}

void Machine::add_cyl(Vector3 a, Vector3 b, float r, Color color, bool shell) {
    parts_.push_back({ Kind::Cylinder, a, b, r, color, shell });
}

void Machine::add_sphere(Vector3 c, float r, Color color) {
    parts_.push_back({ Kind::Sphere, c, c, r, color, false });
}

void Machine::build_parts() {
    switch (def_.type) {
    case MachineType::Motor:
        add_box({ 0.0f, 0.15f, 0.0f }, { 3.2f, 0.3f, 1.4f }, DARK);
        add_box({ -0.9f, 0.5f, 0.0f }, { 0.3f, 0.4f, 1.0f }, DARK);
        add_box({ 0.5f, 0.5f, 0.0f }, { 0.3f, 0.4f, 1.0f }, DARK);
        add_cyl({ -1.2f, 1.0f, 0.0f }, { 0.9f, 1.0f, 0.0f }, 0.65f, MOTOR_BLUE);   
        add_cyl({ -1.6f, 1.0f, 0.0f }, { -1.2f, 1.0f, 0.0f }, 0.58f, MOTOR_BLUE);
        add_cyl({ 0.9f, 1.0f, 0.0f }, { 1.05f, 1.0f, 0.0f }, 0.38f, DARK);        
        add_cyl({ 1.05f, 1.0f, 0.0f }, { 1.6f, 1.0f, 0.0f }, 0.1f, PIPE);         
        add_box({ -0.1f, 1.78f, 0.0f }, { 0.6f, 0.3f, 0.5f }, DARK);              
        colliders_.push_back({ { 0.0f, 1.0f, 0.0f }, { 3.3f, 2.0f, 1.4f } });
        emitter_local_ = { -0.2f, 1.0f, 0.0f };
        fault_local_ = { 1.0f, 1.0f, 0.0f };
        break;

    case MachineType::Pump:
        add_box({ 0.0f, 0.15f, 0.0f }, { 3.6f, 0.3f, 1.4f }, DARK);
        add_cyl({ -1.7f, 0.85f, 0.0f }, { -0.3f, 0.85f, 0.0f }, 0.5f, MOTOR_BLUE); 
        add_cyl({ -0.3f, 0.85f, 0.0f }, { 0.3f, 0.85f, 0.0f }, 0.18f, DARK);       
        add_box({ 0.62f, 0.35f, 0.0f }, { 0.5f, 0.4f, 0.6f }, DARK);              
        add_cyl({ 0.3f, 0.95f, 0.0f }, { 0.95f, 0.95f, 0.0f }, 0.8f, PUMP_GREEN);  
        add_cyl({ 0.95f, 0.95f, 0.0f }, { 2.2f, 0.95f, 0.0f }, 0.3f, PIPE);        
        add_cyl({ 2.2f, 0.95f, 0.0f }, { 2.3f, 0.95f, 0.0f }, 0.45f, PIPE);
        add_cyl({ 0.62f, 1.7f, 0.0f }, { 0.62f, 3.2f, 0.0f }, 0.25f, PIPE);        
        add_cyl({ 0.62f, 3.2f, 0.0f }, { 0.62f, 3.3f, 0.0f }, 0.4f, PIPE);
        colliders_.push_back({ { 0.25f, 0.95f, 0.0f }, { 4.1f, 1.9f, 1.7f } });
        colliders_.push_back({ { 0.62f, 2.55f, 0.0f }, { 0.9f, 1.5f, 0.9f } });
        emitter_local_ = { 0.62f, 0.95f, 0.0f };
        fault_local_ = emitter_local_;
        break;

    case MachineType::Fan:
        add_box({ 0.0f, 0.1f, 0.0f }, { 1.2f, 0.2f, 4.4f }, DARK);
        add_box({ 0.0f, 1.3f, -1.9f }, { 0.3f, 2.4f, 0.25f }, DARK);
        add_box({ 0.0f, 1.3f, 1.9f }, { 0.3f, 2.4f, 0.25f }, DARK);
        add_cyl({ -0.6f, 3.0f, 0.0f }, { 0.6f, 3.0f, 0.0f }, 2.0f, FAN_GRAY, true); 
        add_cyl({ -0.35f, 3.0f, 0.0f }, { 0.25f, 3.0f, 0.0f }, 0.38f, DARK);      
        add_cyl({ 0.25f, 3.0f, 0.0f }, { 0.9f, 3.0f, 0.0f }, 0.42f, MOTOR_BLUE);     
        add_box({ 0.75f, 3.0f, 0.0f }, { 0.08f, 4.0f, 0.12f }, DARK);               
        add_box({ 0.75f, 3.0f, 0.0f }, { 0.08f, 0.12f, 4.0f }, DARK);
        colliders_.push_back({ { 0.0f, 2.6f, 0.0f }, { 1.9f, 5.2f, 4.4f } });
        emitter_local_ = { 0.0f, 3.0f, 0.0f };
        fault_local_ = emitter_local_;
        break;

    case MachineType::Compressor:
        add_box({ 0.0f, 0.2f, 0.0f }, { 4.2f, 0.4f, 2.2f }, DARK);
        add_box({ 0.3f, 1.0f, 0.0f }, { 2.4f, 1.2f, 1.6f }, COMP_RED);             
        add_cyl({ -0.3f, 1.6f, 0.0f }, { -0.3f, 3.0f, 0.0f }, 0.42f, COMP_RED);   
        add_cyl({ 0.9f, 1.6f, 0.0f }, { 0.9f, 3.0f, 0.0f }, 0.42f, COMP_RED);
        add_box({ -0.3f, 3.15f, 0.0f }, { 1.0f, 0.3f, 1.0f }, DARK);               
        add_box({ 0.9f, 3.15f, 0.0f }, { 1.0f, 0.3f, 1.0f }, DARK);
        add_cyl({ -1.35f, 1.15f, 0.0f }, { -1.1f, 1.15f, 0.0f }, 0.95f, DARK);     
        add_cyl({ -1.1f, 1.15f, 0.0f }, { -0.9f, 1.15f, 0.0f }, 0.12f, PIPE);
        add_cyl({ -0.3f, 3.3f, 0.0f }, { -0.3f, 3.45f, 0.0f }, 0.1f, PIPE);        
        add_cyl({ 0.9f, 3.3f, 0.0f }, { 0.9f, 3.45f, 0.0f }, 0.1f, PIPE);
        add_cyl({ -0.4f, 3.45f, 0.0f }, { 1.8f, 3.45f, 0.0f }, 0.12f, PIPE);
        add_cyl({ 1.8f, 3.45f, 0.0f }, { 1.8f, 0.4f, 0.0f }, 0.12f, PIPE);
        colliders_.push_back({ { 0.0f, 1.05f, 0.0f }, { 4.2f, 2.1f, 2.2f } });
        colliders_.push_back({ { 0.6f, 2.8f, 0.0f }, { 2.9f, 1.6f, 1.2f } });
        emitter_local_ = { 0.3f, 1.6f, 0.0f };
        fault_local_ = emitter_local_;
        break;

    case MachineType::Conveyor: {
        add_box({ 0.0f, 1.15f, -0.85f }, { 16.0f, 0.25f, 0.12f }, DARK);            
        add_box({ 0.0f, 1.15f, 0.85f }, { 16.0f, 0.25f, 0.12f }, DARK);
        add_box({ 0.0f, 1.3f, 0.0f }, { 15.6f, 0.06f, 1.5f }, BELT);              
        for (float x = -7.0f; x <= 7.01f; x += 3.5f) {
            add_box({ x, 0.525f, -0.85f }, { 0.12f, 1.05f, 0.12f }, DARK);
            add_box({ x, 0.525f, 0.85f }, { 0.12f, 1.05f, 0.12f }, DARK);
        }
        for (float x = -6.0f; x <= 6.01f; x += 2.0f) {
            add_cyl({ x, 0.6f, -0.75f }, { x, 0.6f, 0.75f }, 0.07f, PIPE);         
        }
        add_cyl({ -7.8f, 1.15f, -0.75f }, { -7.8f, 1.15f, 0.75f }, 0.3f, PIPE);     
        add_cyl({ 7.8f, 1.15f, -0.75f }, { 7.8f, 1.15f, 0.75f }, 0.3f, PIPE);
        add_cyl({ 7.8f, 1.15f, 0.8f }, { 7.8f, 1.15f, 1.5f }, 0.28f, MOTOR_BLUE);  
        colliders_.push_back({ { 0.0f, 0.72f, 0.3f }, { 16.2f, 1.45f, 2.5f } });
        emitter_local_ = { 0.0f, 1.2f, 0.0f };
        fault_local_ = emitter_local_;
        break;
    }

    case MachineType::AirReceiver:
        for (int k = 0; k < 3; ++k) {
            const float a = (90.0f + 120.0f * k) * DEG2RAD;
            add_box({ 0.8f * cosf(a), 0.45f, 0.8f * sinf(a) }, { 0.15f, 0.9f, 0.15f }, DARK);
        }
        add_cyl({ 0.0f, 1.4f, 0.0f }, { 0.0f, 5.2f, 0.0f }, 1.1f, TANK);           
        add_sphere({ 0.0f, 1.4f, 0.0f }, 1.1f, TANK);
        add_sphere({ 0.0f, 5.2f, 0.0f }, 1.1f, TANK);
        add_cyl({ 0.0f, 6.25f, 0.0f }, { 0.0f, 6.8f, 0.0f }, 0.1f, PIPE);          
        add_sphere({ 0.0f, 3.2f, 1.12f }, 0.15f, PIPE);                             
        add_cyl({ 1.0f, 2.0f, 0.0f }, { 2.4f, 2.0f, 0.0f }, 0.14f, PIPE);           
        add_cyl({ 1.68f, 2.0f, 0.0f }, { 1.8f, 2.0f, 0.0f }, 0.26f, PIPE);          
        add_cyl({ 2.4f, 2.0f, 0.0f }, { 2.4f, 0.0f, 0.0f }, 0.14f, PIPE);
        add_box({ 2.4f, 1.2f, 0.0f }, { 0.32f, 0.32f, 0.32f }, COMP_RED);          
        colliders_.push_back({ { 0.0f, 3.4f, 0.0f }, { 2.3f, 6.8f, 2.3f } });
        colliders_.push_back({ { 1.8f, 1.1f, 0.0f }, { 1.5f, 2.2f, 0.6f } });
        emitter_local_ = { 0.0f, 3.0f, 0.0f };
        fault_local_ = { 1.74f, 2.0f, 0.0f };
        break;
    }
}

float Machine::rotation_hz() const {
    switch (def_.type) {
    case MachineType::Motor: return 1480.0f / 60.0f;
    case MachineType::Pump: return 2950.0f / 60.0f;
    case MachineType::Fan: return 1480.0f / 60.0f;
    case MachineType::Compressor: return 740.0f / 60.0f;
    case MachineType::Conveyor: return 3.0f;
    case MachineType::AirReceiver: return 0.0f;
    }
    return 0.0f;
}

void Machine::build_spectrum() {
    const float L = def_.level_1m;
    const float fr = rotation_hz();
    Spectrum &s = spectrum_;

    switch (def_.type) {
    case MachineType::Motor:
        s.tones = { { fr, L - 6.0f }, { 2.0f * fr, L - 10.0f }, { 100.0f, L - 2.0f } }; 
        s.bands = { { 300.0f, 2000.0f, L - 12.0f } };                                     
        break;
    case MachineType::Pump:
        s.tones = { { fr, L - 6.0f }, { PUMP_VANES * fr, L - 1.0f }, { 2.0f * PUMP_VANES * fr, L - 9.0f } };
        s.bands = { { 100.0f, 3000.0f, L - 12.0f } };
        break;
    case MachineType::Fan: {
        const float bpf = FAN_BLADES * fr;
        s.tones = { { fr, L - 14.0f }, { bpf, L - 1.0f }, { 2.0f * bpf, L - 6.0f }, { 3.0f * bpf, L - 10.0f } };
        s.bands = { { 100.0f, 4000.0f, L - 10.0f } };
        break;
    }
    case MachineType::Compressor:
        for (int k = 1; k <= 8; ++k) {
            s.tones.push_back({ k * fr, L - 3.0f - 1.5f * k }); 
        }
        s.bands = { { 200.0f, 4000.0f, L - 12.0f } };
        break;
    case MachineType::Conveyor:
        s.bands = { { 50.0f, 1000.0f, L - 3.0f } }; 
        break;
    case MachineType::AirReceiver:
        s.tones = { { 100.0f, L - 8.0f } };
        s.bands = { { 200.0f, 2000.0f, L - 6.0f } };
        break;
    }

    const float ex = severity_excess_db(def_.severity);
    switch (def_.state) {
    case MachineState::Normal:
        break;
    case MachineState::BearingDefect:
        s.tones.push_back({ BPFO_RATIO * fr, L - 18.0f + ex });
        s.bands.push_back({ 2000.0f, 5000.0f, L - 14.0f + ex });
        break;
    case MachineState::Imbalance:
        boost_tone(s, fr, ex + 4.0f);
        break;
    case MachineState::Cavitation:
        s.bands.push_back({ 1000.0f, 10000.0f, L - 12.0f + ex });
        break;
    case MachineState::AirLeak:
        s.bands.push_back({ 8000.0f, 16000.0f, L - 2.0f + ex });
        break;
    case MachineState::BladeDamage: {
        const float bpf = FAN_BLADES * fr;
        boost_tone(s, fr, ex);
        s.tones.push_back({ bpf - fr, L - 12.0f + ex });
        s.tones.push_back({ bpf + fr, L - 12.0f + ex });
        break;
    }
    }
}

float Machine::dominant_hz() const {
    float best_f = 0.0f;
    float best_l = -1000.0f;
    for (const Tone &t : spectrum_.tones) {
        if (t.freq_hz >= 20.0f && t.freq_hz <= 8000.0f && t.level_db > best_l) {
            best_l = t.level_db;
            best_f = t.freq_hz;
        }
    }
    if (best_f > 0.0f) {
        return best_f;
    }
    for (const Band &b : spectrum_.bands) {
        if (b.level_db > best_l) {
            best_l = b.level_db;
            best_f = sqrtf(b.lo_hz * b.hi_hz);
        }
    }
    return best_f;
}

void Machine::build_colors() {
    tone_color_ = freq_color(dominant_hz(), 0.85f);

    float best = -1000.0f;
    hf_color_ = freq_color(4000.0f, 0.5f);
    for (const Band &b : spectrum_.bands) {
        const float lo = fmaxf(b.lo_hz, HF_SPLIT_HZ);
        if (b.hi_hz <= lo) {
            continue;
        }
        const float level = b.level_db + 10.0f * log10f(logf(b.hi_hz / lo) / logf(b.hi_hz / b.lo_hz));
        if (level > best) {
            best = level;
            const float sat = 1.0f - Clamp(log10f(b.hi_hz / lo) / 1.3f, 0.0f, 0.85f);
            hf_color_ = freq_color(sqrtf(lo * b.hi_hz), sat);
        }
    }
}

Vector3 Machine::to_world(Vector3 local) const {
    const Vector3 r = Vector3RotateByAxisAngle(local, { 0.0f, 1.0f, 0.0f }, def_.yaw_deg * DEG2RAD);
    return Vector3Add(r, def_.position);
}

Vector3 Machine::emitter() const {
    return to_world(emitter_local_);
}

Vector3 Machine::fault_point() const {
    return to_world(fault_local_);
}

std::vector<BoundingBox> Machine::colliders() const {
    std::vector<BoundingBox> out;
    for (const LocalBox &b : colliders_) {
        const Vector3 h = Vector3Scale(b.size, 0.5f);
        BoundingBox box = { { 1e9f, 1e9f, 1e9f }, { -1e9f, -1e9f, -1e9f } };
        for (int i = 0; i < 8; ++i) {
            const Vector3 corner = {
                b.center.x + ((i & 1) ? h.x : -h.x),
                b.center.y + ((i & 2) ? h.y : -h.y),
                b.center.z + ((i & 4) ? h.z : -h.z),
            };
            const Vector3 w = to_world(corner);
            box.min = Vector3Min(box.min, w);
            box.max = Vector3Max(box.max, w);
        }
        out.push_back(box);
    }
    return out;
}

float Machine::pulse_period() const {
    if (def_.type == MachineType::Conveyor) {
        return 0.9f;
    }
    const float fr = rotation_hz();
    if (fr <= 0.0f) {
        return 2.6f;
    }
    return Clamp(25.0f / fr, 0.45f, 2.1f);
}

float Machine::pulse_tau() const {
    switch (def_.type) {
    case MachineType::Motor: return 0.25f;
    case MachineType::Pump: return 0.2f;
    case MachineType::Fan: return 0.15f;
    case MachineType::Compressor: return 0.14f;
    case MachineType::Conveyor: return 0.08f;
    case MachineType::AirReceiver: return 0.7f;
    }
    return 0.2f;
}

float Machine::pulse_amp(int n) const {
    float a = 1.0f;
    if (def_.type == MachineType::Compressor) {
        a = 1.2f;
    } else if (def_.type == MachineType::Conveyor) {
        a = 0.5f + 0.7f * hash01(static_cast<uint32_t>(n), 77u); 
    } else if (def_.type == MachineType::AirReceiver) {
        a = 0.4f;
    }

    if (def_.state == MachineState::BladeDamage) {
        a *= (n % 2 == 0) ? 1.35f : 0.45f; 
    } else if (def_.state == MachineState::Imbalance) {
        a *= 1.3f + 0.3f * sinf(static_cast<float>(n) * 1.3f);
    }
    return a;
}

float Machine::hf_modulation(float t, uint32_t seed) const {
    switch (def_.state) {
    case MachineState::BearingDefect: {
        const float rate = BPFO_RATIO / pulse_period();
        const float x = t * rate;
        const float ph = x - floorf(x);
        return 0.25f + 0.75f * expf(-ph / 0.12f) * (0.6f + 0.4f * hash01(seed, static_cast<uint32_t>(x)));
    }
    case MachineState::Cavitation: {
        const float h = hash01(seed, static_cast<uint32_t>(t * 18.0f));
        return h > 0.8f ? (h - 0.8f) * 5.0f : 0.0f;
    }
    case MachineState::AirLeak:
        return 0.55f + 0.45f * hash01(seed, static_cast<uint32_t>(t * 40.0f));
    default:
        return 0.3f + 0.2f * hash01(seed, static_cast<uint32_t>(t * 10.0f));
    }
}

void Machine::push_transform(float t) const {
    rlPushMatrix();
    rlTranslatef(def_.position.x, def_.position.y, def_.position.z);
    rlRotatef(def_.yaw_deg, 0.0f, 1.0f, 0.0f);
    if (def_.state == MachineState::Imbalance) {
        const float w = 2.0f * PI * t / pulse_period();
        rlTranslatef(0.0f, 0.04f * sinf(w), 0.04f * cosf(w));
    }
}

void Machine::draw_parts(Mode mode, Color wire, float inset) const {
    for (const Part &p : parts_) {
        if (p.shell && mode == Mode::Mask) {
            continue;
        }
        const bool as_wire = mode == Mode::Wire || p.shell;
        const Color c = mode == Mode::Mask ? BLACK : (mode == Mode::Wire ? wire : p.color);

        switch (p.kind) {
        case Kind::Box:
            draw_box(p.a, mode == Mode::Mask ? shrink(p.b, inset) : p.b, c, as_wire);
            break;
        case Kind::Cylinder:
            if (as_wire) {
                DrawCylinderWiresEx(p.a, p.b, p.r, p.r, p.shell ? 24 : 12, c);
                if (p.shell) {
                    for (int k = 1; k < 4; ++k) {
                        const Vector3 m = Vector3Lerp(p.a, p.b, k / 4.0f);
                        DrawCircle3D(m, p.r, { 0.0f, 1.0f, 0.0f }, 90.0f, c);
                    }
                }
            } else {
                Vector3 a = p.a;
                Vector3 b = p.b;
                if (mode == Mode::Mask) {
                    const Vector3 dir = Vector3Normalize(Vector3Subtract(b, a));
                    a = Vector3Add(a, Vector3Scale(dir, inset));
                    b = Vector3Subtract(b, Vector3Scale(dir, inset));
                }
                const float r = mode == Mode::Mask ? fmaxf(p.r - inset, 0.01f) : p.r;
                DrawCylinderEx(a, b, r, r, 16, c);
            }
            break;
        case Kind::Sphere:
            if (as_wire) {
                DrawSphereWires(p.a, p.r, 8, 14, c);
            } else {
                DrawSphereEx(p.a, mode == Mode::Mask ? fmaxf(p.r - inset, 0.01f) : p.r, 10, 14, c);
            }
            break;
        }
    }
}

void Machine::draw_moving(Mode mode, Color wire, float inset, float t) const {
    const bool as_wire = mode == Mode::Wire;
    auto color = [&](Color own) { return mode == Mode::Mask ? BLACK : (as_wire ? wire : own); };

    switch (def_.type) {
    case MachineType::Fan: {
        const float spin = t * 0.7f * 360.0f;
        for (int k = 0; k < FAN_BLADES; ++k) {
            const bool broken = k == 0 && def_.state == MachineState::BladeDamage;
            const float len = broken ? 0.9f : 1.5f;
            rlPushMatrix();
            rlTranslatef(0.0f, 3.0f, 0.0f);
            rlRotatef(spin + k * 360.0f / FAN_BLADES, 1.0f, 0.0f, 0.0f);
            rlRotatef(25.0f, 0.0f, 1.0f, 0.0f); 
            Vector3 size = { 0.06f, len, 0.45f };
            if (mode == Mode::Mask) {
                size = shrink(size, inset * 0.3f);
            }
            draw_box({ 0.0f, 0.4f + len / 2.0f, 0.0f }, size, color(FAN_GRAY), as_wire);
            rlPopMatrix();
        }
        break;
    }
    case MachineType::Compressor: {
        if (mode == Mode::Mask) {
            break;
        }
        const float spin = t * 0.5f * 360.0f;
        for (int k = 0; k < 2; ++k) {
            rlPushMatrix();
            rlTranslatef(-1.37f, 1.15f, 0.0f);
            rlRotatef(spin + k * 90.0f, 1.0f, 0.0f, 0.0f);
            draw_box({ 0.0f, 0.0f, 0.0f }, { 0.03f, 1.8f, 0.12f }, color(PIPE), as_wire);
            rlPopMatrix();
        }
        break;
    }
    case MachineType::Conveyor: {
        if (mode == Mode::Mask) {
            break;
        }
        const float offset = fmodf(t * 1.2f, 2.0f);
        for (float x = -7.6f + offset; x < 7.6f; x += 2.0f) {
            DrawLine3D({ x, 1.34f, -0.7f }, { x, 1.34f, 0.7f }, color(GRAY));
        }
        break;
    }
    default:
        break;
    }
}

void Machine::draw_solid(float t) const {
    push_transform(t);
    draw_parts(Mode::Solid, WHITE, 0.0f);
    draw_moving(Mode::Solid, WHITE, 0.0f, t);
    rlPopMatrix();
}

void Machine::draw_mask(float t, float inset) const {
    push_transform(t);
    draw_parts(Mode::Mask, BLACK, inset);
    draw_moving(Mode::Mask, BLACK, inset, t);
    rlPopMatrix();
}

void Machine::draw_wire(Color c, float t) const {
    push_transform(t);
    draw_parts(Mode::Wire, c, 0.0f);
    draw_moving(Mode::Wire, c, 0.0f, t);
    rlPopMatrix();
}

void Machine::draw_signature(float t, float strength) const {
    if (strength <= 0.01f) {
        return;
    }
    push_transform(t);
    const Vector3 fp = fault_local_;

    switch (def_.state) {
    case MachineState::BearingDefect: {
        const float rate = BPFO_RATIO / pulse_period();
        const float x = t * rate;
        const float ph = x - floorf(x);
        const float k = strength * (0.2f + 0.8f * expf(-ph / 0.25f));
        for (int i = 0; i < 3; ++i) {
            DrawCircle3D(fp, 0.4f + ph * 1.2f + i * 0.15f, { 0.0f, 1.0f, 0.0f }, 90.0f, glow(hf_color_, k * (1.0f - i * 0.25f)));
        }
        break;
    }
    case MachineState::Cavitation: {
        const uint32_t frame = static_cast<uint32_t>(t * 15.0f);
        for (uint32_t i = 0; i < 32; ++i) {
            if (hash01(i, frame * 3u + 1u) < 0.45f) {
                continue;
            }
            const Vector3 dir = Vector3Normalize({
                hash01(i, frame * 5u + 2u) - 0.5f,
                hash01(i, frame * 7u + 3u) - 0.5f,
                hash01(i, frame * 11u + 4u) - 0.5f,
            });
            const Vector3 p = Vector3Add(fp, Vector3Scale(dir, 0.85f + 0.5f * hash01(i, frame)));
            DrawLine3D(p, Vector3Add(p, Vector3Scale(dir, 0.25f)), glow(hf_color_, strength));
        }
        break;
    }
    case MachineState::AirLeak: {
        const Vector3 dir = Vector3Normalize({ 0.15f, 0.25f, 1.0f });
        for (uint32_t i = 0; i < 40; ++i) {
            const float ph = fmodf(t * 1.8f + i * 0.137f, 1.0f);
            const Vector3 jitter = {
                hash01(i, 1u) - 0.5f,
                hash01(i, 2u) - 0.5f,
                hash01(i, 3u) - 0.5f,
            };
            const Vector3 p0 = Vector3Add(Vector3Add(fp, Vector3Scale(dir, 0.2f + ph * 3.0f)), Vector3Scale(jitter, ph * 0.9f));
            DrawLine3D(p0, Vector3Add(p0, Vector3Scale(dir, 0.35f)), glow(hf_color_, strength * (1.0f - ph)));
        }
        break;
    }
    case MachineState::BladeDamage: {
        const float x = t / pulse_period();
        const int n = static_cast<int>(floorf(x));
        if (n % 2 == 0) {
            const float k = strength * expf(-(x - n) * pulse_period() / 0.15f);
            const Color red = { 255, 90, 40, 255 };
            DrawCircle3D({ -0.6f, 3.0f, 0.0f }, 2.05f, { 0.0f, 1.0f, 0.0f }, 90.0f, glow(red, k));
            DrawCircle3D({ 0.6f, 3.0f, 0.0f }, 2.05f, { 0.0f, 1.0f, 0.0f }, 90.0f, glow(red, k));
        }
        break;
    }
    default:
        break;
    }
    rlPopMatrix();
}
