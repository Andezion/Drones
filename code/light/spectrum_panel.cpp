#include "light/spectrum_panel.h"

#include "logic/acoustics.h"
#include "logic/ear.h"

#include "raymath.h"

#include <cmath>
#include <cstring>

using namespace acoustics;

namespace {
constexpr float DB_LOW = 20.0f;
constexpr float DB_HIGH = 85.0f;

float db_to_unit(float db) {
    return Clamp((db - DB_LOW) / (DB_HIGH - DB_LOW), 0.0f, 1.0f);
}

int freq_to_x(float hz, int x, int w) {
    return x + static_cast<int>(w * logf(hz / F_MIN_HZ) / logf(F_MAX_HZ / F_MIN_HZ));
}
} 

void SpectrumPanel::init() {
    pixels_.assign(Ear::BINS * HISTORY, BLACK);
    Image img = {};
    img.data = pixels_.data();
    img.width = Ear::BINS;
    img.height = HISTORY;
    img.mipmaps = 1;
    img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    texture_ = LoadTextureFromImage(img);
    SetTextureFilter(texture_, TEXTURE_FILTER_BILINEAR);
    ready_ = true;
}

void SpectrumPanel::unload() {
    if (ready_) {
        UnloadTexture(texture_);
        ready_ = false;
    }
}

void SpectrumPanel::push(const Ear &ear) {
    if (!ready_) {
        return;
    }
    std::memmove(pixels_.data() + Ear::BINS, pixels_.data(), sizeof(Color) * Ear::BINS * (HISTORY - 1));
    for (int b = 0; b < Ear::BINS; ++b) {
        const float snr = ear.heard()[b] - ear.noise()[b];
        const float v = Clamp(0.12f + snr / 18.0f, 0.0f, 1.0f);
        pixels_[b] = freq_color(Ear::bin_hz(b), 0.8f, v);
    }
    UpdateTexture(texture_, pixels_.data());
}

void SpectrumPanel::draw(const Ear &ear, int x, int y, int w, int h) const {
    DrawRectangle(x - 8, y - 26, w + 16, h + 52, Fade(BLACK, 0.75f));
    const Color accent = { 150, 130, 255, 255 };
    DrawRectangleLines(x - 8, y - 26, w + 16, h + 52, Fade(accent, 0.5f));
    DrawText("MICROPHONE  -  spectrogram / spectrum", x, y - 20, 10, accent);

    const int wf_h = h / 2;
    if (ready_) {
        DrawTexturePro(texture_, { 0.0f, 0.0f, static_cast<float>(Ear::BINS), static_cast<float>(HISTORY) },
                       { static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(wf_h) },
                       { 0.0f, 0.0f }, 0.0f, WHITE);
    }

    const int sy = y + wf_h + 6;
    const int sh = h - wf_h - 6;
    DrawRectangleLines(x, sy, w, sh, Fade(GRAY, 0.4f));
    const float bw = static_cast<float>(w) / Ear::BINS;
    for (int b = 0; b < Ear::BINS; ++b) {
        const float f = Ear::bin_hz(b);
        const int bx = x + static_cast<int>(b * bw);
        const int heard = static_cast<int>(sh * db_to_unit(ear.heard()[b]));
        const int noise = static_cast<int>(sh * db_to_unit(ear.noise()[b]));
        DrawRectangle(bx, sy + sh - heard, static_cast<int>(bw) - 1, heard, freq_color(f, 0.85f, 0.95f));
        DrawRectangle(bx, sy + sh - noise, static_cast<int>(bw) - 1, 2, Fade(LIGHTGRAY, 0.6f));
        if (ear.self_tones()[b] > 0.0f) {
            const int st = static_cast<int>(sh * db_to_unit(ear.self_tones()[b]));
            DrawLine(bx + static_cast<int>(bw / 2), sy + sh - st, bx + static_cast<int>(bw / 2), sy + sh, Fade(GRAY, 0.7f));
        }
    }

    const float ticks[] = { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f };
    const char *labels[] = { "50", "100", "200", "500", "1k", "2k", "5k", "10k" };
    for (int i = 0; i < 8; ++i) {
        const int tx = freq_to_x(ticks[i], x, w);
        DrawLine(tx, sy + sh, tx, sy + sh + 4, GRAY);
        DrawText(labels[i], tx - MeasureText(labels[i], 10) / 2, sy + sh + 6, 10, GRAY);
    }

    DrawText(TextFormat("peak %.0f Hz  (+%.0f dB over noise)   self-noise %.0f dB   gray: propeller BPF (notched)",
                        ear.peak_hz(), fmaxf(ear.peak_snr_db(), 0.0f), ear.residual_db()),
             x, sy + sh + 18, 10, RAYWHITE);
}
