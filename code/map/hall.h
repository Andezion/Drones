#pragma once

#include "raylib.h"

#include <vector>

struct Solid {
    BoundingBox box;
    Color color;
    bool visible = true; 
};

class Hall {
public:
    Hall(float width, float length, float height, float thickness = 1.0f);

    void draw() const;

    void add_obstacle(BoundingBox box, Color color);

    void add_collider(BoundingBox box);

    void add_pad(Vector3 center, Vector2 size, Color color);

    void draw_pads() const;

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

    struct Pad {
        Vector3 center;
        Vector2 size;
        Color color;
    };

    void draw_pad(const Pad &p) const;

    std::vector<Solid> solids_;
    std::vector<Pad> pads_;
};
