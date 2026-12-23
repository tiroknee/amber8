#pragma once
#include "styles.hpp"
#include <array>
#include <string>

struct Radio {
    std::array<std::string, 12> labels;
    Radio() {
        for (int i = 0; i < 12; ++i)
            labels[i] = "CHANNEL " + std::to_string(101+i) + "   SIGNAL 82   0123456789";
    }
    void draw(amber8::Canvas& canvas) const {
        canvas.clear(demo::phosphor.background);
        canvas.text("RNET", amber8::Point{24, 20}, amber8::TextStyle{amber8::Scale{5}, demo::phosphor.foreground});
        const amber8::TextStyle channel{amber8::Scale{2}, demo::phosphor.foreground};
        for (int i = 0; i < 12; ++i)
            canvas.text(labels[i], amber8::Point{24, 80+i*22}, channel);
    }
};
