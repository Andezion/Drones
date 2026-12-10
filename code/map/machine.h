#pragma once

#include "logic/acoustics.h"

#include "raylib.h"

#include <cstdint>
#include <vector>

enum class MachineType { Motor, Pump, Fan, Compressor, Conveyor, AirReceiver };
enum class MachineState { Normal, BearingDefect, Imbalance, Cavitation, AirLeak, BladeDamage };
enum class Severity { Weak, Medium, Strong };

struct MachineDef {
    const char *id;
    MachineType type;
    Vector3 position; 
    float yaw_deg;    
    float level_1m;  
    MachineState state;
    Severity severity;
};

const char *machine_type_name(MachineType t);
const char *machine_state_name(MachineState s);

class Machine {
public:
    explicit Machine(const MachineDef &def);

    const MachineDef &def() const {
        return def_;
    }

    const acoustics::Spectrum &spectrum() const {
        return spectrum_;
    }

    float rotation_hz() const;  
    float dominant_hz() const; 

    Vector3 emitter() const;    
    Vector3 fault_point() const;
    std::vector<BoundingBox> colliders() const;

    float pulse_period() const;
    float pulse_tau() const;
    float pulse_amp(int n) const;
    float hf_modulation(float t, uint32_t seed) const;

    Color tone_color() const {
        return tone_color_;
    }

    Color hf_color() const {
        return hf_color_;
    }

    void draw_solid(float t) const;              
    void draw_mask(float t, float inset) const;  
    void draw_wire(Color c, float t) const;     
    void draw_signature(float t, float strength) const; 

private:
    enum class Kind { Box, Cylinder, Sphere };
    enum class Mode { Solid, Mask, Wire };

    struct Part {
        Kind kind;
        Vector3 a; 
        Vector3 b; 
        float r;
        Color color;
        bool shell; 
    };

    struct LocalBox {
        Vector3 center;
        Vector3 size;
    };

    void add_box(Vector3 center, Vector3 size, Color color);
    void add_cyl(Vector3 a, Vector3 b, float r, Color color, bool shell = false);
    void add_sphere(Vector3 c, float r, Color color);

    void build_parts();
    void build_spectrum();
    void build_colors();

    Vector3 to_world(Vector3 local) const;
    void push_transform(float t) const;
    void draw_parts(Mode mode, Color wire, float inset) const;
    void draw_moving(Mode mode, Color wire, float inset, float t) const;

    MachineDef def_;
    std::vector<Part> parts_;
    std::vector<LocalBox> colliders_;
    acoustics::Spectrum spectrum_;
    Vector3 emitter_local_ = { 0.0f, 1.0f, 0.0f };
    Vector3 fault_local_ = { 0.0f, 1.0f, 0.0f };
    Color tone_color_ = WHITE;
    Color hf_color_ = WHITE;
};
