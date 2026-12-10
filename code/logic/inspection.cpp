#include "logic/inspection.h"

#include "drone/drone.h"
#include "logic/acoustics.h"
#include "map/hall.h"

#include "raymath.h"

#include <cmath>

using namespace acoustics;

namespace {

constexpr float CHART_DB = 45.0f;
constexpr float SCATTER_DB = 2.0f; 

const Color ACCENT = { 80, 230, 255, 255 };
const Color OK_COLOR = { 90, 220, 120, 255 };
const Color FAULT_COLOR = { 255, 90, 110, 255 };

void draw_centered(const char *text, int y, int size, Color color, int screen_w) {
    DrawText(text, (screen_w - MeasureText(text, size)) / 2, y, size, color);
}

int freq_x(float hz, int x, int w) {
    return x + static_cast<int>(w * logf(hz / F_MIN_HZ) / logf(F_MAX_HZ / F_MIN_HZ));
}

void draw_wrapped(const char *text, int x, int y, int w, int size, Color c) {
    std::string line;
    std::string word;
    int ly = y;
    auto flush = [&]() {
        DrawText(line.c_str(), x, ly, size, c);
        ly += size + 6;
        line.clear();
    };
    for (const char *p = text;; ++p) {
        if (*p == ' ' || *p == '\0') {
            const std::string cand = line.empty() ? word : line + " " + word;
            if (MeasureText(cand.c_str(), size) > w && !line.empty()) {
                flush();
                line = word;
            } else {
                line = cand;
            }
            word.clear();
            if (*p == '\0') {
                break;
            }
        } else {
            word.push_back(*p);
        }
    }
    if (!line.empty()) {
        flush();
    }
}

template <typename Bins>
void reference_at(const std::vector<Machine> &machines, int target, const Hall &hall, const Drone &drone, Bins &out) {
    std::vector<Machine> healthy = machines;
    MachineDef def = machines[target].def();
    def.state = MachineState::Normal;
    healthy[target] = Machine(def);
    Ear ref;
    ref.update(healthy, hall, drone.position(), drone.current_speed() / drone.max_speed);
    for (int b = 0; b < Ear::BINS; ++b) {
        out[b] = fmaxf(ref.heard()[b] - ref.noise()[b], 0.0f);
    }
}

template <typename Bins>
float excess_db(const Bins &measured, const Bins &reference) {
    float sum = 0.0f;
    for (int b = 0; b < Ear::BINS; ++b) {
        const float e = fmaxf(measured[b] - reference[b] - SCATTER_DB, 0.0f);
        sum += e * e;
    }
    return sqrtf(sum / Ear::BINS);
}

}

const char *machine_instruction(MachineType t) {
    switch (t) {
    case MachineType::Motor:
        return "Electric motor, 1480 rpm. Normal sound: tones at 25 Hz (rotation), 49 Hz and 100 Hz "
               "(magnetic hum, the strongest), soft broadband noise 300 Hz - 2 kHz. Nothing above 2 kHz.";
    case MachineType::Pump:
        return "Centrifugal pump, 2950 rpm, 5 vanes. Normal sound: 49 Hz (rotation), 246 Hz vane-pass tone "
               "(the strongest), 492 Hz, broadband flow noise 100 Hz - 3 kHz. Nothing above 3 kHz.";
    case MachineType::Fan:
        return "Axial fan, 1480 rpm, 6 blades. Normal sound: 148 Hz blade-pass tone (the strongest) with "
               "harmonics 296 and 444 Hz, weak 25 Hz rotation tone, air noise 100 Hz - 4 kHz. "
               "No tones right next to 148 Hz, steady beat.";
    case MachineType::Compressor:
        return "Piston compressor, 740 rpm. Normal sound: a comb of harmonics of 12.3 Hz up to ~100 Hz, "
               "broadband 200 Hz - 4 kHz. Loud but regular.";
    case MachineType::Conveyor:
        return "Belt conveyor. Normal sound: low rumble 50 Hz - 1 kHz, irregular knocks, no tones, "
               "nothing above 1 kHz.";
    case MachineType::AirReceiver:
        return "Compressed-air receiver (tank). Normal sound: 100 Hz hum from the line, quiet hiss "
               "200 Hz - 2 kHz. Nothing above 2 kHz.";
    }
    return "";
}

const char *probe_name(int k) {
    static const char *names[Inspection::PROBES] = { "north", "south", "west", "east", "top" };
    return k >= 0 && k < Inspection::PROBES ? names[k] : "?";
}

void Inspection::reset(const std::vector<Machine> &machines, int level, bool multipoint) {
    diag_.clear();
    probes_.clear();
    multipoint_ = multipoint && !machines.empty();
    for (const Machine &m : machines) {
        Diagnosis d;
        d.id = m.def().id;
        d.type = m.def().type;
        d.truth = m.def().state;
        d.level = level;
        d.points = multipoint_ ? PROBES : 1;
        diag_.push_back(d);

        if (!multipoint_) {
            continue;
        }
        
        BoundingBox u = { { 1e9f, 1e9f, 1e9f }, { -1e9f, -1e9f, -1e9f } };
        for (const BoundingBox &b : m.colliders()) {
            u.min = Vector3Min(u.min, b.min);
            u.max = Vector3Max(u.max, b.max);
        }
        const Vector3 c = Vector3Scale(Vector3Add(u.min, u.max), 0.5f);
        const float y = Clamp(m.emitter().y, 1.2f, u.max.y);
        const float s = PROBE_STANDOFF;
        ProbeSet set;
        set[0].pos = { c.x, y, u.min.z - s };
        set[1].pos = { c.x, y, u.max.z + s };
        set[2].pos = { u.min.x - s, y, c.z };
        set[3].pos = { u.max.x + s, y, c.z };
        set[4].pos = { c.x, u.max.y + s, c.z };
        probes_.push_back(set);
    }
    modal_ = -1;
    target_ = -1;
    probe_ = -1;
    near_ = -1;
    clear_recording();
}

void Inspection::clear_recording() {
    progress_ = 0.0f;
    frames_ = 0;
    acc_.fill(0.0f);
}

int Inspection::logged() const {
    int n = 0;
    for (const Diagnosis &d : diag_) {
        n += d.logged ? 1 : 0;
    }
    return n;
}

int Inspection::probes_done(int machine) const {
    if (machine < 0 || machine >= static_cast<int>(probes_.size())) {
        return 0;
    }
    int n = 0;
    for (const Probe &p : probes_[machine]) {
        n += p.done ? 1 : 0;
    }
    return n;
}

void Inspection::take_measurement(Bins &out) {
    ++takes_;
    for (int b = 0; b < Ear::BINS; ++b) {
        const float scatter = 3.0f * (hash01(static_cast<uint32_t>(b), takes_ * 131u + 7u) - 0.5f);
        out[b] = fmaxf(acc_[b] / frames_ + scatter, 0.0f);
    }
}

void Inspection::update(float dt, const std::vector<Machine> &machines, const Hall &hall, const Ear &ear,
                        const Drone &drone) {
    if (diag_.empty() || machines.size() != diag_.size()) {
        return;
    }

    if (modal_ >= 0) {
        Diagnosis &d = diag_[modal_];
        if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1) || IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) {
            d.logged = true;
            d.said_fault = IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2);
            if (multipoint_) {
                float sum = 0.0f;
                for (float v : modal_dev_) {
                    sum += v;
                }
                d.mean_dev = sum / PROBES;
            }
            modal_ = -1;
        } else if (IsKeyPressed(KEY_BACKSPACE)) {
            if (multipoint_) {
                for (Probe &p : probes_[modal_]) {
                    p.done = false; 
                }
            }
            modal_ = -1;
        }
        return;
    }

    if (multipoint_) {
        update_multi(dt, machines, hall, ear, drone);
    } else {
        update_single(dt, machines, hall, ear, drone);
    }
}

void Inspection::update_single(float dt, const std::vector<Machine> &machines, const Hall &hall, const Ear &ear,
                               const Drone &drone) {
    const Vector3 pos = drone.position();
    int best = -1;
    float best_d = READ_RANGE;
    for (size_t i = 0; i < machines.size(); ++i) {
        const float d = Vector3Distance(pos, machines[i].emitter());
        if (d < best_d) {
            best_d = d;
            best = static_cast<int>(i);
        }
    }
    if (best != target_) {
        clear_recording();
    }
    target_ = best;
    target_d_ = best_d;
    too_fast_ = false;

    if (target_ < 0 || !IsKeyDown(KEY_E)) {
        clear_recording();
        return;
    }
    if (drone.current_speed() > MAX_SPEED) {
        too_fast_ = true;
        clear_recording();
        return;
    }

    for (int b = 0; b < Ear::BINS; ++b) {
        acc_[b] += ear.heard()[b] - ear.noise()[b];
    }
    ++frames_;
    progress_ += dt;
    if (progress_ < READ_TIME || frames_ == 0) {
        return;
    }

    take_measurement(measured_);
    reference_at(machines, target_, hall, drone, reference_);

    modal_ = target_;
    modal_d_ = target_d_;
    clear_recording();
}

void Inspection::update_multi(float dt, const std::vector<Machine> &machines, const Hall &hall, const Ear &ear,
                              const Drone &drone) {
    const Vector3 pos = drone.position();

    int best_m = -1;
    int best_p = -1;
    float best_d = PROBE_RANGE;
    near_ = -1;
    float near_d = 2.0f * READ_RANGE;
    for (size_t i = 0; i < machines.size(); ++i) {
        if (diag_[i].logged) {
            continue;
        }
        const float dm = Vector3Distance(pos, machines[i].emitter());
        if (dm < near_d) {
            near_d = dm;
            near_ = static_cast<int>(i);
        }
        for (int k = 0; k < PROBES; ++k) {
            const Probe &p = probes_[i][k];
            if (p.done) {
                continue;
            }
            const float d = Vector3Distance(pos, p.pos);
            if (d < best_d) {
                best_d = d;
                best_m = static_cast<int>(i);
                best_p = k;
            }
        }
    }
    if (best_m != target_ || best_p != probe_) {
        clear_recording();
    }
    target_ = best_m;
    probe_ = best_p;
    target_d_ = best_d;
    too_fast_ = false;

    if (target_ < 0 || !IsKeyDown(KEY_E)) {
        clear_recording();
        return;
    }
    if (drone.current_speed() > MAX_SPEED) {
        too_fast_ = true;
        clear_recording();
        return;
    }

    for (int b = 0; b < Ear::BINS; ++b) {
        acc_[b] += ear.heard()[b] - ear.noise()[b];
    }
    ++frames_;
    progress_ += dt;
    if (progress_ < PROBE_TIME || frames_ == 0) {
        return;
    }

    Probe &p = probes_[target_][probe_];
    take_measurement(p.measured);
    reference_at(machines, target_, hall, drone, p.reference);
    p.dev = excess_db(p.measured, p.reference);
    p.done = true;
    clear_recording();

    if (probes_done(target_) < PROBES) {
        return;
    }

    measured_.fill(0.0f);
    reference_.fill(0.0f);
    for (int k = 0; k < PROBES; ++k) {
        const Probe &q = probes_[target_][k];
        for (int b = 0; b < Ear::BINS; ++b) {
            measured_[b] += q.measured[b] / PROBES;
            reference_[b] += q.reference[b] / PROBES;
        }
        modal_dev_[k] = q.dev;
    }
    modal_ = target_;
    modal_d_ = 0.0f;
    probe_ = -1;
}

void Inspection::draw_points(float time) const {
    if (!multipoint_) {
        return;
    }
    for (size_t i = 0; i < probes_.size(); ++i) {
        if (diag_[i].logged) {
            continue;
        }
        for (int k = 0; k < PROBES; ++k) {
            const Probe &p = probes_[i][k];
            if (p.done) {
                DrawSphereEx(p.pos, 0.22f, 6, 8, OK_COLOR);
                continue;
            }
            const bool hot = static_cast<int>(i) == target_ && k == probe_;
            const float pulse = 0.5f + 0.5f * sinf(time * (hot ? 9.0f : 3.0f) + k);
            DrawSphereEx(p.pos, 0.12f, 6, 8, ACCENT);
            DrawSphereWires(p.pos, hot ? 0.45f + 0.1f * pulse : 0.35f, 6, 8, Fade(ACCENT, hot ? 1.0f : 0.35f + 0.4f * pulse));
        }
    }
}

void Inspection::draw_hud(const std::vector<Machine> &machines, Camera camera, int screen_w, int screen_h) const {
    if (diag_.empty() || machines.size() != diag_.size()) {
        return;
    }

    const Vector3 view = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
    for (size_t i = 0; i < machines.size(); ++i) {
        const Vector3 p = Vector3Add(machines[i].emitter(), { 0.0f, 2.5f, 0.0f });
        const Vector3 to = Vector3Subtract(p, camera.position);
        const float d = Vector3Length(to);
        if (d > 40.0f || Vector3DotProduct(to, view) <= 0.0f) {
            continue;
        }
        const Vector2 s = GetWorldToScreen(p, camera);
        const Diagnosis &dg = diag_[i];
        const char *tag = dg.logged ? TextFormat("%s  logged", dg.id.c_str())
                        : multipoint_ ? TextFormat("%s  %d/%d", dg.id.c_str(), probes_done(static_cast<int>(i)), PROBES)
                                      : TextFormat("%s  ?", dg.id.c_str());
        const int size = d < 15.0f ? 20 : 14;
        const int tw = MeasureText(tag, size);
        DrawRectangle(static_cast<int>(s.x) - tw / 2 - 6, static_cast<int>(s.y) - 4, tw + 12, size + 8, Fade(BLACK, 0.6f));
        DrawText(tag, static_cast<int>(s.x) - tw / 2, static_cast<int>(s.y), size, dg.logged ? OK_COLOR : ACCENT);
    }

    if (modal_ >= 0) {
        return;
    }
    const int y = screen_h / 2 + 130;

    if (multipoint_) {
        if (target_ >= 0) {
            const Diagnosis &d = diag_[target_];
            const char *msg = too_fast_
                ? TextFormat("%s (%s) - slow down below %.0f m/s to record", d.id.c_str(), machine_type_name(d.type), MAX_SPEED)
                : TextFormat("%s (%s)  point %s  (%d/%d recorded)  -  hold E to record", d.id.c_str(),
                             machine_type_name(d.type), probe_name(probe_), probes_done(target_), PROBES);
            draw_centered(msg, y, 22, too_fast_ ? ORANGE : ACCENT, screen_w);
            if (progress_ > 0.0f) {
                const int w = 300;
                const int x = (screen_w - w) / 2;
                DrawRectangleLines(x, y + 32, w, 12, ACCENT);
                DrawRectangle(x + 2, y + 34, static_cast<int>((w - 4) * fminf(progress_ / PROBE_TIME, 1.0f)), 8, ACCENT);
            }
        } else if (near_ >= 0) {
            const Diagnosis &d = diag_[near_];
            draw_centered(TextFormat("%s (%s)  -  fly into a measuring point: 4 sides + top  (%d/%d recorded)",
                                     d.id.c_str(), machine_type_name(d.type), probes_done(near_), PROBES),
                          y, 20, Fade(ACCENT, 0.75f), screen_w);
        }
        return;
    }

    if (target_ >= 0) {
        const Diagnosis &d = diag_[target_];
        const char *msg = too_fast_
            ? TextFormat("%s (%s) - slow down below %.0f m/s to record", d.id.c_str(), machine_type_name(d.type), MAX_SPEED)
            : TextFormat("%s (%s)  %.1f m  -  hold E to record%s", d.id.c_str(), machine_type_name(d.type), target_d_,
                         d.logged ? " again" : "");
        draw_centered(msg, y, 22, too_fast_ ? ORANGE : ACCENT, screen_w);
        if (progress_ > 0.0f) {
            const int w = 300;
            const int x = (screen_w - w) / 2;
            DrawRectangleLines(x, y + 32, w, 12, ACCENT);
            DrawRectangle(x + 2, y + 34, static_cast<int>((w - 4) * fminf(progress_ / READ_TIME, 1.0f)), 8, ACCENT);
        }
    }
}

void Inspection::draw_modal(const std::vector<Machine> &machines, int screen_w, int screen_h) const {
    if (modal_ < 0 || modal_ >= static_cast<int>(machines.size())) {
        return;
    }
    const Diagnosis &d = diag_[modal_];

    const int w = 1100;
    const int h = multipoint_ ? 680 : 620;
    const int x = (screen_w - w) / 2;
    const int y = (screen_h - h) / 2;
    DrawRectangle(0, 0, screen_w, screen_h, Fade(BLACK, 0.55f));
    DrawRectangle(x, y, w, h, Color { 14, 18, 30, 248 });
    DrawRectangleLines(x, y, w, h, Fade(ACCENT, 0.7f));

    const char *title = multipoint_
        ? TextFormat("AVERAGE OF %d POINTS  %s  -  %s", PROBES, d.id.c_str(), machine_type_name(d.type))
        : TextFormat("RECORDING  %s  -  %s  -  at %.1f m", d.id.c_str(), machine_type_name(d.type), modal_d_);
    DrawText(title, x + 30, y + 22, 26, ACCENT);
    DrawText("INSTRUCTION:", x + 30, y + 66, 18, LIGHTGRAY);
    draw_wrapped(machine_instruction(d.type), x + 170, y + 66, w - 210, 18, RAYWHITE);

    const int cx = x + 60;
    const int cy = y + 160;
    const int cw = w - 100;
    const int ch = 300;
    DrawRectangle(cx, cy, cw, ch, Color { 8, 10, 18, 255 });
    DrawRectangleLines(cx, cy, cw, ch, Fade(GRAY, 0.5f));
    for (int db = 10; db < CHART_DB; db += 10) {
        const int gy = cy + ch - static_cast<int>(ch * db / CHART_DB);
        DrawLine(cx, gy, cx + cw, gy, Fade(GRAY, 0.2f));
        DrawText(TextFormat("%d", db), cx - 26, gy - 5, 10, GRAY);
    }
    DrawText("dB over noise", cx - 50, cy - 16, 10, GRAY);

    Vector2 prev = { 0.0f, 0.0f };
    for (int b = 0; b < Ear::BINS; ++b) {
        const float f = Ear::bin_hz(b);
        const float lo = F_MIN_HZ * powf(F_MAX_HZ / F_MIN_HZ, static_cast<float>(b) / Ear::BINS);
        const float hi = F_MIN_HZ * powf(F_MAX_HZ / F_MIN_HZ, static_cast<float>(b + 1) / Ear::BINS);
        const int bx0 = freq_x(lo, cx, cw);
        const int bx1 = freq_x(hi, cx, cw);
        const int mh = static_cast<int>(ch * Clamp(measured_[b] / CHART_DB, 0.0f, 1.0f));
        DrawRectangle(bx0 + 1, cy + ch - mh, bx1 - bx0 - 1, mh, freq_color(f, 0.8f, 0.9f));

        const Vector2 p = { static_cast<float>(freq_x(f, cx, cw)),
                            static_cast<float>(cy + ch) - ch * Clamp(reference_[b] / CHART_DB, 0.0f, 1.0f) };
        if (b > 0) {
            DrawLineEx(prev, p, 2.0f, RAYWHITE);
        }
        prev = p;
    }

    const float ticks[] = { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f };
    const char *labels[] = { "50", "100", "200", "500", "1k", "2k", "5k", "10k" };
    for (int i = 0; i < 8; ++i) {
        const int tx = freq_x(ticks[i], cx, cw);
        DrawLine(tx, cy + ch, tx, cy + ch + 4, GRAY);
        DrawText(labels[i], tx - MeasureText(labels[i], 10) / 2, cy + ch + 6, 10, GRAY);
    }
    DrawText(multipoint_ ? "bars: average of your 5 recordings      white line: average of what the instruction says at those points"
                         : "bars: your recording      white line: what the instruction says it should sound like from here",
             cx, cy + ch + 24, 16, LIGHTGRAY);

    if (multipoint_) {
        const int py = cy + ch + 56;
        DrawText("excess over the instruction, dB:", cx, py, 18, LIGHTGRAY);
        int px = cx + MeasureText("excess over the instruction, dB:", 18) + 24;
        float sum = 0.0f;
        for (int k = 0; k < PROBES; ++k) {
            sum += modal_dev_[k];
            const char *cell = TextFormat("%s %.1f", probe_name(k), modal_dev_[k]);
            DrawText(cell, px, py, 18, RAYWHITE);
            px += MeasureText(cell, 18) + 26;
        }
        DrawText(TextFormat("AVERAGE %.1f", sum / PROBES), px + 10, py - 2, 22, ACCENT);
    }

    const int ky = y + h - 70;
    DrawText("[1]  matches the instruction - NORMAL", x + 60, ky, 22, OK_COLOR);
    DrawText("[2]  differs - FAULT", x + 560, ky, 22, FAULT_COLOR);
    DrawText(multipoint_ ? "[Backspace]  measure again" : "[Backspace]  discard", x + 860, ky + 4, 16, GRAY);
}
