#include "raylib.h"
#include "raymath.h"

#include "drone/drone.h"
#include "light/glow_pass.h"
#include "light/sound_vision.h"
#include "light/spectrum_panel.h"
#include "logic/ear.h"
#include "logic/inspection.h"
#include "map/hall.h"
#include "map/machine.h"
#include "map/machinery.h"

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
    const int h = sound_level ? 140 : 110;
    DrawRectangle(5, 5, 300, h, Fade(SKYBLUE, 0.5f));
    DrawRectangleLines(5, 5, 300, h, BLUE);

    DrawText("Controls:", 15, 15, 10, BLACK);
    DrawText("- Steer: mouse (virtual stick)", 15, 30, 10, BLACK);
    DrawText("- Center stick: hold right mouse button", 15, 45, 10, BLACK);
    DrawText("- Speed up / slow down: W / S", 15, 60, 10, BLACK);
    DrawText("- Switch view: G", 15, 75, 10, BLACK);
    DrawText("- Restart level: R", 15, 90, 10, BLACK);
    if (sound_level) {
        DrawText("- Ping (echo): SPACE", 15, 105, 10, BLACK);
        DrawText("- Organiser view (no sound vision): V", 15, 120, 10, BLACK);
    }

    const Vector3 p = drone.position();
    DrawText(TextFormat("View: %s", view.mode == ViewMode::FirstPerson ? "FIRST PERSON" : "THIRD PERSON"),
             320, 15, 10, BLACK);
    DrawText(TextFormat("Pos: (%.2f, %.2f, %.2f)", p.x, p.y, p.z), 320, 30, 10, BLACK);
}

enum class Phase { Intro, Flying, LevelComplete, AllDone };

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
        out << "    pilot " << pilot << "  machine " << d.id << " (" << machine_type_name(d.type) << ")"
            << "  verdict " << (d.said_fault ? "FAULT" : "NORMAL")
            << "  actual " << machine_state_name(d.truth)
            << "  " << (d.correct() ? "correct" : "WRONG") << "\n";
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
    run.route.reset(Machinery::route(run.level), run.finish.center);
    run.inspection.reset(run.objective == Objective::Inspect ? Machinery::machines(run.level) : std::vector<Machine> {});
}

struct SoundWorld {
    std::vector<Machine> machines;
    Ear ear;
    SoundVision vision;
    SpectrumPanel panel;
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
    if (sound.active) {
        sound.vision.build(hall, sound.machines);
    }

    restart_attempt(run, drone, stick, view);

    if (sound.active) {
        sound.vision.ping(drone.position(), sound.time, hall);
    }
}

static void draw_finish(const FinishDef &f, bool open) {
    DrawCubeV(f.center, f.size, Fade(open ? GREEN : RED, 0.25f));
    DrawCubeWiresV(f.center, f.size, open ? LIME : MAROON);
}

static void draw_finish_beacon(const FinishDef &f, float time, bool open) {
    const float k = 0.55f + 0.45f * sinf(time * 4.0f);
    DrawCubeWiresV(f.center, f.size, Fade(open ? LIME : RED, k));
    const Vector3 inner = { f.size.x * 0.6f, f.size.y * 0.6f, f.size.z * 0.6f };
    DrawCubeWiresV(f.center, inner, Fade(open ? GREEN : MAROON, 1.0f - k));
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

static void draw_run_hud(const Run &run, const SoundWorld &sound, int screen_w, int screen_h) {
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
            ? TextFormat("CHECKPOINTS %d / %d - finish is open (more gates = better run)", r.passed(), r.total())
            : TextFormat("CHECKPOINTS %d / %d - need %d to open the finish", r.passed(), r.total(), r.required());
        locked = TextFormat("FINISH CLOSED - collect %d more checkpoints", r.required() - r.passed());
        break;
    }
    case Objective::Explore: {
        const float share = 100.0f * sound.vision.revealed_share();
        const float target = 100.0f * Machinery::EXPLORE_TARGET;
        objective = open ? TextFormat("ECHO MAP %.0f%% - hall explored, finish is open", share)
                         : TextFormat("ECHO MAP %.0f%% / %.0f%% - ping (SPACE) all over the hall to open the finish", share, target);
        locked = TextFormat("FINISH CLOSED - echo map %.0f%%, need %.0f%%", share, target);
        break;
    }
    case Objective::Inspect: {
        const Inspection &in = run.inspection;
        objective = open ? TextFormat("MACHINES LOGGED %d / %d - all done, finish is open", in.logged(), in.total())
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
        draw_centered(open ? "Press W to start - fly into the green zone"
                           : "Press W to start - complete the task, then fly into the finish zone",
                      50, 20, LIME, screen_w);
    }

    if (run.crash_flash > 0.0f) {
        const float a = fminf(run.crash_flash, 1.0f);
        draw_centered("CRASH! Restarting level", screen_h / 2 - 140, 40, Fade(RED, a), screen_w);
    }

    if (run.phase == Phase::LevelComplete) {
        const LevelResult &r = run.results.back();
        DrawRectangle(0, screen_h / 2 - 160, screen_w, 110, Fade(BLACK, 0.6f));
        draw_centered(TextFormat("LEVEL %d COMPLETE", r.level + 1), screen_h / 2 - 150, 40, LIME, screen_w);
        draw_centered(TextFormat("Time: %.2f s   Attempts: %d", r.time, r.attempts),
                      screen_h / 2 - 100, 28, RAYWHITE, screen_w);
    }

    if (run.phase == Phase::AllDone) {
        const int rows = static_cast<int>(run.results.size());
        const int diag_rows = run.diagnoses.empty() ? 0 : static_cast<int>(run.diagnoses.size()) + 2;
        const int box_h = 140 + rows * 32 + diag_rows * 26;
        const int top = (screen_h - box_h) / 2;
        DrawRectangle(0, top, screen_w, box_h, Fade(BLACK, 0.8f));
        draw_centered("ALL LEVELS COMPLETE", top + 15, 40, LIME, screen_w);

        float total = 0.0f;
        for (int i = 0; i < rows; ++i) {
            const LevelResult &r = run.results[i];
            total += r.time;
            draw_centered(TextFormat("Level %d:  %6.2f s   (attempts: %d)", r.level + 1, r.time, r.attempts),
                          top + 70 + i * 32, 24, RAYWHITE, screen_w);
        }
        int y = top + 70 + rows * 32;
        if (!run.diagnoses.empty()) {
            int correct = 0;
            for (const Diagnosis &d : run.diagnoses) {
                correct += d.correct() ? 1 : 0;
            }
            draw_centered(TextFormat("MACHINE INSPECTION: %d / %d correct", correct, static_cast<int>(run.diagnoses.size())),
                          y + 6, 24, Color { 80, 230, 255, 255 }, screen_w);
            y += 40;
            for (const Diagnosis &d : run.diagnoses) {
                const char *line = TextFormat("%s  %-13s  your verdict: %-6s   actual: %-15s  %s", d.id.c_str(),
                                              machine_type_name(d.type), d.said_fault ? "FAULT" : "NORMAL",
                                              machine_state_name(d.truth), d.correct() ? "OK" : "WRONG");
                draw_centered(line, y, 20, d.correct() ? Color { 90, 220, 120, 255 } : Color { 255, 90, 110, 255 }, screen_w);
                y += 26;
            }
        }
        draw_centered(TextFormat("Total: %.2f s   -   saved to %s   -   Enter: play again   N: new pilot", total, RESULTS_FILE),
                      y + 10, 20, YELLOW, screen_w);
    }
}

static constexpr size_t MAX_PILOT_NAME = 24;

static void draw_intro(const Run &run, float time, int screen_w, int screen_h) {
    DrawRectangle(0, 0, screen_w, screen_h, Fade(BLACK, 0.82f));

    const int w = 900;
    const int h = 620;
    const int x = (screen_w - w) / 2;
    const int y = (screen_h - h) / 2;
    const Color accent = { 80, 230, 255, 255 };
    DrawRectangle(x, y, w, h, Color { 14, 18, 30, 245 });
    DrawRectangleLines(x, y, w, h, Fade(accent, 0.7f));

    draw_centered("DRONES", y + 30, 60, accent, screen_w);
    draw_centered("indoor drone flight trainer - fly a factory hall by sight, then by sound", y + 100, 20, RAYWHITE, screen_w);

    const char *lines[] = {
        "Levels 1-3   learn to fly: slalom between columns on both sides of the hall.",
        "             Fly through the checkpoint gates - at least half of them open the finish.",
        "Level 4      echo navigation: the hall is dark, SPACE sends a ping that reveals walls.",
        "             Explore the hall - 95% of the echo map opens the finish.",
        "Level 5      inspection: hover next to each machine, hold E to record its sound,",
        "             compare it with the instruction and log NORMAL or FAULT.",
        "Level 6      free flight in the dark.",
        "",
        "Controls:    mouse - stick,  W / S - speed,  G - camera,  R - restart level.",
        "Results (time and attempts per level) are saved to results.txt under your name.",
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

    GlowPass glow;
    glow.init(screenWidth, screenHeight);

    Run run;
    load_level(run, start_level(argc, argv), hall, drone, stick, view, sound);
    run.phase = Phase::Intro;

    DisableCursor();
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        const float dt = GetFrameTime();
        sound.time += dt;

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

            stick.update(dt);

            DroneInput input;
            input.stick = stick.output();
            input.throttle = static_cast<float>(IsKeyDown(KEY_W)) - static_cast<float>(IsKeyDown(KEY_S));

            drone.update(input, dt, hall);
            run.route.update(drone);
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
            } else if (CheckCollisionBoxes(drone.bounds(), run.finish.box())) {
                if (!finish_open(run, sound)) {
                    run.locked_flash = 0.5f;
                    break;
                }
                const LevelResult r = { run.level, run.timer, run.attempts };
                run.results.push_back(r);
                save_result(r, run.pilot);
                if (run.objective == Objective::Inspect) {
                    run.diagnoses = run.inspection.diagnoses();
                    save_diagnoses(run.diagnoses, run.pilot);
                }
                run.phase = Phase::LevelComplete;
                run.phase_timer = 2.5f;
            }
            break;
        }
        case Phase::LevelComplete:
            run.phase_timer -= dt;
            if (run.phase_timer <= 0.0f) {
                if (run.level + 1 < Machinery::SCENARIO_COUNT) {
                    load_level(run, run.level + 1, hall, drone, stick, view, sound);
                } else {
                    run.phase = Phase::AllDone;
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

        update_camera(camera, view, drone, hall, dt);

        const bool sound_vision = sound.active && !sound.organiser_view;

        if (sound_vision) {
            glow.begin();
                BeginMode3D(camera);
                    sound.vision.draw(hall, sound.machines, sound.time);
                    hall.draw_pads();
                    if (view.mode == ViewMode::ThirdPerson) {
                        drone.draw();
                    }
                    draw_finish_beacon(run.finish, sound.time, finish_open(run, sound));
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
                    draw_finish(run.finish, finish_open(run, sound));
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
                draw_run_hud(run, sound, screenWidth, screenHeight);
                if (run.phase == Phase::Flying) {
                    run.inspection.draw_modal(sound.machines, screenWidth, screenHeight);
                }
            }
        EndDrawing();
    }

    glow.unload();
    sound.panel.unload();
    CloseWindow();

    return 0;
}
