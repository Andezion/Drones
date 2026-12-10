#pragma once

#include "raylib.h"

#include <array>
#include <vector>

class Hall;
class Machine;

class Ear {
public:
    static constexpr int BINS = 72;

    void update(const std::vector<Machine> &machines, const Hall &hall, Vector3 position, float speed_ratio);

    static float bin_hz(int i); 
    static int bin_of(float hz);  

    const std::array<float, BINS> &heard() const {
        return heard_;
    }

    const std::array<float, BINS> &noise() const {
        return noise_;
    }

    const std::array<float, BINS> &self_tones() const {
        return self_tones_;
    }

    float tonal_audibility(size_t i) const {
        return i < tonal_.size() ? tonal_[i] : 0.0f;
    }

    float hf_audibility(size_t i) const {
        return i < hf_.size() ? hf_[i] : 0.0f;
    }

    float residual_db() const {
        return residual_db_;
    }

    float peak_hz() const {
        return peak_hz_;
    }

    float peak_snr_db() const {
        return peak_snr_db_;
    }

private:
    std::array<float, BINS> heard_ {};
    std::array<float, BINS> noise_ {};
    std::array<float, BINS> self_tones_ {};
    std::vector<float> tonal_;
    std::vector<float> hf_;
    float residual_db_ = 0.0f;
    float peak_hz_ = 0.0f;
    float peak_snr_db_ = 0.0f;
};
