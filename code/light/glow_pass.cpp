#include "light/glow_pass.h"

#include "rlgl.h"

namespace {

const char *BLOOM_FS = R"(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec2 resolution;
out vec4 finalColor;

void main() {
    vec3 base = texture(texture0, fragTexCoord).rgb;
    vec3 sum = vec3(0.0);
    float total = 0.0;
    for (int x = -4; x <= 4; x++) {
        for (int y = -4; y <= 4; y++) {
            float w = exp(-float(x * x + y * y) / 8.0);
            sum += texture(texture0, fragTexCoord + vec2(x, y) * 2.5 / resolution).rgb * w;
            total += w;
        }
    }
    vec3 glow = sum / total;
    finalColor = vec4(base + glow * 1.8, 1.0) * colDiffuse;
}
)";

} 

void GlowPass::init(int width, int height) {
    width_ = width;
    height_ = height;
    target_ = LoadRenderTexture(width, height);
    SetTextureFilter(target_.texture, TEXTURE_FILTER_BILINEAR);

    shader_ = LoadShaderFromMemory(nullptr, BLOOM_FS);
    has_shader_ = shader_.id != rlGetShaderIdDefault();
    if (has_shader_) {
        const float res[2] = { static_cast<float>(width), static_cast<float>(height) };
        SetShaderValue(shader_, GetShaderLocation(shader_, "resolution"), res, SHADER_UNIFORM_VEC2);
    }
}

void GlowPass::unload() {
    if (has_shader_) {
        UnloadShader(shader_);
    }
    UnloadRenderTexture(target_);
}

void GlowPass::begin() const {
    BeginTextureMode(target_);
    ClearBackground(BLACK);
}

void GlowPass::end() const {
    EndTextureMode();
}

void GlowPass::draw() const {
    const Rectangle src = { 0.0f, 0.0f, static_cast<float>(width_), -static_cast<float>(height_) };
    if (has_shader_) {
        BeginShaderMode(shader_);
    }
    DrawTextureRec(target_.texture, src, { 0.0f, 0.0f }, WHITE);
    if (has_shader_) {
        EndShaderMode();
    }
}
