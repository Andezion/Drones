#include "raylib.h"
#include "raymath.h"

#include "drone/drone.h"
#include "map/hall.h"
#include "map/machinery.h"

#include <cmath>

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

static void draw_info(const ViewState &view, const Drone &drone) {
    DrawRectangle(5, 5, 300, 95, Fade(SKYBLUE, 0.5f));
    DrawRectangleLines(5, 5, 300, 95, BLUE);

    DrawText("Controls:", 15, 15, 10, BLACK);
    DrawText("- Steer: mouse (virtual stick)", 15, 30, 10, BLACK);
    DrawText("- Center stick: hold right mouse button", 15, 45, 10, BLACK);
    DrawText("- Speed up / slow down: W / S", 15, 60, 10, BLACK);
    DrawText("- Switch view: G", 15, 75, 10, BLACK);

    const Vector3 p = drone.position();
    DrawText(TextFormat("View: %s", view.mode == ViewMode::FirstPerson ? "FIRST PERSON" : "THIRD PERSON"),
             320, 15, 10, BLACK);
    DrawText(TextFormat("Pos: (%.2f, %.2f, %.2f)", p.x, p.y, p.z), 320, 30, 10, BLACK);
}

int main(void)
{
    const int screenWidth = 1800;
    const int screenHeight = 900;

    InitWindow(screenWidth, screenHeight, "Drones");

    Hall hall(160.0f, 60.0f, 12.0f);
    const int level = 1;
    Machinery::load(hall, level);
    const SpawnDef spawn = Machinery::spawn(level);
    Drone drone(spawn.position, spawn.yaw);

    Camera camera = {};
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    ViewState view;
    VirtualStick stick;

    DisableCursor();
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        const float dt = GetFrameTime();

        if (IsKeyPressed(KEY_G)) {
            view.mode = (view.mode == ViewMode::FirstPerson) ? ViewMode::ThirdPerson : ViewMode::FirstPerson;
            view.snap = true;
        }

        stick.update(dt);

        DroneInput input;
        input.stick = stick.output();
        input.throttle = static_cast<float>(IsKeyDown(KEY_W)) - static_cast<float>(IsKeyDown(KEY_S));

        drone.update(input, dt, hall);
        update_camera(camera, view, drone, hall, dt);

        BeginDrawing();
            ClearBackground(BLACK);

            BeginMode3D(camera);
                hall.draw();
                if (view.mode == ViewMode::ThirdPerson) {
                    drone.draw();
                }
            EndMode3D();

            draw_stick(stick, screenWidth / 2, screenHeight / 2);
            draw_throttle(drone, screenWidth - 50, screenHeight - 250);
            draw_info(view, drone);
        EndDrawing();
    }

    CloseWindow();

    return 0;
}
