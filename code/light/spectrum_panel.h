#pragma once

#include "raylib.h"

#include <vector>

class Ear;

class SpectrumPanel {
public:
    static constexpr int HISTORY = 180;

    void init();
    void unload();

    void push(const Ear &ear);

    void draw(const Ear &ear, int x, int y, int w, int h) const;

private:
    std::vector<Color> pixels_;
    Texture2D texture_ = {};
    bool ready_ = false;
};
