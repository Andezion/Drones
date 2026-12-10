#include "light/sound_vision.h"

#include "drone/drone.h"
#include "logic/acoustics.h"
#include "logic/ear.h"
#include "map/hall.h"
#include "map/machine.h"

#include "raymath.h"

#include <algorithm>
#include <cmath>

using namespace acoustics;

namespace {

constexpr float GRID_STEP = 2.0f;     
constexpr float SEGMENT_LEN = 1.0f;    
constexpr float MEMORY_DECAY = 0.06f; 
constexpr float KNOWN_FLOOR = 0.05f;   
constexpr float HF_FADE_M = 20.0f;    

const Vector3 FLOOR_TINT = { 0.38f, 0.30f, 1.00f };    
const Vector3 WALL_TINT = { 0.15f, 0.78f, 0.90f };     
const Vector3 OBSTACLE_TINT = { 0.80f, 0.85f, 1.00f }; 
const Vector3 DANGER_TINT = { 1.00f, 0.22f, 0.40f };   
const Vector3 PING_COLOR = { 0.75f, 0.95f, 1.00f };   
const Color RANGE_COLOR = { 140, 230, 255, 255 };

Vector3 to_vec(Color c) {
    return { c.r / 255.0f, c.g / 255.0f, c.b / 255.0f };
}

Color to_color(Vector3 v) {
    return {
        static_cast<unsigned char>(Clamp(v.x, 0.0f, 1.0f) * 255.0f),
        static_cast<unsigned char>(Clamp(v.y, 0.0f, 1.0f) * 255.0f),
        static_cast<unsigned char>(Clamp(v.z, 0.0f, 1.0f) * 255.0f),
        255,
    };
}

float wave(const Machine &m, float age) {
    const float period = m.pulse_period();
    const float n = floorf(age / period);
    const float ph = age - n * period;
    return m.pulse_amp(static_cast<int>(n)) * expf(-ph / m.pulse_tau());
}

Vector3 midpoint(Vector3 a, Vector3 b) {
    return Vector3Scale(Vector3Add(a, b), 0.5f);
}

} 

void SoundVision::add_line(Vector3 a, Vector3 b) {
    const float len = Vector3Distance(a, b);
    const int pieces = std::max(1, static_cast<int>(ceilf(len / SEGMENT_LEN)));
    for (int i = 0; i < pieces; ++i) {
        segments_.push_back({
            Vector3Lerp(a, b, static_cast<float>(i) / pieces),
            Vector3Lerp(a, b, static_cast<float>(i + 1) / pieces),
        });
    }
}

Vector3 SoundVision::surface_tint(const Solid &s, int index) {
    if (index < 2) {
        return FLOOR_TINT;
    }
    if (index < 6) {
        return WALL_TINT;
    }
    if (s.color.r > 150 && s.color.g < 100 && s.color.b < 100) {
        return DANGER_TINT;
    }
    return OBSTACLE_TINT;
}

void SoundVision::add_face(const BoundingBox &box, int k, bool positive, const BoundingBox &interior) {
    const float mn[3] = { box.min.x, box.min.y, box.min.z };
    const float mx[3] = { box.max.x, box.max.y, box.max.z };
    const float imn[3] = { interior.min.x, interior.min.y, interior.min.z };
    const float imx[3] = { interior.max.x, interior.max.y, interior.max.z };
    const float eps = 1e-3f;

    const float v = positive ? mx[k] : mn[k];
    if ((positive && v >= imx[k] - eps) || (!positive && v <= imn[k] + eps)) {
        return;
    }
    if (v < imn[k] - eps || v > imx[k] + eps) {
        return;
    }

    const int u = (k + 1) % 3;
    const int w = (k + 2) % 3;
    const float u0 = fmaxf(mn[u], imn[u]);
    const float u1 = fminf(mx[u], imx[u]);
    const float w0 = fmaxf(mn[w], imn[w]);
    const float w1 = fminf(mx[w], imx[w]);
    if (u1 - u0 < eps || w1 - w0 < eps) {
        return;
    }

    auto point = [&](float pu, float pw) {
        float p[3];
        p[k] = v;
        p[u] = pu;
        p[w] = pw;
        return Vector3 { p[0], p[1], p[2] };
    };
    auto grid = [](float lo, float hi) {
        std::vector<float> out = { lo };
        for (float x = ceilf(lo / GRID_STEP) * GRID_STEP; x < hi; x += GRID_STEP) {
            if (x - lo > 0.05f && hi - x > 0.05f) {
                out.push_back(x);
            }
        }
        out.push_back(hi);
        return out;
    };

    for (float pw : grid(w0, w1)) {
        add_line(point(u0, pw), point(u1, pw));
    }
    for (float pu : grid(u0, u1)) {
        add_line(point(pu, w0), point(pu, w1));
    }
}

void SoundVision::build(const Hall &hall, const std::vector<Machine> &machines) {
    segments_.clear();
    tint_.clear();
    pings_.clear();
    range_hits_.clear();
    last_ping_ = -100.0f;

    const BoundingBox interior = {
        { -hall.width() / 2.0f, 0.0f, -hall.length() / 2.0f },
        { hall.width() / 2.0f, hall.height(), hall.length() / 2.0f },
    };
    const std::vector<Solid> &solids = hall.solids();
    for (size_t si = 0; si < solids.size(); ++si) {
        const Solid &s = solids[si];
        if (!s.visible) {
            continue;
        }
        for (int k = 0; k < 3; ++k) {
            add_face(s.box, k, true, interior);
            add_face(s.box, k, false, interior);
        }
        tint_.resize(segments_.size(), surface_tint(s, static_cast<int>(si)));
    }

    const size_t n = segments_.size();
    memory_.assign(n, 0.0f);
    known_.assign(n, 0);
    accum_.assign(n, { 0.0f, 0.0f, 0.0f });
    colors_.assign(n, BLACK);

    machine_body_.assign(machines.size(), 0.0f);
    machine_hf_.assign(machines.size(), 0.0f);
    machine_memory_.assign(machines.size(), 0.0f);
    machine_colors_.assign(machines.size(), BLACK);

    machine_hits_.assign(machines.size(), {});
    for (size_t mi = 0; mi < machines.size(); ++mi) {
        const Vector3 e = machines[mi].emitter();
        for (size_t i = 0; i < n; ++i) {
            const Vector3 mid = midpoint(segments_[i].a, segments_[i].b);
            const float d = Vector3Distance(mid, e);
            const float dac = fmaxf(d * GAME_TO_ACOUSTIC_DISTANCE, 1.0f);
            float g = 1.0f - 20.0f * log10f(dac) / 28.0f; 
            if (g < 0.02f) {
                continue;
            }
            if (segment_blocked(hall, e, mid)) {
                g -= 0.45f; 
            }
            if (g < 0.02f) {
                continue;
            }
            machine_hits_[mi].push_back({ static_cast<int>(i), d, g, g * expf(-d / HF_FADE_M) });
        }
    }
}

bool SoundVision::ping(Vector3 origin, float time, const Hall &hall) {
    if (time - last_ping_ < PING_COOLDOWN) {
        return false;
    }
    last_ping_ = time;

    Ping p;
    p.origin = origin;
    p.t0 = time;
    for (size_t i = 0; i < segments_.size(); ++i) {
        const Vector3 mid = midpoint(segments_[i].a, segments_[i].b);
        const float d = Vector3Distance(mid, origin);
        if (d > PING_RANGE) {
            continue;
        }
        if (segment_blocked(hall, origin, mid)) {
            continue;
        }
        const float g = 1.0f - d / PING_RANGE;
        p.hits.push_back({ static_cast<int>(i), d, g, g });
    }
    pings_.push_back(std::move(p));
    return true;
}

float SoundVision::ping_ready(float time) const {
    return Clamp((time - last_ping_) / PING_COOLDOWN, 0.0f, 1.0f);
}

float SoundVision::revealed_share() const {
    if (known_.empty()) {
        return 0.0f;
    }
    size_t k = 0;
    for (uint8_t v : known_) {
        k += v;
    }
    return static_cast<float>(k) / static_cast<float>(known_.size());
}

void SoundVision::update(float dt, float time, const Ear &ear, const std::vector<Machine> &machines,
                         const Drone &drone, const Hall &hall) {
    ++frame_;
    const size_t n = segments_.size();
    if (machine_hits_.size() != machines.size()) {
        return;
    }

    for (size_t i = 0; i < n; ++i) {
        memory_[i] = fmaxf(memory_[i] - dt * MEMORY_DECAY, known_[i] ? KNOWN_FLOOR : 0.0f);
        accum_[i] = { 0.0f, 0.0f, 0.0f };
    }

    noise_ = Clamp((ear.residual_db() - 64.0f) / 20.0f, 0.0f, 1.0f);

    const float t_wave = time + 1000.0f;
    for (size_t mi = 0; mi < machines.size(); ++mi) {
        const Machine &m = machines[mi];
        const float a = ear.tonal_audibility(mi);
        const float h = ear.hf_audibility(mi);
        const uint32_t seed = static_cast<uint32_t>(mi) * 97u + 5u;

        machine_body_[mi] = a * (0.35f + 0.65f * fminf(wave(m, t_wave), 1.5f));
        machine_hf_[mi] = h;
        if (a > 0.25f || h > 0.25f) {
            machine_memory_[mi] = fmaxf(machine_memory_[mi], 0.5f);
        }
        machine_memory_[mi] = fmaxf(machine_memory_[mi] - dt * MEMORY_DECAY, machine_memory_[mi] > 0.0f ? 0.12f : 0.0f);

        const Vector3 body = Vector3Add(
            Vector3Scale(to_vec(m.tone_color()), machine_body_[mi] + 0.5f * machine_memory_[mi]),
            Vector3Scale(to_vec(m.hf_color()), h * m.hf_modulation(time, seed)));
        machine_colors_[mi] = to_color(body);

        if (a < 0.005f && h < 0.005f) {
            continue;
        }
        const Vector3 tc = to_vec(m.tone_color());
        const Vector3 hc = to_vec(m.hf_color());
        for (const Hit &hit : machine_hits_[mi]) {
            const float v = a * hit.g * (0.1f + 0.9f * wave(m, t_wave - hit.d / WAVE_SPEED));
            float hv = 0.0f;
            if (h > 0.005f) {
                hv = h * hit.g_hf * m.hf_modulation(time, static_cast<uint32_t>(hit.seg) * 2654435761u + seed);
            }
            Vector3 &acc = accum_[hit.seg];
            acc = Vector3Add(acc, Vector3Add(Vector3Scale(tc, v), Vector3Scale(hc, hv)));
            memory_[hit.seg] = fmaxf(memory_[hit.seg], fminf(0.45f, 0.5f * (v + hv)));
        }
    }

    for (Ping &p : pings_) {
        const float age0 = time - p.t0;
        for (const Hit &hit : p.hits) {
            const float age = age0 - hit.d / PING_SPEED;
            if (age < 0.0f) {
                continue;
            }
            const float flash = 1.4f * hit.g * expf(-age / 0.2f);
            accum_[hit.seg] = Vector3Add(accum_[hit.seg], Vector3Scale(PING_COLOR, flash));
            memory_[hit.seg] = fmaxf(memory_[hit.seg], 0.15f + 0.4f * hit.g);
        }
        for (size_t mi = 0; mi < machines.size(); ++mi) {
            const float d = Vector3Distance(machines[mi].emitter(), p.origin);
            if (d < PING_RANGE && age0 >= d / PING_SPEED) {
                machine_memory_[mi] = fmaxf(machine_memory_[mi], 0.3f + 0.5f * (1.0f - d / PING_RANGE));
            }
        }
    }
    pings_.erase(std::remove_if(pings_.begin(), pings_.end(),
                                [time](const Ping &p) { return time - p.t0 > PING_RANGE / PING_SPEED + 1.5f; }),
                 pings_.end());

    for (size_t i = 0; i < n; ++i) {
        if (memory_[i] > 0.15f) {
            known_[i] = 1;
        }
        Vector3 c = Vector3Add(accum_[i], Vector3Scale(tint_[i], memory_[i]));
        if (known_[i] && noise_ > 0.0f) {
            c = Vector3Add(c, Vector3Scale(tint_[i], 0.3f * noise_ * hash01(static_cast<uint32_t>(i), frame_)));
        }
        colors_[i] = to_color(c);
    }

    range_hits_.clear();
    range_ahead_ = RANGEFINDER_RANGE;
    const Vector3 pos = drone.position();
    const Vector3 f = drone.forward();
    const Vector3 r = drone.right();
    const Vector3 u = drone.up();
    const float cone = 12.0f * DEG2RAD;
    for (int k = -1; k < 8; ++k) {
        Vector3 dir = f;
        if (k >= 0) {
            const float a = k * 2.0f * PI / 8.0f;
            const Vector3 side = Vector3Add(Vector3Scale(r, cosf(a)), Vector3Scale(u, sinf(a)));
            dir = Vector3Normalize(Vector3Add(Vector3Scale(f, cosf(cone)), Vector3Scale(side, sinf(cone))));
        }
        float best = RANGEFINDER_RANGE;
        const Ray ray = { pos, dir };
        for (const Solid &s : hall.solids()) {
            const RayCollision hit = GetRayCollisionBox(ray, s.box);
            if (hit.hit && hit.distance > 0.0f && hit.distance < best) {
                best = hit.distance;
            }
        }
        if (best < RANGEFINDER_RANGE) {
            range_hits_.push_back({ Vector3Add(pos, Vector3Scale(dir, best)), best });
            range_ahead_ = fminf(range_ahead_, best);
        }
    }
}

void SoundVision::draw(const Hall &hall, const std::vector<Machine> &machines, float time) const {
    const float inset = 0.08f;
    for (const Solid &s : hall.solids()) {
        if (!s.visible) {
            continue;
        }
        const Vector3 size = {
            fmaxf(s.box.max.x - s.box.min.x - 2.0f * inset, 0.01f),
            fmaxf(s.box.max.y - s.box.min.y - 2.0f * inset, 0.01f),
            fmaxf(s.box.max.z - s.box.min.z - 2.0f * inset, 0.01f),
        };
        DrawCubeV(midpoint(s.box.min, s.box.max), size, BLACK);
    }
    for (const Machine &m : machines) {
        m.draw_mask(time, 0.05f);
    }

    BeginBlendMode(BLEND_ADDITIVE);

    for (size_t i = 0; i < segments_.size(); ++i) {
        const Color c = colors_[i];
        if (c.r + c.g + c.b < 6) {
            continue;
        }
        DrawLine3D(segments_[i].a, segments_[i].b, c);
    }

    for (size_t mi = 0; mi < machines.size() && mi < machine_colors_.size(); ++mi) {
        const Color c = machine_colors_[mi];
        if (c.r + c.g + c.b >= 6) {
            machines[mi].draw_wire(c, time);
        }
        machines[mi].draw_signature(time, machine_hf_[mi]);
    }

    for (const RangeHit &h : range_hits_) {
        const Vector3 p = h.p;
        const Color c = glow(RANGE_COLOR, 0.3f + 0.7f * (1.0f - h.d / RANGEFINDER_RANGE));
        const float s = 0.15f;
        DrawLine3D({ p.x - s, p.y, p.z }, { p.x + s, p.y, p.z }, c);
        DrawLine3D({ p.x, p.y - s, p.z }, { p.x, p.y + s, p.z }, c);
        DrawLine3D({ p.x, p.y, p.z - s }, { p.x, p.y, p.z + s }, c);
    }

    EndBlendMode();
}
