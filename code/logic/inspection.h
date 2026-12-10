#pragma once

#include "logic/ear.h"
#include "map/machine.h"

#include "raylib.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

class Drone;
class Hall;

struct Diagnosis {
    std::string id;
    MachineType type;
    MachineState truth;
    bool logged = false;
    bool said_fault = false;
    int level = 0;          
    int points = 1;         
    float mean_dev = 0.0f;  

    bool correct() const {
        return logged && said_fault == (truth != MachineState::Normal);
    }
};


class Inspection {
public:
    static constexpr float READ_RANGE = 7.0f;
    static constexpr float READ_TIME = 2.0f;
    static constexpr float MAX_SPEED = 3.0f;

    static constexpr int PROBES = 5;
    static constexpr float PROBE_STANDOFF = 2.0f;  
    static constexpr float PROBE_RANGE = 1.3f;     
    static constexpr float PROBE_TIME = 1.2f;     

    void reset(const std::vector<Machine> &machines, int level = 0, bool multipoint = false);

    void update(float dt, const std::vector<Machine> &machines, const Hall &hall, const Ear &ear, const Drone &drone);

    bool active() const {
        return !diag_.empty();
    }

    bool multipoint() const {
        return multipoint_;
    }

    bool modal() const {
        return modal_ >= 0;
    }

    int logged() const;

    int total() const {
        return static_cast<int>(diag_.size());
    }

    bool all_logged() const {
        return active() && logged() == total();
    }

    const std::vector<Diagnosis> &diagnoses() const {
        return diag_;
    }

    void draw_points(float time) const;

    void draw_hud(const std::vector<Machine> &machines, Camera camera, int screen_w, int screen_h) const;

    void draw_modal(const std::vector<Machine> &machines, int screen_w, int screen_h) const;

private:
    using Bins = std::array<float, Ear::BINS>;

    struct Probe {
        Vector3 pos = { 0.0f, 0.0f, 0.0f };
        bool done = false;
        float dev = 0.0f;  
        Bins measured {};
        Bins reference {};
    };
    using ProbeSet = std::array<Probe, PROBES>;

    void clear_recording();
    void update_single(float dt, const std::vector<Machine> &machines, const Hall &hall, const Ear &ear,
                       const Drone &drone);
    void update_multi(float dt, const std::vector<Machine> &machines, const Hall &hall, const Ear &ear,
                      const Drone &drone);
    void take_measurement(Bins &out);
    int probes_done(int machine) const;

    std::vector<Diagnosis> diag_;
    bool multipoint_ = false;
    std::vector<ProbeSet> probes_;

    int target_ = -1;
    int probe_ = -1;      
    float target_d_ = 0.0f;
    int near_ = -1;       
    float progress_ = 0.0f;
    bool too_fast_ = false;
    Bins acc_ {};
    int frames_ = 0;

    int modal_ = -1;
    float modal_d_ = 0.0f;
    Bins measured_ {};
    Bins reference_ {};
    std::array<float, PROBES> modal_dev_ {};
    uint32_t takes_ = 0;
};

const char *machine_instruction(MachineType t);
const char *probe_name(int k);
