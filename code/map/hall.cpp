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
        draw_solid(s);
    }
    draw_floor_grid();
}
