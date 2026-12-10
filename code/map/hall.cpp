#include "map/hall.h"

void draw_solid(const Solid &s) {
    const Vector3 size = {
        s.box.max.x - s.box.min.x,
        s.box.max.y - s.box.min.y,
        s.box.max.z - s.box.min.z,
    };
    const Vector3 center = {
        s.box.min.x + size.x / 2.0f,
        s.box.min.y + size.y / 2.0f,
        s.box.min.z + size.z / 2.0f,
    };
    DrawCubeV(center, size, s.color);
    DrawCubeWiresV(center, size, Fade(BLACK, 0.4f)); 
}

Hall::Hall(float width, float length, float height, float t)
    : width_(width), length_(length), height_(height) {
    const float hw = width / 2.0f;
    const float hl = length / 2.0f;

    const Color floor_color = GRAY;
    const Color ceil_color  = GRAY;

    
    const Color wall_north = { 70, 75, 95, 255 };  
    const Color wall_south = { 95, 75, 70, 255 };  
    const Color wall_west  = { 75, 92, 75, 255 };  
    const Color wall_east  = { 92, 88, 68, 255 };  

    solids_.push_back({ { { -hw - t, -t, -hl - t }, { hw + t, 0.0f, hl + t } }, floor_color });
    solids_.push_back({ { { -hw - t, height, -hl - t }, { hw + t, height + t, hl + t } }, ceil_color });

    solids_.push_back({ { { -hw, 0.0f, -hl - t }, { hw, height, -hl } }, wall_north });
    solids_.push_back({ { { -hw, 0.0f, hl }, { hw, height, hl + t } }, wall_south });
    solids_.push_back({ { { -hw - t, 0.0f, -hl - t }, { -hw, height, hl + t } }, wall_west });
    solids_.push_back({ { { hw, 0.0f, -hl - t }, { hw + t, height, hl + t } }, wall_east });
}

void Hall::add_obstacle(BoundingBox box, Color color) {
    solids_.push_back({ box, color });
}

void Hall::add_collider(BoundingBox box) {
    solids_.push_back({ box, BLANK, false });
}

void Hall::draw_pads() const {
    for (const Pad &p : pads_) {
        draw_pad(p);
    }
}

void Hall::add_pad(Vector3 center, Vector2 size, Color color) {
    pads_.push_back({ center, size, color });
}

void Hall::draw_pad(const Pad &p) const {
    const float hx = p.size.x / 2.0f;
    const float hz = p.size.y / 2.0f;
    const float t = 0.15f;
    const float y = 0.02f;
    const float th = 0.01f;

    DrawCube({ p.center.x, y, p.center.z - hz }, p.size.x + t, th, t, p.color);
    DrawCube({ p.center.x, y, p.center.z + hz }, p.size.x + t, th, t, p.color);
    DrawCube({ p.center.x - hx, y, p.center.z }, t, th, p.size.y + t, p.color);
    DrawCube({ p.center.x + hx, y, p.center.z }, t, th, p.size.y + t, p.color);
}

bool Hall::collides(const BoundingBox &box) const {
    for (const Solid &s : solids_) {
        if (CheckCollisionBoxes(box, s.box)) return true;
    }
    return false;
}

void Hall::draw_floor_grid() const {
    const float hw = width_ / 2.0f;
    const float hl = length_ / 2.0f;
    const float y = 0.01f;
    const Color c = Fade(DARKGRAY, 0.5f);

    for (float x = -hw; x <= hw; x += 2.0f) {
        DrawLine3D({ x, y, -hl }, { x, y, hl }, c);
    }
    for (float z = -hl; z <= hl; z += 2.0f) {
        DrawLine3D({ -hw, y, z }, { hw, y, z }, c);
    }
}

void Hall::draw() const {
    for (const Solid &s : solids_) {
        if (s.visible) {
            draw_solid(s);
        }
    }
    draw_floor_grid();
    draw_pads();
}
