#include "drone/drone.h"

#include "map/hall.h"

#include "raymath.h"
#include "rlgl.h"

Drone::Drone(Vector3 position) : position_(position), rotation_(QuaternionIdentity()) {}

BoundingBox Drone::bounds_at(Vector3 p) const {
    const float h = half_size;
    return {
        { p.x - h, p.y - h, p.z - h },
        { p.x + h, p.y + h, p.z + h }
    };
}

Vector3 Drone::forward() const {
    return Vector3RotateByQuaternion({ 0.0f, 0.0f, 1.0f }, rotation_);
}

Vector3 Drone::up() const {
    return Vector3RotateByQuaternion({ 0.0f, 1.0f, 0.0f }, rotation_);
}

Vector3 Drone::right() const {
    return Vector3RotateByQuaternion({ 1.0f, 0.0f, 0.0f }, rotation_);
}

void Drone::update(const DroneInput &input, float dt, const Hall &hall) {
    const Quaternion q_pitch = QuaternionFromAxisAngle(right(), input.stick.y * pitch_rate * dt);
    const Quaternion q_roll = QuaternionFromAxisAngle(forward(), input.stick.x * roll_rate * dt);
    const Quaternion q_yaw = QuaternionFromAxisAngle(up(), -input.stick.x * yaw_rate * dt);

    rotation_ = QuaternionMultiply(q_pitch, rotation_);
    rotation_ = QuaternionMultiply(q_roll, rotation_);
    rotation_ = QuaternionMultiply(q_yaw, rotation_);
    rotation_ = QuaternionNormalize(rotation_);

    speed_ = Clamp(speed_ + input.throttle * acceleration * dt, 0.0f, max_speed);

    move(Vector3Scale(forward(), speed_ * dt), hall);
}

void Drone::move(Vector3 delta, const Hall &hall) {
    Vector3 next = position_;
    bool blocked = false;

    next.x += delta.x;
    if (hall.collides(bounds_at(next))) {
        next.x = position_.x;
        blocked = true;
    }

    next.y += delta.y;
    if (hall.collides(bounds_at(next))) {
        next.y = position_.y;
        blocked = true;
    }

    next.z += delta.z;
    if (hall.collides(bounds_at(next))) {
        next.z = position_.z;
        blocked = true;
    }

    position_ = next;

    if (blocked) {
        speed_ = 0.0f;
    }
}

void Drone::draw() const {
    Matrix transform = QuaternionToMatrix(rotation_);
    transform.m12 = position_.x;
    transform.m13 = position_.y;
    transform.m14 = position_.z;

    rlPushMatrix();
    rlMultMatrixf(MatrixToFloat(transform));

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
