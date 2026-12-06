#include "raylib.h"
#include "raymath.h"

#include "drone/drone.h"
#include "map/hall.h"

#include <cmath>

enum class ViewMode { FirstPerson, ThirdPerson };

struct ViewState {
    ViewMode mode = ViewMode::FirstPerson;
    float yaw = 0.0f;           
    float pitch = 0.0f;         
    float follow_distance = 4.0f;
    float follow_height = 0.6f; 
};

static Vector3 look_direction(float yaw, float pitch) {
    return { 
        cosf(pitch) * sinf(yaw), 
        sinf(pitch), 
        cosf(pitch) * cosf(yaw) };
}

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

static void update_camera(Camera &camera, const ViewState &view, const Drone &drone, const Hall &hall) {
    const Vector3 dir = look_direction(view.yaw, view.pitch);

    if (view.mode == ViewMode::FirstPerson) {
        camera.position = drone.position();
        camera.target = Vector3Add(camera.position, dir);
    } else {
        Vector3 target = Vector3Add(drone.position(), { 
            0.0f, view.follow_height, 0.0f 
        });

        target.y = fminf(target.y, hall.height() - 0.3f); 

        const Vector3 back = Vector3Negate(dir);
        const float dist = clip_camera_distance(hall, target, back, view.follow_distance);

        camera.position = Vector3Add(target, Vector3Scale(back, dist));
        camera.target = target;
    }
    camera.up = { 0.0f, 1.0f, 0.0f };
}

static void draw_info(const ViewState &view, const Drone &drone) {
    DrawRectangle(5, 5, 300, 95, Fade(SKYBLUE, 0.5f));
    DrawRectangleLines(5, 5, 300, 95, BLUE);

    DrawText("Controls:", 15, 15, 10, BLACK);
    DrawText("- Move: W, A, S, D", 15, 30, 10, BLACK);
    DrawText("- Up / Down: Space / Left-Ctrl", 15, 45, 10, BLACK);
    DrawText("- Look: mouse", 15, 60, 10, BLACK);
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

    Hall hall(60.0f, 40.0f, 12.0f);
    Drone drone({ 0.0f, 2.0f, 0.0f });

    Camera camera = {};
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    ViewState view;
    const float mouse_sensitivity = 0.003f;

    DisableCursor();
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        const float dt = GetFrameTime();

        if (IsKeyPressed(KEY_G)) {
            view.mode = (view.mode == ViewMode::FirstPerson) ? ViewMode::ThirdPerson : ViewMode::FirstPerson;
        }

        const Vector2 md = GetMouseDelta();
        view.yaw -= md.x * mouse_sensitivity;
        view.pitch -= md.y * mouse_sensitivity;

        if (view.mode == ViewMode::FirstPerson) {
            view.pitch = Clamp(view.pitch, -85.0f * DEG2RAD, 85.0f * DEG2RAD);
        } else {
            view.pitch = Clamp(view.pitch, -60.0f * DEG2RAD, 30.0f * DEG2RAD);
        }

        DroneInput input;
        input.forward = static_cast<float>(IsKeyDown(KEY_W)) - static_cast<float>(IsKeyDown(KEY_S));
        input.right = static_cast<float>(IsKeyDown(KEY_D)) - static_cast<float>(IsKeyDown(KEY_A));
        input.up = static_cast<float>(IsKeyDown(KEY_SPACE)) - static_cast<float>(IsKeyDown(KEY_LEFT_CONTROL));

        drone.update(input, view.yaw, dt, hall);
        update_camera(camera, view, drone, hall);

        BeginDrawing();
            ClearBackground(BLACK);

            BeginMode3D(camera);
                hall.draw();
                if (view.mode == ViewMode::ThirdPerson) {
                    drone.draw();
                }
            EndMode3D();

            if (view.mode == ViewMode::FirstPerson) {
                const int cx = screenWidth / 2, cy = screenHeight / 2;
                
                DrawLine(cx - 8, cy, cx + 8, cy, WHITE);
                DrawLine(cx, cy - 8, cx, cy + 8, WHITE);
            }

            draw_info(view, drone);
        EndDrawing();
    }

    CloseWindow();

    return 0;
}
