#include <amber8/effects.hpp>
#include "../examples/radio/rnet.hpp"
#include <chrono>
#include <iostream>

int main() {
    using namespace amber8;
    Canvas canvas;
    Radio{}.draw(canvas);
    Effects effects(canvas);
    volatile std::uint32_t sink = 0;
    auto measure = [&](const char* name, double glow, double lines) {
        effects.configure(Opacity{glow}, Opacity{lines});
        std::array<double,100> samples{};
        for (int i=-10; i<int(samples.size()); ++i) {
            canvas.invalidate();
            canvas.consumeRepaint();
            auto start = std::chrono::steady_clock::now();
            if (!effects.present([&](auto data, const auto&) {
                sink = data[(i+10)*641];
                return true;
            })) std::abort();
            auto elapsed = std::chrono::steady_clock::now()-start;
            if (i>=0) samples[i] = std::chrono::duration<double,std::micro>(elapsed).count();
        }
        std::sort(samples.begin(),samples.end());
        std::cout << "{\"filter\":\"" << name << "\",\"median_us\":" << (samples[49]+samples[50])/2
                  << ",\"p95_us\":" << samples[94] << "}\n";
    };
    measure("off",0,0);
    measure("glow",.5,0);
    measure("scanlines",0,.25);
    measure("both",.5,.25);
    (void)sink;
}
