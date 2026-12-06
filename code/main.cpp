#include "raylib.h"

int main()
{
    InitWindow(1280, 720, "Drones");
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Drones", 20, 20, 40, DARKGRAY);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
