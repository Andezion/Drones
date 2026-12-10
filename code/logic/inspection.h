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

    bool correct() const {
        return logged && said_fault == (truth != MachineState::Normal);
    }
};


class Inspection {
public:
    static constexpr float READ_RANGE = 7.0f; 
    static constexpr float READ_TIME = 2.0f;   
    static constexpr float MAX_SPEED = 3.0f;   

    void reset(const std::vector<Machine> &machines);

    void update(float dt, const std::vector<Machine> &machines, const Hall &hall, const Ear &ear, const Drone &drone);

    bool active() const {
        return !diag_.empty();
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

    void draw_hud(const std::vector<Machine> &machines, Camera camera, int screen_w, int screen_h) const;

    void draw_modal(const std::vector<Machine> &machines, int screen_w, int screen_h) const;

private:
    void clear_recording();

    std::vector<Diagnosis> diag_;

    int target_ = -1;
    float target_d_ = 0.0f;
    float progress_ = 0.0f;
    bool too_fast_ = false;
    std::array<float, Ear::BINS> acc_ {};
    int frames_ = 0;

    int modal_ = -1;
    float modal_d_ = 0.0f;
    std::array<float, Ear::BINS> measured_ {};
    std::array<float, Ear::BINS> reference_ {};
    uint32_t takes_ = 0;
};

const char *machine_instruction(MachineType t);
