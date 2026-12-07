#pragma once

#include "map/hall.h"

struct MachineryDef {
    float x, z, y;
    float w, l, h;
    Color color;
};

class Machinery {
public:
    static constexpr int SCENARIO_COUNT = 6;

    static void load(Hall &hall, int index);
};
