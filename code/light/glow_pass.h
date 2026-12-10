#pragma once

#include "raylib.h"

class GlowPass {
public:
    void init(int width, int height);
    void unload();

    void begin() const;
    void end() const;

    void draw() const;

private:
    RenderTexture2D target_ = {};
    Shader shader_ = {};
    bool has_shader_ = false;
    int width_ = 0;
    int height_ = 0;
};
