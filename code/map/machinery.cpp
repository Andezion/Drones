#include "map/machinery.h"

#include <vector>

const Color BOX = { 150, 110,  60, 255 };
const Color STEEL = { 110, 115, 125, 255 };
const Color SHELF = {  70,  90, 140, 255 };
const Color DANGER = { 190,  70,  50, 255 };

const std::vector<MachineryDef> SCENARIOS[Machinery::SCENARIO_COUNT] = {
    {
    { -80.0f + 10.0f / 2, 0.0f, -30.0f + 7.0f / 2, 10.0f, 20.0f, 7.0f, BOX },   // → -77.5, 0, -27.5
    }, // level 0 

    {
        { -15.0f, 0.0f, -10.0f, 4.0f, 4.0f, 3.0f, BOX },
        { -15.0f, 0.0f,  -6.0f, 3.0f, 3.0f, 2.0f, BOX },
        {  12.0f, 0.0f,   8.0f, 5.0f, 3.0f, 4.0f, BOX },
        {  20.0f, 0.0f, -12.0f, 4.0f, 6.0f, 2.5f, BOX },
        {  -8.0f, 0.0f,  12.0f, 3.0f, 3.0f, 3.0f, BOX },
    }, // level 1

    {
        { -20.0f, 0.0f, -10.0f, 1.5f, 1.5f, 12.0f, STEEL },
        { -20.0f, 0.0f,  10.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  -7.0f, 0.0f, -10.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  -7.0f, 0.0f,  10.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   7.0f, 0.0f, -10.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {   7.0f, 0.0f,  10.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  20.0f, 0.0f, -10.0f, 1.5f, 1.5f, 12.0f, STEEL },
        {  20.0f, 0.0f,  10.0f, 1.5f, 1.5f, 12.0f, STEEL },
    }, // level 2

    {
        { -12.0f, 0.0f, -12.0f, 30.0f, 2.0f, 6.0f, SHELF },
        { -12.0f, 0.0f,  -6.0f, 30.0f, 2.0f, 6.0f, SHELF },
        {  12.0f, 0.0f,   6.0f, 30.0f, 2.0f, 6.0f, SHELF },
        {  12.0f, 0.0f,  12.0f, 30.0f, 2.0f, 6.0f, SHELF },
    }, // level 3

    {
        { 10.0f, 0.0f, -11.5f, 1.0f, 17.0f, 12.0f, DANGER },
        { 10.0f, 0.0f,  11.5f, 1.0f, 17.0f, 12.0f, DANGER },
        { 10.0f, 0.0f,   0.0f, 1.0f,  6.0f,  3.0f, DANGER },
        { 10.0f, 7.0f,   0.0f, 1.0f,  6.0f,  5.0f, DANGER },
    }, // level 4

    {
        {   0.0f, 8.0f,  -8.0f, 60.0f, 1.0f, 1.0f, STEEL },
        { -18.0f, 0.0f,  10.0f,  4.0f, 4.0f, 3.0f, BOX },
        { -18.0f, 3.0f,  10.0f,  2.0f, 2.0f, 2.0f, BOX },
        {  15.0f, 0.0f,   5.0f,  2.0f, 2.0f, 12.0f, STEEL },
        {  22.0f, 0.0f, -14.0f,  6.0f, 4.0f, 2.0f, DANGER },
    },
};

BoundingBox to_box(const MachineryDef &d) {
    return {
        { d.x - d.w / 2.0f, d.y, d.z - d.l / 2.0f },
        { d.x + d.w / 2.0f, d.y + d.h, d.z + d.l / 2.0f },
    };
}

void Machinery::load(Hall &hall, int index) {
    if (index < 0 || index >= SCENARIO_COUNT) {
        return;
    }

    for (const MachineryDef &d : SCENARIOS[index]) {
        hall.add_obstacle(to_box(d), d.color);
    }
}
