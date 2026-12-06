#pragma once

#include "raylib.h"

class Hall;

struct DroneInput {
    float forward = 0.0f;  
    float right = 0.0f;  
    float up = 0.0f;  
};

class Drone {
public:
    explicit Drone(Vector3 position);

    void update(const DroneInput &input, float yaw, float dt, const Hall &hall);

    void draw() const;

    BoundingBox bounds() const { 
        return bounds_at(position_); 
    }

    Vector3 position() const { 
        return position_; 
    }
    float yaw() const { 
        return yaw_; 
    }

    float speed = 8.0f;       
    float vertical_speed = 5.0f; 
    float half_size = 0.4f;      

private:
    BoundingBox bounds_at(Vector3 p) const;

    Vector3 position_;
    float yaw_ = 0.0f;
};
