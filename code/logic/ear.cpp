#include "logic/ear.h"

#include "logic/acoustics.h"
#include "map/hall.h"
#include "map/machine.h"

#include "raymath.h"

#include <cmath>

using namespace acoustics;

namespace {
constexpr float AUDIBILITY_RANGE_DB = 15.0f; 
}

float Ear::bin_hz(int i) {
    return F_MIN_HZ * powf(F_MAX_HZ / F_MIN_HZ, (i + 0.5f) / BINS);
}

int Ear::bin_of(float hz) {
    if (hz < F_MIN_HZ || hz >= F_MAX_HZ) {
        return -1;
    }
    const int i = static_cast<int>(BINS * logf(hz / F_MIN_HZ) / logf(F_MAX_HZ / F_MIN_HZ));
    return i < 0 ? -1 : (i >= BINS ? BINS - 1 : i);
}

void Ear::update(const std::vector<Machine> &machines, const Hall &hall, Vector3 position, float speed_ratio) {
    residual_db_ = drone_residual_db(speed_ratio);

    std::array<float, BINS> heard_p {};
    for (int b = 0; b < BINS; ++b) {
        const float f = bin_hz(b);
        noise_[b] = power_to_db(db_to_power(pink_density_db(HALL_BACKGROUND_DB, f)) +
                                db_to_power(pink_density_db(residual_db_, f)));
        heard_p[b] = db_to_power(noise_[b]);
        self_tones_[b] = -100.0f;
    }

    tonal_.assign(machines.size(), 0.0f);
    hf_.assign(machines.size(), 0.0f);

    for (size_t i = 0; i < machines.size(); ++i) {
        const Machine &m = machines[i];
        const Vector3 e = m.emitter();
        const float d = Vector3Distance(e, position) * GAME_TO_ACOUSTIC_DISTANCE;
        const bool shadow = segment_blocked(hall, e, position);

        std::array<float, BINS> p {};
        for (const Tone &t : m.spectrum().tones) {
            const int b = bin_of(t.freq_hz);
            if (b >= 0) {
                p[b] += db_to_power(t.level_db - propagation_loss_db(d, t.freq_hz, shadow));
            }
        }
        for (const Band &band : m.spectrum().bands) {
            const float density = band_density_db(band);
            for (int b = 0; b < BINS; ++b) {
                const float f = bin_hz(b);
                if (f >= band.lo_hz && f <= band.hi_hz) {
                    p[b] += db_to_power(density - propagation_loss_db(d, f, shadow));
                }
            }
        }

        float best_tonal = -100.0f;
        float best_hf = -100.0f;
        for (int b = 0; b < BINS; ++b) {
            if (p[b] <= 0.0f) {
                continue;
            }
            const float snr = power_to_db(p[b]) - noise_[b];
            if (bin_hz(b) < HF_SPLIT_HZ) {
                best_tonal = fmaxf(best_tonal, snr);
            } else {
                best_hf = fmaxf(best_hf, snr);
            }
            heard_p[b] += p[b];
        }
        tonal_[i] = Clamp(best_tonal / AUDIBILITY_RANGE_DB, 0.0f, 1.0f);
        hf_[i] = Clamp(best_hf / AUDIBILITY_RANGE_DB, 0.0f, 1.0f);
    }

    peak_snr_db_ = -100.0f;
    for (int b = 0; b < BINS; ++b) {
        heard_[b] = power_to_db(heard_p[b]);
        const float snr = heard_[b] - noise_[b];
        if (snr > peak_snr_db_) {
            peak_snr_db_ = snr;
            peak_hz_ = bin_hz(b);
        }
    }

    const float bpf = drone_bpf_hz(speed_ratio);
    for (int k = 1; k <= 10; ++k) {
        const int b = bin_of(k * bpf);
        if (b >= 0) {
            self_tones_[b] = fmaxf(self_tones_[b], drone_bpf_level_db(k, speed_ratio));
        }
    }
}
