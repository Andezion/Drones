#pragma once

#include "raylib.h"

#include <cstdint>
#include <vector>

class Drone;
class Ear;
class Hall;
class Machine;
struct Solid;

class SoundVision {
public:
    static constexpr float WAVE_SPEED = 28.0f;        
    static constexpr float PING_SPEED = 60.0f;
    static constexpr float PING_RANGE = 35.0f;
    static constexpr float PING_COOLDOWN = 0.8f;
    static constexpr float RANGEFINDER_RANGE = 15.0f; 

    void build(const Hall &hall, const std::vector<Machine> &machines);

    bool ping(Vector3 origin, float time, const Hall &hall);

    void update(float dt, float time, const Ear &ear, const std::vector<Machine> &machines,
                const Drone &drone, const Hall &hall);

    void draw(const Hall &hall, const std::vector<Machine> &machines, float time) const;

    float range_ahead() const {
        return range_ahead_;
    }

    float ping_ready(float time) const;

    float revealed_share() const;

private:
    struct Segment {
        Vector3 a;
        Vector3 b;
    };

    struct Hit {
        int seg;
        float d;    
        float g;    
        float g_hf;
    };

    struct Ping {
        Vector3 origin;
        float t0;
        std::vector<Hit> hits;
        std::vector<float> machine_d;
    };

    void add_face(const BoundingBox &box, int axis, bool positive, const BoundingBox &interior);
    void add_line(Vector3 a, Vector3 b);

    static Vector3 surface_tint(const Solid &s, int index);

    std::vector<Segment> segments_;
    std::vector<Vector3> tint_; 
    std::vector<std::vector<Hit>> machine_hits_;
    std::vector<Ping> pings_;

    std::vector<float> memory_;
    std::vector<uint8_t> known_;
    std::vector<Vector3> accum_;
    std::vector<Color> colors_;

    std::vector<float> machine_body_;
    std::vector<float> machine_hf_;
    std::vector<float> machine_memory_;
    std::vector<Color> machine_colors_;

    struct RangeHit {
        Vector3 p;
        float d;
    };

    std::vector<RangeHit> range_hits_;
    float range_ahead_ = 0.0f;
    float last_ping_ = -100.0f;
    float noise_ = 0.0f;
    uint32_t frame_ = 0;
};
