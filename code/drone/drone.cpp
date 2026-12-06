#include "drone/drone.h"

#include "map/hall.h"

#include "raymath.h"
#include "rlgl.h"

Drone::Drone(Vector3 position) : position_(position) {}

BoundingBox Drone::bounds_at(Vector3 p) const {
    const float h = half_size;
    return { 
        { p.x - h, p.y - h, p.z - h }, 
        { p.x + h, p.y + h, p.z + h } 
    };
}

void Drone::update(const DroneInput &input, float yaw, float dt, const Hall &hall) {
    yaw_ = yaw;

    const Vector3 forward = { sinf(yaw), 0.0f, cosf(yaw) };
    const Vector3 right = { -cosf(yaw), 0.0f, sinf(yaw) };

    Vector3 horizontal = Vector3Add(Vector3Scale(forward, input.forward), Vector3Scale(right, input.right));
    if (Vector3Length(horizontal) > 1.0f) {
        horizontal = Vector3Normalize(horizontal); 
    }

    const Vector3 delta = {
        horizontal.x * speed * dt,
        input.up * vertical_speed * dt,
        horizontal.z * speed * dt,
    };

    Vector3 next = position_;

    next.x += delta.x;
    if (hall.collides(bounds_at(next))) {
        next.x = position_.x;
    }

    next.y += delta.y;
    if (hall.collides(bounds_at(next))) {
        next.y = position_.y;
    }

    next.z += delta.z;
    if (hall.collides(bounds_at(next))) {
        next.z = position_.z;
    }

    position_ = next;
}

void Drone::draw() const {
    rlPushMatrix();
    rlTranslatef(position_.x, position_.y, position_.z);
    rlRotatef(yaw_ * RAD2DEG, 0.0f, 1.0f, 0.0f);

    DrawCube({ 0, 0, 0 }, 0.35f, 0.12f, 0.35f, DARKGRAY);
    DrawCubeWires({ 0, 0, 0 }, 0.35f, 0.12f, 0.35f, BLACK);

    DrawCube({ 0, 0, 0.2f }, 0.1f, 0.06f, 0.06f, RED);

    const float a = 0.3f;
    const Vector3 rotors[4] = { { a, 0, a }, { -a, 0, a }, { a, 0, -a }, { -a, 0, -a } };
    for (const Vector3 &r : rotors) {
        DrawLine3D({ 0, 0, 0 }, r, BLACK);
        DrawCylinder({ r.x, 0.05f, r.z }, 0.13f, 0.13f, 0.02f, 12, Fade(SKYBLUE, 0.8f));
    }

    rlPopMatrix();
}
