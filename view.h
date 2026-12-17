#pragma once
#include "board.h"
#include <array>
constexpr int WIDTH=1920, HEIGHT=1080;
struct View{
    std::array<uint32_t,65536> tiles{}, image{};
    std::array<uint32_t,WIDTH*HEIGHT> screen{};
    std::array<uint32_t,256> palette{};
    unsigned lastCameraFrame=~0u;
    int cameraOffset=0;
    void draw(const Board&);
};
