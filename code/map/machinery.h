#pragma once

#include "map/hall.h"

struct MachineryDef {
    float x, y, z;  
    float w, l, h;  
    Color color;
};

struct SpawnDef {
    Vector3 position;
    float yaw;       
    float pad_size;  
};

class Machinery {
public:
    static constexpr int SCENARIO_COUNT = 6;

    static void load(Hall &hall, int index);

    static SpawnDef spawn(int index);
};
