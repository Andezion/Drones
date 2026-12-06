#pragma once

#include "raylib.h"

#include <vector>

struct Solid {
    BoundingBox box;
    Color color;
};

class Hall {
public:
    Hall(float width, float length, float height, float thickness = 1.0f);

    void draw() const;

    void add_obstacle(BoundingBox box, Color color);

    bool collides(const BoundingBox &box) const;

    const std::vector<Solid> &solids() const { 
        return solids_; 
    }

    float width() const { 
        return width_; 
    }

    float length() const { 
        return length_; 
    }
    
    float height() const { 
        return height_; 
    }

private:
    void draw_floor_grid() const;

    float width_;
    float length_;
    float height_;

    std::vector<Solid> solids_;
};
