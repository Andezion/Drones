#pragma once

#include "raylib.h"

#include <string>
#include <vector>

class Drone;
class Hall;
class Machine;

class Audio {
public:
    static constexpr float LOUDEST_MACHINE_DB = 92.0f;  
    void init();
    void unload();

    void set_machines(const std::vector<Machine> &machines);

    void update(const Drone &drone, const std::vector<Machine> &machines, const Hall &hall, bool playing);

    void checkpoint();

    float master = 1.0f;
    float drone_min_volume = 0.15f;  
    float drone_max_volume = 1.0f;  
    float machine_volume = 0.8f;

private:
    struct Emitter {
        size_t machine;  
        Music music;
    };

    std::string path(const char *file) const;
    void clear_machines();

    bool ready_ = false;
    std::string dir_;
    Music drone_ = {};
    Sound ok_ = {};
    std::vector<std::string> machine_files_;
    std::vector<Emitter> emitters_;
};
