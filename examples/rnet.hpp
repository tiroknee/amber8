#pragma once
#include <amber8/canvas.hpp>
#include <array>
#include <string>

struct Radio {
    std::array<std::string, 12> labels;
    Radio() {
        for (int i = 0; i < 12; ++i)
            labels[i] = "CHANNEL " + std::to_string(101+i) + "   SIGNAL 82   0123456789";
    }
    void draw(amber8::Canvas& canvas) const {
        canvas.clear();
        canvas.text("RNET", 24, 20, 5);
        for (int i = 0; i < 12; ++i) canvas.text(labels[i], 24, 80+i*22, 2);
    }
};
