#include "raylib.h"
#include "raymath.h"

#include "drone/drone.h"
#include "light/glow_pass.h"
#include "light/sound_vision.h"
#include "light/spectrum_panel.h"
#include "logic/audio.h"
#include "logic/ear.h"
#include "logic/inspection.h"
#include "map/hall.h"
#include "map/machine.h"
#include "map/machinery.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>
#include <vector>

enum class ViewMode { FirstPerson, ThirdPerson };

struct ViewState {
    ViewMode mode = ViewMode::FirstPerson;
    float follow_distance = 4.0f;
    float follow_height = 1.0f;
    float look_ahead = 3.0f;
    bool snap = true; 
};

struct VirtualStick {
    Vector2 value = { 0.0f, 0.0f };
    float sensitivity = 0.003f;
    float dead_zone = 0.05f;

    void update(float dt) {
        const Vector2 md = GetMouseDelta();
        value.x = Clamp(value.x + md.x * sensitivity, -1.0f, 1.0f);
        value.y = Clamp(value.y + md.y * sensitivity, -1.0f, 1.0f);

        if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
            value = Vector2Lerp(value, { 0.0f, 0.0f }, fminf(10.0f * dt, 1.0f));
        }
    }

    Vector2 output() const {
        if (Vector2Length(value) < dead_zone) {
            return { 0.0f, 0.0f };
        }
        return value;
    }
};

static float clip_camera_distance(const Hall &hall, Vector3 from, Vector3 dir, float distance) {
    const float margin = 0.2f;
    Ray ray = { from, dir };
    for (const Solid &s : hall.solids()) {
        RayCollision hit = GetRayCollisionBox(ray, s.box);
        if (hit.hit && hit.distance < distance + margin) {
            distance = fmaxf(hit.distance - margin, 0.1f);
        }
    }
    return distance;
}

static void update_camera(Camera &camera, ViewState &view, const Drone &drone, const Hall &hall, float dt) {
    const Vector3 pos = drone.position();
    const Vector3 forward = drone.forward();
    const Vector3 up = drone.up();

    if (view.mode == ViewMode::FirstPerson) {
        camera.position = pos;
        camera.target = Vector3Add(pos, forward);
        camera.up = up;
        return;
    }

    const Vector3 offset = Vector3Add(Vector3Scale(forward, -view.follow_distance), Vector3Scale(up, view.follow_height));
    const float offset_len = Vector3Length(offset);
    const Vector3 offset_dir = Vector3Scale(offset, 1.0f / offset_len);

    const float dist = clip_camera_distance(hall, pos, offset_dir, offset_len);
    const Vector3 desired = Vector3Add(pos, Vector3Scale(offset_dir, dist));

    if (view.snap) {
        camera.position = desired;
        camera.up = up;
        view.snap = false;
    } else {
        camera.position = Vector3Lerp(camera.position, desired, fminf(10.0f * dt, 1.0f));
        camera.up = Vector3Normalize(Vector3Lerp(camera.up, up, fminf(8.0f * dt, 1.0f)));
    }

    camera.target = Vector3Add(pos, Vector3Scale(forward, view.look_ahead));
}

static void draw_stick(const VirtualStick &stick, int cx, int cy) {
    const float r = 100.0f;
    DrawCircleLines(cx, cy, r, Fade(WHITE, 0.4f));
    DrawCircle(cx, cy, 3, RED);

    const int sx = cx + static_cast<int>(stick.value.x * r);
    const int sy = cy + static_cast<int>(stick.value.y * r);
    DrawLine(cx, cy, sx, sy, GREEN);
    DrawCircle(sx, sy, 6, GREEN);
}

static void draw_throttle(const Drone &drone, int x, int y) {
    const int w = 20;
    const int h = 200;
    const float k = drone.current_speed() / drone.max_speed;

    DrawRectangleLines(x, y, w, h, WHITE);
    DrawRectangle(x + 2, y + h - 2 - static_cast<int>((h - 4) * k), w - 4, static_cast<int>((h - 4) * k), ORANGE);
    DrawText(TextFormat("%.1f", drone.current_speed()), x - 4, y + h + 6, 10, WHITE);
}

static void draw_info(const ViewState &view, const Drone &drone, bool sound_level) {
    const int h = sound_level ? 155 : 125;
    DrawRectangle(5, 5, 300, h, Fade(SKYBLUE, 0.5f));
    DrawRectangleLines(5, 5, 300, h, BLUE);

    DrawText("Controls:", 15, 15, 10, BLACK);
    DrawText("- Steer: mouse (virtual stick)", 15, 30, 10, BLACK);
    DrawText("- Center stick: hold right mouse button", 15, 45, 10, BLACK);
    DrawText("- Speed up / slow down: W / S", 15, 60, 10, BLACK);
    DrawText("- Switch view: G", 15, 75, 10, BLACK);
    DrawText("- Restart level: R", 15, 90, 10, BLACK);
    DrawText("- Land on the start pad: L", 15, 105, 10, BLACK);
    if (sound_level) {
        DrawText("- Ping (echo): SPACE", 15, 120, 10, BLACK);
        DrawText("- Organiser view (no sound vision): V", 15, 135, 10, BLACK);
    }

    const Vector3 p = drone.position();
    DrawText(TextFormat("View: %s", view.mode == ViewMode::FirstPerson ? "FIRST PERSON" : "THIRD PERSON"),
             320, 15, 10, BLACK);
    DrawText(TextFormat("Pos: (%.2f, %.2f, %.2f)", p.x, p.y, p.z), 320, 30, 10, BLACK);
}

enum class Phase { Intro, Flying, Landing, AllDone };

static constexpr float LANDED_WAIT = 1.0f;

struct LevelResult {
    int level;
    float time;
    int attempts;
};

struct Run {
    int level = 0;
    Phase phase = Phase::Flying;
    FinishDef finish = {};
    Objective objective = Objective::None;
    Route route;
    Inspection inspection;

    float timer = 0.0f;        
    bool timer_running = false; 
    int attempts = 1;

    float crash_flash = 0.0f;
    float phase_timer = 0.0f;
    bool touched_down = false;
    float locked_flash = 0.0f; 
    std::string pilot;

    std::vector<LevelResult> results;
    std::vector<Diagnosis> diagnoses; 
};

static const char *RESULTS_FILE = "results.txt";

static void save_result(const LevelResult &r, const std::string &pilot) {
    std::ofstream out(RESULTS_FILE, std::ios::app);
    if (!out) {
        return;
    }
    char stamp[32];
    const std::time_t now = std::time(nullptr);
    std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    out << stamp << "  pilot " << pilot << "  level " << r.level + 1 << "  time " << TextFormat("%.2f", r.time)
        << " s  attempts " << r.attempts << "\n";
}

static void save_diagnoses(const std::vector<Diagnosis> &diag, const std::string &pilot) {
    std::ofstream out(RESULTS_FILE, std::ios::app);
    if (!out) {
        return;
    }
    int correct = 0;
    for (const Diagnosis &d : diag) {
        correct += d.correct() ? 1 : 0;
        out << "    pilot " << pilot << "  level " << d.level + 1 << "  machine " << d.id << " ("
            << machine_type_name(d.type) << ")"
            << "  verdict " << (d.said_fault ? "FAULT" : "NORMAL")
            << "  actual " << machine_state_name(d.truth);
        if (d.points > 1) {
            out << "  points " << d.points << "  avg excess " << TextFormat("%.1f", d.mean_dev) << " dB";
        }
        out << "  " << (d.correct() ? "correct" : "WRONG") << "\n";
    }
    out << "    pilot " << pilot << "  diagnosis " << correct << " / " << diag.size() << " correct\n";
}

static void restart_attempt(Run &run, Drone &drone, VirtualStick &stick, ViewState &view) {
    const SpawnDef spawn = Machinery::spawn(run.level);
    drone = Drone(spawn.position, spawn.yaw);
    stick.value = { 0.0f, 0.0f };
    view.snap = true;
    run.timer = 0.0f;
    run.timer_running = false;
    run.phase = Phase::Flying;
    run.touched_down = false;
    const Vector3 home = { run.finish.center.x, 3.0f, run.finish.center.z };
    run.route.reset(Machinery::route(run.level), home);
    if (run.objective == Objective::Inspect) {
        run.inspection.reset(Machinery::machines(run.level), run.level, Machinery::multipoint(run.level));
    } else {
        run.inspection.reset({});
    }
}

struct SoundWorld {
    std::vector<Machine> machines;
    Ear ear;
    SoundVision vision;
    SpectrumPanel panel;
    Audio audio;
    bool active = false;          
    bool organiser_view = false;  
    float time = 0.0f;
};

static bool finish_open(const Run &run, const SoundWorld &sound) {
    switch (run.objective) {
    case Objective::Gates:
        return run.route.enough();
    case Objective::Explore:
        return sound.vision.revealed_share() >= Machinery::EXPLORE_TARGET;
    case Objective::Inspect:
        return run.inspection.all_logged();
    case Objective::None:
        break;
    }
    return true;
}

static void load_level(Run &run, int level, Hall &hall, Drone &drone, VirtualStick &stick, ViewState &view,
                       SoundWorld &sound) {
    run.level = level;
    run.phase = Phase::Flying;
    run.attempts = 1;
    run.crash_flash = 0.0f;
    run.finish = Machinery::finish(level);
    run.objective = Machinery::objective(level);

    hall = Hall(160.0f, 60.0f, 12.0f);
    Machinery::load(hall, level);

    sound.machines = Machinery::machines(level);
    sound.active = Machinery::sound_vision(level);
    sound.audio.set_machines(sound.machines);
    if (sound.active) {
        sound.vision.build(hall, sound.machines);
    }

    restart_attempt(run, drone, stick, view);

    if (sound.active) {
        sound.vision.ping(drone.position(), sound.time, hall);
    }
}

static void draw_pad(const FinishDef &f, float time, bool open, bool over, Color closed_color, float hall_h) {
    const float s = f.size;
    const float t = 0.18f;
    const float y = 0.03f;
    const Vector3 c = f.center;
    const float k = 0.55f + 0.45f * sinf(time * 4.0f);
    const Color edge = open ? Fade(LIME, 0.6f + 0.4f * k) : closed_color;

    DrawCube({ c.x, y, c.z - s / 2.0f }, s + t, 0.02f, t, edge);
    DrawCube({ c.x, y, c.z + s / 2.0f }, s + t, 0.02f, t, edge);
    DrawCube({ c.x - s / 2.0f, y, c.z }, t, 0.02f, s + t, edge);
    DrawCube({ c.x + s / 2.0f, y, c.z }, t, 0.02f, s + t, edge);
    if (!open) {
        return;
    }

    DrawCube({ c.x, 0.015f, c.z }, s, 0.01f, s, Fade(GREEN, (over ? 0.45f : 0.2f) + 0.15f * k));
    
    DrawCube({ c.x - s * 0.22f, y, c.z }, 0.12f, 0.02f, s * 0.55f, Fade(LIME, 0.9f));
    DrawCube({ c.x + s * 0.22f, y, c.z }, 0.12f, 0.02f, s * 0.55f, Fade(LIME, 0.9f));
    DrawCube({ c.x, y, c.z }, s * 0.44f, 0.02f, 0.12f, Fade(LIME, 0.9f));

    DrawCubeWiresV({ c.x, hall_h / 2.0f, c.z }, { s, hall_h, s }, Fade(LIME, over ? 0.8f : 0.25f + 0.2f * k));
}

static Color pad_color(const SoundWorld &sound) {
    return sound.active ? Color { 90, 220, 255, 255 } : YELLOW;
}

static void draw_sound_hud(const SoundWorld &sound, int screen_w, int screen_h) {
    sound.panel.draw(sound.ear, 20, screen_h - 250, 520, 200);

    const float ahead = sound.vision.range_ahead();
    const bool close = ahead < 4.0f;
    const char *range = ahead < SoundVision::RANGEFINDER_RANGE ? TextFormat("ECHO AHEAD %.1f m", ahead) : "ECHO AHEAD  ---";
    DrawText(range, screen_w - 260, screen_h - 300, 20, close ? RED : SKYBLUE);

    const float ready = sound.vision.ping_ready(sound.time);
    const Color ping_c = { 120, 235, 255, 255 };
    const Color map_c = { 150, 130, 255, 255 };
    DrawRectangleLines(screen_w - 260, screen_h - 272, 160, 10, Fade(ping_c, 0.7f));
    DrawRectangle(screen_w - 259, screen_h - 271, static_cast<int>(158 * ready), 8, ready >= 1.0f ? ping_c : Fade(ping_c, 0.4f));
    DrawText("PING", screen_w - 92, screen_h - 274, 10, ping_c);
    DrawText(TextFormat("echo map: %.0f%%", 100.0f * sound.vision.revealed_share()), screen_w - 260, screen_h - 256, 10, map_c);

    if (sound.ear.residual_db() > 70.0f) {
        DrawText("Too loud - slow down to hear the hall", screen_w / 2 - 170, 80, 20, Fade(ORANGE, 0.9f));
    }
}

static void draw_centered(const char *text, int y, int size, Color color, int screen_w) {
    DrawText(text, (screen_w - MeasureText(text, size)) / 2, y, size, color);
}

static void draw_final_stats(const Run &run, int screen_w, int screen_h) {
    const Color accent = { 80, 230, 255, 255 };
    const Color ok = { 90, 220, 120, 255 };
    const Color bad = { 255, 90, 110, 255 };

    std::vector<int> levels;
    for (const Diagnosis &d : run.diagnoses) {
        if (std::find(levels.begin(), levels.end(), d.level) == levels.end()) {
            levels.push_back(d.level);
        }
    }
    int max_rows = 0;
    for (int lv : levels) {
        max_rows = std::max(max_rows, static_cast<int>(std::count_if(run.diagnoses.begin(), run.diagnoses.end(),
                                                                     [lv](const Diagnosis &d) { return d.level == lv; })));
    }

    const int rows = static_cast<int>(run.results.size());
    const int diag_h = levels.empty() ? 0 : 50 + max_rows * 24;
    const int box_h = 140 + rows * 32 + diag_h;
    const int top = std::max((screen_h - box_h) / 2, 0);
    DrawRectangle(0, top, screen_w, box_h, Fade(BLACK, 0.85f));
    draw_centered("ALL LEVELS COMPLETE - FINAL RESULTS", top + 15, 40, LIME, screen_w);

    float total = 0.0f;
    int total_attempts = 0;
    for (int i = 0; i < rows; ++i) {
        const LevelResult &r = run.results[i];
        total += r.time;
        total_attempts += r.attempts;
        draw_centered(TextFormat("Level %d:  %6.2f s   (attempts: %d)", r.level + 1, r.time, r.attempts),
                      top + 70 + i * 32, 24, RAYWHITE, screen_w);
    }
    const int y0 = top + 70 + rows * 32;

    const int ncol = static_cast<int>(levels.size());
    for (int c = 0; c < ncol; ++c) {
        const int lv = levels[c];
        const int col_x = screen_w * c / ncol;
        const int col_w = screen_w / ncol;
        int correct = 0;
        int n = 0;
        for (const Diagnosis &d : run.diagnoses) {
            if (d.level == lv) {
                correct += d.correct() ? 1 : 0;
                ++n;
            }
        }
        const char *head = TextFormat("LEVEL %d INSPECTION: %d / %d correct", lv + 1, correct, n);
        DrawText(head, col_x + (col_w - MeasureText(head, 22)) / 2, y0 + 8, 22, accent);
        int y = y0 + 44;
        for (const Diagnosis &d : run.diagnoses) {
            if (d.level != lv) {
                continue;
            }
            const char *line = d.points > 1
                ? TextFormat("%s  %-12s verdict: %-6s  actual: %-14s  avg %.1f dB  %s", d.id.c_str(), machine_type_name(d.type),
                             !d.logged ? "-" : d.said_fault ? "FAULT" : "NORMAL", machine_state_name(d.truth), d.mean_dev,
                             d.correct() ? "OK" : "WRONG")
                : TextFormat("%s  %-12s verdict: %-6s  actual: %-14s  %s", d.id.c_str(), machine_type_name(d.type),
                             !d.logged ? "-" : d.said_fault ? "FAULT" : "NORMAL", machine_state_name(d.truth),
                             d.correct() ? "OK" : "WRONG");
            DrawText(line, col_x + (col_w - MeasureText(line, 18)) / 2, y, 18, d.correct() ? ok : bad);
            y += 24;
        }
    }

    draw_centered(TextFormat("Total: %.2f s   attempts: %d   -   saved to %s   -   Enter: play again   N: new pilot",
                             total, total_attempts, RESULTS_FILE),
                  top + box_h - 40, 20, YELLOW, screen_w);
}

static void draw_run_hud(const Run &run, const SoundWorld &sound, bool over_pad, int screen_w, int screen_h) {
    const Color info = { 80, 230, 255, 255 };
    const int obj_y = run.timer_running ? 50 : 80;
    const bool open = finish_open(run, sound);
    const char *status = TextFormat("PILOT %s    LEVEL %d / %d    TIME %.2f s    ATTEMPT %d", run.pilot.c_str(),
                                    run.level + 1, Machinery::SCENARIO_COUNT, run.timer, run.attempts);
    draw_centered(status, 15, 24, RAYWHITE, screen_w);

    const char *objective = nullptr;
    const char *locked = nullptr;
    switch (run.objective) {
    case Objective::Gates: {
        const Route &r = run.route;
        objective = open
            ? TextFormat("CHECKPOINTS %d / %d - pad is open, land on it (more gates = better run)", r.passed(), r.total())
            : TextFormat("CHECKPOINTS %d / %d - need %d to open the landing pad", r.passed(), r.total(), r.required());
        locked = TextFormat("FINISH CLOSED - collect %d more checkpoints", r.required() - r.passed());
        break;
    }
    case Objective::Explore: {
        const float share = 100.0f * sound.vision.revealed_share();
        const float target = 100.0f * Machinery::EXPLORE_TARGET;
        objective = open ? TextFormat("ECHO MAP %.0f%% - hall explored, return to the start pad and land", share)
                         : TextFormat("ECHO MAP %.0f%% / %.0f%% - ping (SPACE) all over the hall to open the landing pad", share, target);
        locked = TextFormat("FINISH CLOSED - echo map %.0f%%, need %.0f%%", share, target);
        break;
    }
    case Objective::Inspect: {
        const Inspection &in = run.inspection;
        objective = open ? TextFormat("MACHINES LOGGED %d / %d - all done, return to the start pad and land", in.logged(), in.total())
                    : in.multipoint()
                         ? TextFormat("MACHINES LOGGED %d / %d - record 5 points at each machine (4 sides + top), hold E at each",
                                      in.logged(), in.total())
                         : TextFormat("MACHINES LOGGED %d / %d - hover next to each one, hold E, compare with the instruction",
                                      in.logged(), in.total());
        locked = TextFormat("FINISH CLOSED - %d machines not logged yet", in.total() - in.logged());
        break;
    }
    case Objective::None:
        break;
    }
    if (objective != nullptr && run.phase == Phase::Flying) {
        draw_centered(objective, obj_y, 20, open ? LIME : info, screen_w);
    }
    if (locked != nullptr && run.locked_flash > 0.0f) {
        draw_centered(locked, screen_h / 2 - 140, 36, Fade(ORANGE, fminf(run.locked_flash * 2.0f, 1.0f)), screen_w);
    }

    if (run.phase == Phase::Flying && !run.timer_running) {
        draw_centered(open ? "Press W to start - then come back and land on this pad (L)"
                           : "Press W to start - complete the task, then come back and land on this pad (L)",
                      50, 20, LIME, screen_w);
    }

    if (run.phase == Phase::Flying && run.timer_running && over_pad && open) {
        const float k = 0.6f + 0.4f * sinf(sound.time * 6.0f);
        draw_centered("OVER THE PAD - press L to land", screen_h / 2 - 170, 32, Fade(LIME, k), screen_w);
    }

    if (run.crash_flash > 0.0f) {
        const float a = fminf(run.crash_flash, 1.0f);
        draw_centered("CRASH! Restarting level", screen_h / 2 - 140, 40, Fade(RED, a), screen_w);
    }

    if (run.phase == Phase::Landing) {
        const bool last = run.level + 1 >= Machinery::SCENARIO_COUNT;
        const char *msg = !run.touched_down ? "LANDING..." : last ? "LANDED - mission complete" : "LANDED - next level";
        draw_centered(msg, screen_h / 2 - 170, 36, LIME, screen_w);
    }

    if (run.phase == Phase::AllDone) {
        draw_final_stats(run, screen_w, screen_h);
    }
}

static constexpr size_t MAX_PILOT_NAME = 24;

static void draw_intro(const Run &run, float time, int screen_w, int screen_h) {
    DrawRectangle(0, 0, screen_w, screen_h, Fade(BLACK, 0.82f));

    const int w = 900;
    const int h = 700;
    const int x = (screen_w - w) / 2;
    const int y = (screen_h - h) / 2;
    const Color accent = { 80, 230, 255, 255 };
    DrawRectangle(x, y, w, h, Color { 14, 18, 30, 245 });
    DrawRectangleLines(x, y, w, h, Fade(accent, 0.7f));

    draw_centered("DRONES", y + 30, 60, accent, screen_w);
    draw_centered("indoor drone flight trainer - fly a factory hall by sight, then by sound", y + 100, 20, RAYWHITE, screen_w);

    const char *lines[] = {
        "Every level starts and ends on the start pad: once the task is done the pad turns",
        "             green - hover over it and press L, the drone lands by itself.",
        "Levels 1-3   learn to fly: slalom between columns on both sides of the hall.",
        "             Fly through the checkpoint gates - at least half of them open the pad.",
        "Level 4      echo navigation: the hall is dark, SPACE sends a ping that reveals walls.",
        "             Explore the hall - 95% of the echo map opens the pad.",
        "Level 5      inspection: hover next to each machine, hold E to record its sound,",
        "             compare it with the instruction and log NORMAL or FAULT.",
        "Level 6      plant inspection: 3 rooms, 11 machines. Record each machine from 5 points",
        "             (4 sides + top); the average of the 5 decides NORMAL or FAULT.",
        "",
        "Controls:    mouse - stick,  W / S - speed,  G - camera,  R - restart,  L - land.",
        "Final results are shown after level 6 and saved to results.txt under your name.",
    };
    int ly = y + 150;
    for (const char *l : lines) {
        DrawText(l, x + 50, ly, 18, LIGHTGRAY);
        ly += 26;
    }

    const int by = y + h - 140;
    DrawText("Pilot name:", x + 50, by, 22, accent);
    const int bx = x + 200;
    const int bw = w - 250;
    DrawRectangle(bx, by - 8, bw, 40, Color { 30, 36, 56, 255 });
    DrawRectangleLines(bx, by - 8, bw, 40, accent);
    DrawText(run.pilot.c_str(), bx + 12, by, 24, RAYWHITE);
    if (fmodf(time, 1.0f) < 0.5f) {
        const int cx = bx + 14 + MeasureText(run.pilot.c_str(), 24);
        DrawRectangle(cx, by, 3, 24, RAYWHITE);
    }

    const bool ready = run.pilot.find_first_not_of(' ') != std::string::npos;
    draw_centered(ready ? "ENTER - start" : "type your name to start", y + h - 60, 24,
                  ready ? LIME : GRAY, screen_w);
}

struct MouseCapture {
    bool was_focused = false;
    bool was_on_screen = true;
    float cooldown = 0.0f;
    int skip_frames = 0;  

    void update(float dt) {
        cooldown = fmaxf(cooldown - dt, 0.0f);
        const bool focused = IsWindowFocused();
        const bool on_screen = IsCursorOnScreen();
        const bool regained = focused && !was_focused;
        const bool escaped = focused && was_on_screen && !on_screen;
        const bool clicked = focused && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if ((regained || escaped || (clicked && !on_screen)) && cooldown <= 0.0f) {
            EnableCursor();
            DisableCursor();
            cooldown = 0.3f;
            skip_frames = 2;
        }
        was_focused = focused;
        was_on_screen = on_screen;
    }

    bool take_delta() {
        if (skip_frames > 0) {
            --skip_frames;
            return false;
        }
        return true;
    }
};

static int start_level(int argc, char **argv) {
    if (argc < 2) {
        return 0;
    }
    const int level = std::atoi(argv[1]) - 1;
    return (level >= 0 && level < Machinery::SCENARIO_COUNT) ? level : 0;
}

int main(int argc, char **argv)
{
    const int screenWidth = 1800;
    const int screenHeight = 900;

    InitWindow(screenWidth, screenHeight, "Drones");

    Hall hall(160.0f, 60.0f, 12.0f);
    const SpawnDef spawn = Machinery::spawn(0);
    Drone drone(spawn.position, spawn.yaw);

    Camera camera = {};
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    ViewState view;
    VirtualStick stick;

    SoundWorld sound;
    sound.panel.init();
    sound.audio.init();

    GlowPass glow;
    glow.init(screenWidth, screenHeight);

    Run run;
    load_level(run, start_level(argc, argv), hall, drone, stick, view, sound);
    run.phase = Phase::Intro;

    DisableCursor();
    MouseCapture mouse;
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        const float dt = GetFrameTime();
        sound.time += dt;
        mouse.update(dt);

        const bool typing = run.phase == Phase::Intro;
        if (!typing && IsKeyPressed(KEY_G)) {
            view.mode = (view.mode == ViewMode::FirstPerson) ? ViewMode::ThirdPerson : ViewMode::FirstPerson;
            view.snap = true;
        }
        if (!typing && IsKeyPressed(KEY_V)) {
            sound.organiser_view = !sound.organiser_view;
        }

        run.crash_flash = fmaxf(run.crash_flash - dt, 0.0f);
        run.locked_flash = fmaxf(run.locked_flash - dt, 0.0f);

        switch (run.phase) {
        case Phase::Intro: {
            for (int c = GetCharPressed(); c > 0; c = GetCharPressed()) {
                if (c >= 32 && c <= 126 && run.pilot.size() < MAX_PILOT_NAME) {
                    run.pilot.push_back(static_cast<char>(c));
                }
            }
            if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !run.pilot.empty()) {
                run.pilot.pop_back();
            }
            if (IsKeyPressed(KEY_ENTER) && run.pilot.find_first_not_of(' ') != std::string::npos) {
                run.pilot.erase(run.pilot.find_last_not_of(' ') + 1);
                run.pilot.erase(0, run.pilot.find_first_not_of(' '));
                restart_attempt(run, drone, stick, view);
                run.phase = Phase::Flying;
            }
            break;
        }
        case Phase::Flying: {
            if (IsKeyPressed(KEY_R)) {
                run.attempts++;
                restart_attempt(run, drone, stick, view);
                break;
            }

            if (run.inspection.modal()) {
                run.inspection.update(dt, sound.machines, hall, sound.ear, drone);
                if (run.timer_running) {
                    run.timer += dt;
                }
                break;
            }

            if (mouse.take_delta()) {
                stick.update(dt);
            }

            DroneInput input;
            input.stick = stick.output();
            input.throttle = static_cast<float>(IsKeyDown(KEY_W)) - static_cast<float>(IsKeyDown(KEY_S));

            drone.update(input, dt, hall);
            const int gates_before = run.route.passed();
            run.route.update(drone);
            if (run.route.passed() > gates_before) {
                sound.audio.checkpoint();
            }
            run.inspection.update(dt, sound.machines, hall, sound.ear, drone);

            if (sound.active && IsKeyPressed(KEY_SPACE)) {
                sound.vision.ping(drone.position(), sound.time, hall);
            }

            if (!run.timer_running && drone.current_speed() > 0.0f) {
                run.timer_running = true;
            }
            if (run.timer_running) {
                run.timer += dt;
            }

            if (drone.collided()) {
                run.attempts++;
                run.crash_flash = 1.5f;
                restart_attempt(run, drone, stick, view);
            } else if (IsKeyPressed(KEY_L) && run.timer_running && run.finish.over(drone.position())) {
                if (!finish_open(run, sound)) {
                    run.locked_flash = 1.0f;
                    break;
                }
                run.phase = Phase::Landing;
                run.touched_down = false;
                stick.value = { 0.0f, 0.0f };
            }
            break;
        }
        case Phase::Landing:
            if (!run.touched_down) {
                run.timer += dt;
                if (drone.land_step(run.finish.touchdown(), dt)) {
                    run.touched_down = true;
                    run.phase_timer = LANDED_WAIT;

                    const LevelResult r = { run.level, run.timer, run.attempts };
                    run.results.push_back(r);
                    save_result(r, run.pilot);
                    if (run.objective == Objective::Inspect) {
                        const std::vector<Diagnosis> &diag = run.inspection.diagnoses();
                        run.diagnoses.insert(run.diagnoses.end(), diag.begin(), diag.end());
                        save_diagnoses(diag, run.pilot);
                    }
                }
            } else {
                drone.land_step(run.finish.touchdown(), dt);  
                run.phase_timer -= dt;
                if (run.phase_timer <= 0.0f) {
                    if (run.level + 1 < Machinery::SCENARIO_COUNT) {
                        load_level(run, run.level + 1, hall, drone, stick, view, sound);
                    } else {
                        run.phase = Phase::AllDone;
                    }
                }
            }
            break;
        case Phase::AllDone:
            if (IsKeyPressed(KEY_ENTER)) {
                run.results.clear();
                run.diagnoses.clear();
                load_level(run, 0, hall, drone, stick, view, sound);
            } else if (IsKeyPressed(KEY_N)) {
                run.results.clear();
                run.diagnoses.clear();
                load_level(run, 0, hall, drone, stick, view, sound);
                run.pilot.clear();
                run.phase = Phase::Intro;
            }
            break;
        }

        if (sound.active) {
            sound.ear.update(sound.machines, hall, drone.position(), drone.current_speed() / drone.max_speed);
            sound.vision.update(dt, sound.time, sound.ear, sound.machines, drone, hall);
            sound.panel.push(sound.ear);
        }

        sound.audio.update(drone, sound.machines, hall, run.phase == Phase::Flying || run.phase == Phase::Landing);

        update_camera(camera, view, drone, hall, dt);

        const bool sound_vision = sound.active && !sound.organiser_view;
        const bool open = finish_open(run, sound);
        const bool over_pad = run.finish.over(drone.position());

        if (sound_vision) {
            glow.begin();
                BeginMode3D(camera);
                    sound.vision.draw(hall, sound.machines, sound.time);
                    hall.draw_pads();
                    if (view.mode == ViewMode::ThirdPerson) {
                        drone.draw();
                    }
                    if (run.phase == Phase::Flying) {
                        run.inspection.draw_points(sound.time);
                    }
                    draw_pad(run.finish, sound.time, open, over_pad, pad_color(sound), hall.height());
                EndMode3D();
            glow.end();
        }

        BeginDrawing();
            ClearBackground(BLACK);

            if (sound_vision) {
                glow.draw();
            } else {
                BeginMode3D(camera);
                    hall.draw();
                    for (const Machine &m : sound.machines) {
                        m.draw_solid(sound.time);
                    }
                    if (view.mode == ViewMode::ThirdPerson) {
                        drone.draw();
                    }
                    run.route.draw(sound.time);
                    if (run.phase == Phase::Flying) {
                        run.inspection.draw_points(sound.time);
                    }
                    draw_pad(run.finish, sound.time, open, over_pad, pad_color(sound), hall.height());
                EndMode3D();
            }

            draw_stick(stick, screenWidth / 2, screenHeight / 2);
            draw_throttle(drone, screenWidth - 50, screenHeight - 250);
            draw_info(view, drone, sound.active);
            if (sound.active) {
                draw_sound_hud(sound, screenWidth, screenHeight);
                if (sound.organiser_view) {
                    draw_centered("ORGANISER VIEW - not available to teams (V)", 80, 20, Fade(RED, 0.9f), screenWidth);
                }
            }
            if (run.phase == Phase::Intro) {
                draw_intro(run, sound.time, screenWidth, screenHeight);
            } else {
                if (run.phase == Phase::Flying) {
                    run.inspection.draw_hud(sound.machines, camera, screenWidth, screenHeight);
                }
                draw_run_hud(run, sound, over_pad, screenWidth, screenHeight);
                if (run.phase == Phase::Flying) {
                    run.inspection.draw_modal(sound.machines, screenWidth, screenHeight);
                }
            }
        EndDrawing();
    }

    glow.unload();
    sound.panel.unload();
    sound.audio.unload();
    CloseWindow();

    return 0;
}
