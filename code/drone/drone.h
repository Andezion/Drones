#pragma once

#include "raylib.h"

class Hall;

struct DroneInput {
    Vector2 stick = { 0.0f, 0.0f }; 
    float throttle = 0.0f;          
};

class Drone {
public:
    explicit Drone(Vector3 position, float yaw = 0.0f);

    void update(const DroneInput &input, float dt, const Hall &hall);

    bool land_step(Vector3 target, float dt);

    void draw() const;

    BoundingBox bounds() const {
        return bounds_at(position_);
    }

    Vector3 position() const {
        return position_;
    }

    Quaternion rotation() const {
        return rotation_;
    }

    float current_speed() const {
        return speed_;
    }

    bool collided() const {
        return collided_;
    }

    Vector3 forward() const;
    Vector3 up() const;
    Vector3 right() const;

    float max_speed = 10.0f;
    float acceleration = 8.0f;
    float pitch_rate = 1.5f;
    float yaw_rate = 1.0f;
    float max_pitch = 1.4f; 
    float half_size = 0.4f;

private:
    BoundingBox bounds_at(Vector3 p) const;
    void move(Vector3 delta, const Hall &hall);

    Vector3 position_;
    Quaternion rotation_;
    float yaw_ = 0.0f;
    float pitch_ = 0.0f;
    float speed_ = 0.0f;
    bool collided_ = false;
};
