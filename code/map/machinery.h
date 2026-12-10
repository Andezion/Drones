#pragma once

#include "map/hall.h"
#include "map/machine.h"
#include "map/route.h"

#include <vector>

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

struct FinishDef {
    Vector3 center;
    Vector3 size;

    BoundingBox box() const {
        return {
            { center.x - size.x / 2.0f, center.y - size.y / 2.0f, center.z - size.z / 2.0f },
            { center.x + size.x / 2.0f, center.y + size.y / 2.0f, center.z + size.z / 2.0f },
        };
    }
};

enum class Objective {
    None,    
    Gates,    
    Explore,  
    Inspect,  
};

class Machinery {
public:
    static constexpr int SCENARIO_COUNT = 6;
    static constexpr float EXPLORE_TARGET = 0.95f;

    static void load(Hall &hall, int index);

    static SpawnDef spawn(int index);

    static FinishDef finish(int index);

    static std::vector<Machine> machines(int index);

    static bool sound_vision(int index);

    static Objective objective(int index);

    static std::vector<GateDef> route(int index);
};
