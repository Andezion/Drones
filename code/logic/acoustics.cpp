#include "logic/acoustics.h"

#include "map/hall.h"

#include "raymath.h"

#include <cmath>

namespace acoustics {

float db_to_power(float db) {
    return powf(10.0f, db / 10.0f);
}

float power_to_db(float p) {
    return 10.0f * log10f(fmaxf(p, 1e-12f));
}

float air_absorption_db_per_m(float hz) {
    return 0.005f * powf(hz / 1000.0f, 1.4f);
}

float propagation_loss_db(float acoustic_distance, float hz, bool shadowed) {
    const float r = fmaxf(acoustic_distance, 0.5f);
    return 20.0f * log10f(r) + air_absorption_db_per_m(hz) * r + (shadowed ? SHADOW_DB : 0.0f);
}

float band_density_db(const Band &b) {
    return b.level_db - 10.0f * log10f(fmaxf(b.hi_hz - b.lo_hz, WELCH_DF_HZ) / WELCH_DF_HZ);
}

float pink_density_db(float total_db, float hz) {
    return total_db - 10.0f * log10f(logf(F_MAX_HZ / F_MIN_HZ)) + 10.0f * log10f(WELCH_DF_HZ / hz);
}

float drone_residual_db(float speed_ratio) {
    const float s = Clamp(speed_ratio, 0.0f, 1.0f);
    return 60.0f + 26.0f * powf(s, 1.5f);
}

float drone_bpf_hz(float speed_ratio) {
    const float rpm = 6000.0f * (1.0f + 0.35f * Clamp(speed_ratio, 0.0f, 1.0f));
    return 2.0f * rpm / 60.0f;
}

float drone_bpf_level_db(int harmonic, float speed_ratio) {
    return 80.0f - 3.0f * static_cast<float>(harmonic - 1) + 6.0f * Clamp(speed_ratio, 0.0f, 1.0f);
}

static bool contains(const BoundingBox &b, Vector3 p) {
    const float m = 0.01f;
    return p.x > b.min.x - m && p.x < b.max.x + m &&
           p.y > b.min.y - m && p.y < b.max.y + m &&
           p.z > b.min.z - m && p.z < b.max.z + m;
}

bool segment_blocked(const Hall &hall, Vector3 from, Vector3 to) {
    const float o[3] = { from.x, from.y, from.z };
    const float d[3] = { to.x - from.x, to.y - from.y, to.z - from.z };
    const float len = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (len < 1e-4f) {
        return false;
    }
    const float end = 1.0f - 0.05f / len;

    for (const Solid &s : hall.solids()) {
        if (contains(s.box, from)) {
            continue;
        }
        const float mn[3] = { s.box.min.x, s.box.min.y, s.box.min.z };
        const float mx[3] = { s.box.max.x, s.box.max.y, s.box.max.z };

        float t0 = 0.0f;
        float t1 = 1.0f;
        bool miss = false;
        for (int k = 0; k < 3 && !miss; ++k) {
            if (fabsf(d[k]) < 1e-8f) {
                miss = o[k] < mn[k] || o[k] > mx[k];
                continue;
            }
            float ta = (mn[k] - o[k]) / d[k];
            float tb = (mx[k] - o[k]) / d[k];
            if (ta > tb) {
                const float tmp = ta;
                ta = tb;
                tb = tmp;
            }
            t0 = fmaxf(t0, ta);
            t1 = fminf(t1, tb);
            miss = t0 > t1;
        }
        if (!miss && t0 < end) {
            return true;
        }
    }
    return false;
}

Color freq_color(float hz, float saturation, float value) {
    float hue;
    if (hz < HF_SPLIT_HZ) {
        const float t = Clamp(log10f(fmaxf(hz, F_MIN_HZ) / F_MIN_HZ) / log10f(HF_SPLIT_HZ / F_MIN_HZ), 0.0f, 1.0f);
        hue = 8.0f + 42.0f * t;
    } else {
        const float t = Clamp(log10f(hz / HF_SPLIT_HZ) / log10f(16.0f), 0.0f, 1.0f);
        hue = 195.0f + 95.0f * t;
    }
    return ColorFromHSV(hue, Clamp(saturation, 0.0f, 1.0f), Clamp(value, 0.0f, 1.0f));
}

Color glow(Color c, float k) {
    k = fmaxf(k, 0.0f);
    return {
        static_cast<unsigned char>(fminf(c.r * k, 255.0f)),
        static_cast<unsigned char>(fminf(c.g * k, 255.0f)),
        static_cast<unsigned char>(fminf(c.b * k, 255.0f)),
        255,
    };
}

float hash01(uint32_t a, uint32_t b) {
    uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u + (a << 6) + (a >> 2));
    h ^= h >> 16;
    h *= 0x85EBCA6Bu;
    h ^= h >> 13;
    h *= 0xC2B2AE35u;
    h ^= h >> 16;
    return static_cast<float>(h & 0xFFFFFFu) / static_cast<float>(0x1000000);
}

}
