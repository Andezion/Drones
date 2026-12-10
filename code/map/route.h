#pragma once

#include "raylib.h"

#include <cstdint>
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
        return passed_count_;
    }

    int total() const {
        return static_cast<int>(gates_.size());
    }

    int required() const {
        return (total() + 1) / 2;
    }

    bool enough() const {
        return passed_count_ >= required();
    }

private:
    Vector3 direction(int i) const;

    std::vector<GateDef> gates_;
    std::vector<uint8_t> passed_;
    Vector3 finish_ = { 0.0f, 0.0f, 0.0f };
    int next_ = 0;
    int passed_count_ = 0;
};
