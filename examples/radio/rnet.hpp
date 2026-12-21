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
        canvas.clear(amber8::background);
        canvas.text("RNET", amber8::Point{24, 20}, amber8::TextStyle{amber8::Scale{5}, amber8::ink});
        const amber8::TextStyle channel{amber8::Scale{2}, amber8::ink};
        for (int i = 0; i < 12; ++i)
            canvas.text(labels[i], amber8::Point{24, 80+i*22}, channel);
    }
};
