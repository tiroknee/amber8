#include "../examples/radio/receiver.hpp"
#include "../examples/radio/rnet.hpp"
#include <chrono>
#include <iostream>
#include <sys/resource.h>
#ifdef PHOSPHOR
#include "lake.hpp"
#endif

int main() {
#ifdef RECEIVER
    demo::Receiver receiver;
    amber8::Canvas frame;
    auto draw = [&] {
        receiver.press(amber8::Key::right);
        receiver.paint(frame);
        return frame.data();
    };
#else
    Radio radio;
#ifdef PHOSPHOR
    lake::Frame frame;
    auto draw = [&] {
        std::fill(frame.pixels.begin(), frame.pixels.end(), lake::bg);
        frame.text("RNET", 24, 20, 5);
        for (int i = 0; i < 12; ++i) frame.text(radio.labels[i], 24, 80+i*22, 2);
        return frame.pixels.data();
    };
#else
    amber8::Canvas frame;
    auto draw = [&] { radio.draw(frame); return frame.data(); };
#endif
#endif
    using Clock = std::chrono::steady_clock;
    std::array<double, 300> times;
    double total = 0;
    volatile unsigned sink = 0;
    for (int i = -30; i < 300; ++i) {
        auto start = Clock::now();
        auto pixels = draw();
        auto end = Clock::now();
        sink = pixels[640*24+25];
        if (i >= 0) total += times[i] = std::chrono::duration<double,std::micro>(end-start).count();
    }
    (void)sink;
    std::sort(times.begin(), times.end());
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage)) return 1;
#ifdef __APPLE__
    usage.ru_maxrss /= 1024; // Darwin reports bytes.
#endif
    std::cout << "{\"median_us\":" << (times[149]+times[150])/2
              << ",\"p95_us\":" << times[284] << ",\"uncapped_render_fps\":" << 300e6/total
              << ",\"process_peak_rss_kib\":" << usage.ru_maxrss << "}\n";
}
