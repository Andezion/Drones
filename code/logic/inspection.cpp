#include "logic/inspection.h"

#include "drone/drone.h"
#include "logic/acoustics.h"
#include "map/hall.h"

#include "raymath.h"

#include <cmath>

using namespace acoustics;

namespace {

constexpr float CHART_DB = 45.0f;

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

void Inspection::reset(const std::vector<Machine> &machines) {
    diag_.clear();
    for (const Machine &m : machines) {
        Diagnosis d;
        d.id = m.def().id;
        d.type = m.def().type;
        d.truth = m.def().state;
        diag_.push_back(d);
    }
    modal_ = -1;
    target_ = -1;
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

void Inspection::update(float dt, const std::vector<Machine> &machines, const Hall &hall, const Ear &ear,
                        const Drone &drone) {
    if (diag_.empty() || machines.size() != diag_.size()) {
        return;
    }

    if (modal_ >= 0) {
        Diagnosis &d = diag_[modal_];
        if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) {
            d.logged = true;
            d.said_fault = false;
            modal_ = -1;
        } else if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) {
            d.logged = true;
            d.said_fault = true;
            modal_ = -1;
        } else if (IsKeyPressed(KEY_BACKSPACE)) {
            modal_ = -1;
        }
        return;
    }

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

    ++takes_;
    for (int b = 0; b < Ear::BINS; ++b) {
        const float scatter = 3.0f * (hash01(static_cast<uint32_t>(b), takes_ * 131u + 7u) - 0.5f);
        measured_[b] = fmaxf(acc_[b] / frames_ + scatter, 0.0f);
    }

    std::vector<Machine> healthy = machines;
    MachineDef def = machines[target_].def();
    def.state = MachineState::Normal;
    healthy[target_] = Machine(def);
    Ear ref;
    ref.update(healthy, hall, pos, drone.current_speed() / drone.max_speed);
    for (int b = 0; b < Ear::BINS; ++b) {
        reference_[b] = fmaxf(ref.heard()[b] - ref.noise()[b], 0.0f);
    }

    modal_ = target_;
    modal_d_ = target_d_;
    clear_recording();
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
        const char *tag = dg.logged ? TextFormat("%s  logged", dg.id.c_str()) : TextFormat("%s  ?", dg.id.c_str());
        const int size = d < 15.0f ? 20 : 14;
        const int tw = MeasureText(tag, size);
        DrawRectangle(static_cast<int>(s.x) - tw / 2 - 6, static_cast<int>(s.y) - 4, tw + 12, size + 8, Fade(BLACK, 0.6f));
        DrawText(tag, static_cast<int>(s.x) - tw / 2, static_cast<int>(s.y), size, dg.logged ? OK_COLOR : ACCENT);
    }

    if (target_ >= 0 && modal_ < 0) {
        const Diagnosis &d = diag_[target_];
        const int y = screen_h / 2 + 130;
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
    const int h = 620;
    const int x = (screen_w - w) / 2;
    const int y = (screen_h - h) / 2;
    DrawRectangle(0, 0, screen_w, screen_h, Fade(BLACK, 0.55f));
    DrawRectangle(x, y, w, h, Color { 14, 18, 30, 248 });
    DrawRectangleLines(x, y, w, h, Fade(ACCENT, 0.7f));

    DrawText(TextFormat("RECORDING  %s  -  %s  -  at %.1f m", d.id.c_str(), machine_type_name(d.type), modal_d_),
             x + 30, y + 22, 26, ACCENT);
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
    DrawText("bars: your recording      white line: what the instruction says it should sound like from here",
             cx, cy + ch + 24, 16, LIGHTGRAY);

    const int ky = y + h - 70;
    DrawText("[1]  matches the instruction - NORMAL", x + 60, ky, 22, OK_COLOR);
    DrawText("[2]  differs - FAULT", x + 560, ky, 22, FAULT_COLOR);
    DrawText("[Backspace]  discard", x + 860, ky + 4, 16, GRAY);
}
