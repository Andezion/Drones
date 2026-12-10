#pragma once

#include "raylib.h"

#include <vector>

class Drone;

struct GateDef {
    Vector3 center;
    float size; 
};

class Route {
public:
    void reset(const std::vector<GateDef> &gates, Vector3 finish);

    void update(const Drone &drone);

    void draw(float time) const;

    bool empty() const {
        return gates_.empty();
    }

    int passed() const {
        return next_;
    }

    int total() const {
        return static_cast<int>(gates_.size());
    }

private:
    Vector3 direction(int i) const;

    std::vector<GateDef> gates_;
    Vector3 finish_ = { 0.0f, 0.0f, 0.0f };
    int next_ = 0;
};
