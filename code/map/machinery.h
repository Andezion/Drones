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
    float size;         
    float touchdown_y;  

    bool over(Vector3 p) const {
        return p.x >= center.x - size / 2.0f && p.x <= center.x + size / 2.0f &&
               p.z >= center.z - size / 2.0f && p.z <= center.z + size / 2.0f;
    }

    Vector3 touchdown() const {
        return { center.x, touchdown_y, center.z };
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

    static bool multipoint(int index);

    static std::vector<GateDef> route(int index);
};
