#include "map/route.h"

#include "drone/drone.h"

#include "raymath.h"
#include "rlgl.h"

#include <algorithm>
#include <cmath>

namespace {

const Color NEXT_COLOR = { 80, 230, 255, 255 };
const Color AHEAD_COLOR = { 170, 190, 255, 255 };
const Color DONE_COLOR = { 90, 220, 120, 255 };
const Color TRAIL_COLOR = { 255, 120, 210, 255 };

constexpr float BAR = 0.09f;        
constexpr float CHEVRON_STEP = 1.6f;  
constexpr float CHEVRON_SPEED = 3.0f; 

Vector3 flat(Vector3 v) {
    v.y = 0.0f;
    const float len = Vector3Length(v);
    return len > 1e-4f ? Vector3Scale(v, 1.0f / len) : Vector3 { 1.0f, 0.0f, 0.0f };
}

void draw_frame(const GateDef &g, Vector3 dir, Color c, float scale) {
    const float h = g.size * 0.5f * scale;
    rlPushMatrix();
    rlTranslatef(g.center.x, g.center.y, g.center.z);
    rlRotatef(atan2f(dir.x, dir.z) * RAD2DEG, 0.0f, 1.0f, 0.0f);
    DrawCubeV({ 0.0f, h, 0.0f }, { 2.0f * h + BAR, BAR, BAR }, c);
    DrawCubeV({ 0.0f, -h, 0.0f }, { 2.0f * h + BAR, BAR, BAR }, c);
    DrawCubeV({ -h, 0.0f, 0.0f }, { BAR, 2.0f * h, BAR }, c);
    DrawCubeV({ h, 0.0f, 0.0f }, { BAR, 2.0f * h, BAR }, c);
    
    const float t = 0.35f * h;
    DrawCubeV({ -h + t / 2.0f, h - BAR * 1.5f, 0.0f }, { t, BAR, BAR }, c);
    DrawCubeV({ h - t / 2.0f, -h + BAR * 1.5f, 0.0f }, { t, BAR, BAR }, c);
    rlPopMatrix();
}

void draw_chevron(Vector3 p, Vector3 dir, float s, Color c) {
    const Vector3 side = { -dir.z, 0.0f, dir.x };
    const Vector3 back = Vector3Scale(dir, -s);
    const Vector3 l = Vector3Add(Vector3Add(p, back), Vector3Scale(side, s));
    const Vector3 r = Vector3Add(Vector3Add(p, back), Vector3Scale(side, -s));
    DrawCylinderEx(l, p, 0.035f, 0.035f, 4, c);
    DrawCylinderEx(r, p, 0.035f, 0.035f, 4, c);
}

} 

void Route::reset(const std::vector<GateDef> &gates, Vector3 finish) {
    gates_ = gates;
    passed_.assign(gates_.size(), 0);
    finish_ = finish;
    next_ = 0;
    passed_count_ = 0;
}

Vector3 Route::direction(int i) const {
    const int n = static_cast<int>(gates_.size());
    const Vector3 next = i + 1 < n ? gates_[i + 1].center : finish_;
    const Vector3 prev = i > 0 ? gates_[i - 1].center : gates_[i].center;
    return flat(Vector3Subtract(next, prev));
}

void Route::update(const Drone &drone) {
    const Vector3 p = drone.position();
    const Vector3 heading = flat(drone.forward());
    const int n = static_cast<int>(gates_.size());

    for (int i = 0; i < n; ++i) {
        if (passed_[i]) {
            continue;
        }
        const GateDef &g = gates_[i];
        const Vector3 d = direction(i);
        if (Vector3DotProduct(heading, d) < 0.2f) {
            continue;
        }
        const Vector3 rel = Vector3Subtract(p, g.center);
        const float along = Vector3DotProduct(rel, d);
        const float lateral = Vector3Length(Vector3Subtract(rel, Vector3Scale(d, along)));
        if (fabsf(along) > 1.0f || lateral > g.size * 0.6f) {
            continue;
        }

        passed_[i] = 1;
        ++passed_count_;

        next_ = n;
        for (int k = i + 1; k < n; ++k) {
            if (!passed_[k]) {
                next_ = k;
                break;
            }
        }
        if (next_ == n) {
            for (int k = 0; k < n; ++k) {
                if (!passed_[k]) {
                    next_ = k;
                    break;
                }
            }
        }
        break;
    }
}

void Route::draw(float time) const {
    const int n = static_cast<int>(gates_.size());
    if (n == 0) {
        return;
    }

    for (int i = 0; i < n; ++i) {
        const Vector3 dir = direction(i);
        if (passed_[i]) {
            draw_frame(gates_[i], dir, Fade(DONE_COLOR, 0.35f), 0.9f);
        } else if (i == next_) {
            const float k = 0.75f + 0.25f * sinf(time * 5.0f);
            draw_frame(gates_[i], dir, Fade(NEXT_COLOR, k), 1.0f + 0.04f * sinf(time * 5.0f));
            
            const Vector3 base = Vector3Subtract(gates_[i].center, Vector3Scale(dir, 0.4f));
            const Vector3 tip = Vector3Add(gates_[i].center, Vector3Scale(dir, 0.4f));
            DrawCylinderEx(base, tip, 0.28f, 0.0f, 10, Fade(NEXT_COLOR, k));
        } else {
            const float k = i == next_ + 1 ? 0.7f : 0.35f;
            draw_frame(gates_[i], dir, Fade(AHEAD_COLOR, k), 1.0f);
        }
    }

    std::vector<Vector3> pts;
    for (const GateDef &g : gates_) {
        pts.push_back(g.center);
    }
    pts.push_back(finish_);

    const int first = std::max(next_ - 1, 0);
    const int last = std::min(next_ + 2, static_cast<int>(pts.size()) - 1);
    const float shift = fmodf(time * CHEVRON_SPEED, CHEVRON_STEP);
    for (int k = first; k < last; ++k) {
        const Vector3 a = pts[k];
        const Vector3 b = pts[k + 1];
        const float len = Vector3Distance(a, b);
        if (len < 0.5f) {
            continue;
        }
        const Vector3 dir = Vector3Scale(Vector3Subtract(b, a), 1.0f / len);
        const Vector3 fdir = flat(dir);
        const float fade = k < next_ ? 0.5f : (k == next_ ? 1.0f : 0.45f);
        for (float s = shift + 0.8f; s < len - 0.8f; s += CHEVRON_STEP) {
            const Vector3 p = Vector3Add(a, Vector3Scale(dir, s));
            const float edge = fminf(fminf(s, len - s) / 2.0f, 1.0f); 
            draw_chevron(p, fdir, 0.22f, Fade(TRAIL_COLOR, fade * edge));
        }
    }
}
