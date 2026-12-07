#pragma once

#include "raylib.h"

#include <vector>

class MapStorage;

struct Machinery {
    BoundingBox bounds;
    Color color;
};

class MachineryDelegator {
public:
    MachineryDelegator(int map_type) = default;

    void draw() const;

    void add_machinery(const BoundingBox &bounds, Color color);

    const std::vector<Machinery> &machinery() const { 
        return machinery_; 
    }

    bool collides(const BoundingBox &box) const;

private:
    std::vector<Machinery> machinery_;
};