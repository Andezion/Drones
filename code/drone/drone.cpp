#include "drone/drone.h"

#include "map/hall.h"

#include "raymath.h"
#include "rlgl.h"

Drone::Drone(Vector3 position, float yaw)
    : position_(position),
      rotation_(QuaternionFromAxisAngle({ 0.0f, 1.0f, 0.0f }, yaw)),
      yaw_(yaw) {}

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
    yaw_ -= input.stick.x * yaw_rate * dt;
    yaw_ = Wrap(yaw_, -PI, PI);

    pitch_ = Clamp(pitch_ + input.stick.y * pitch_rate * dt, -max_pitch, max_pitch);

    const Quaternion q_yaw = QuaternionFromAxisAngle({ 0.0f, 1.0f, 0.0f }, yaw_);
    const Quaternion q_pitch = QuaternionFromAxisAngle({ 1.0f, 0.0f, 0.0f }, pitch_);
    rotation_ = QuaternionNormalize(QuaternionMultiply(q_yaw, q_pitch));

    speed_ = Clamp(speed_ + input.throttle * acceleration * dt, 0.0f, max_speed);

    move(Vector3Scale(forward(), speed_ * dt), hall);
}

bool Drone::land_step(Vector3 target, float dt) {
    speed_ = 0.0f;
    collided_ = false;

    pitch_ = Lerp(pitch_, 0.0f, fminf(4.0f * dt, 1.0f));
    const Quaternion q_yaw = QuaternionFromAxisAngle({ 0.0f, 1.0f, 0.0f }, yaw_);
    const Quaternion q_pitch = QuaternionFromAxisAngle({ 1.0f, 0.0f, 0.0f }, pitch_);
    rotation_ = QuaternionNormalize(QuaternionMultiply(q_yaw, q_pitch));

    const float k = fminf(3.0f * dt, 1.0f);
    position_.x = Lerp(position_.x, target.x, k);
    position_.z = Lerp(position_.z, target.z, k);

    const float height = position_.y - target.y;
    const float vy = Clamp(height * 0.9f, 0.35f, 2.5f);
    position_.y = fmaxf(position_.y - vy * dt, target.y);

    return position_.y <= target.y + 1e-3f;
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
    collided_ = blocked;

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
