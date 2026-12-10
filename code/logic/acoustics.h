#pragma once

#include "raylib.h"

#include <cstdint>
#include <vector>

class Hall;

namespace acoustics {

constexpr float HALL_BACKGROUND_DB = 75.0f; 
constexpr float SHADOW_DB = 10.0f;          
constexpr float WELCH_DF_HZ = 11.7f;       
constexpr float F_MIN_HZ = 20.0f;
constexpr float F_MAX_HZ = 20000.0f;
constexpr float HF_SPLIT_HZ = 1000.0f;      

constexpr float GAME_TO_ACOUSTIC_DISTANCE = 0.2f;

struct Tone {
    float freq_hz;
    float level_db; 
};

struct Band {
    float lo_hz;
    float hi_hz;
    float level_db;
};

struct Spectrum {
    std::vector<Tone> tones;
    std::vector<Band> bands;
};

float db_to_power(float db);
float power_to_db(float p);

float air_absorption_db_per_m(float hz);

float propagation_loss_db(float acoustic_distance, float hz, bool shadowed);

float band_density_db(const Band &b);

float pink_density_db(float total_db, float hz);

float drone_residual_db(float speed_ratio);
float drone_bpf_hz(float speed_ratio);
float drone_bpf_level_db(int harmonic, float speed_ratio);

bool segment_blocked(const Hall &hall, Vector3 from, Vector3 to);

Color freq_color(float hz, float saturation = 1.0f, float value = 1.0f);

Color glow(Color c, float k);

float hash01(uint32_t a, uint32_t b);

}
