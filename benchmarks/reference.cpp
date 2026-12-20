#include "controller.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <numeric>
#include <sys/resource.h>
#include <sys/utsname.h>

using namespace std;
using Pixel = lake::Color;
constexpr int countPixels = lake::W * lake::H;
static_assert(lake::W == 640 && lake::H == 360);
constexpr time_t fixedWall = 1735732800; // 2025-01-01 noon UTC
constexpr int warm = 30, samples = 300;

void check(bool ok, const char* message) {
    if (!ok) throw runtime_error(message);
}

void idleTest() {
    runtime::Controller app(8);
    app.ui.press(' ', 0);
    auto first = app.render(0, fixedWall);
    check(first.updated && first.pixels, "missing initial frame");
    vector<Pixel> saved(first.pixels, first.pixels + countPixels);
    for (int i = 1; i <= 1000; ++i) {
        auto view = app.render(i, fixedWall + i / 1000);
        check(!view.updated && view.pixels == first.pixels, "idle update");
    }
    app.invalidate();
    app.invalidate();
    auto next = app.render(1001, fixedWall + 1);
    check(next.updated && equal(saved.begin(), saved.end(), next.pixels), "invalidated frame");
    check(!app.render(1002, fixedWall + 1).updated, "invalidation persisted");
    check(app.render(60000, fixedWall + 60).updated, "missed minute");
}

struct Scene {
    string name;
    lake::Frame textFrame;
    runtime::Controller app{8};

    explicit Scene(string kind) : name(kind) {
        app.ui.prefs.value[lakeside::Animation] = 0;
        if (name == "menu") app.ui.press(' ', 0);
    }

    const Pixel* draw() {
        if (name == "text") {
            auto& p = textFrame.pixels;
            fill(p.begin(), p.end(), lake::bg);
            textFrame.text("RNET", 24, 20, 5);
            for (int i = 0; i < 12; ++i)
                textFrame.text("CHANNEL " + to_string(101+i) + "   SIGNAL 82   0123456789",
                               24, 80 + i*22, 2);
            return p.data();
        }
        app.invalidate();
        auto view = app.render(0, fixedWall);
        check(view.updated, "missed redraw");
        return view.pixels;
    }
};

void capture(Scene& scene) {
    auto p = scene.draw();
    vector<Pixel> saved(p, p + countPixels);
    check(equal(saved.begin(), saved.end(), scene.draw()), "unstable frame");
    ofstream out("build/native/" + scene.name + ".ppm", ios::binary);
    out << "P6\n640 360\n255\n";
    for (auto c : saved)
        for (int shift : {16, 8, 0}) out.put(char(c >> shift));
    out.close();
    check(bool(out), "frame write failed");
}

void measure(Scene& scene) {
    using Clock = chrono::steady_clock;
    vector<double> us(samples);
    for (int i = 0; i < warm; ++i) scene.draw();
    volatile Pixel sink = 0;
    for (auto& value : us) {
        auto start = Clock::now();
        auto pixels = scene.draw();
        auto end = Clock::now();
        sink = pixels[countPixels/2];
        value = chrono::duration<double, micro>(end-start).count();
    }
    (void)sink;
    sort(us.begin(), us.end());
    cout << "    \"" << scene.name << "\": {\"median_us\": "
         << (us[149]+us[150])/2 << ", \"p95_us\": " << us[284]
         << ", \"uncapped_render_fps\": " << samples*1e6/accumulate(us.begin(),us.end(),0.) << "}";
}

int main(int argc, char** argv) try {
    check(argc == 2, "expected test or benchmark");
    check(setenv("TZ", "UTC0", 1) == 0, "timezone");
    tzset();
    idleTest();
    if (string(argv[1]) == "test") {
        for (auto name : {"text","menu","redraw"}) {
            Scene scene(name);
            capture(scene);
        }
        return 0;
    }
    check(string(argv[1]) == "benchmark", "unknown mode");
    utsname host{};
    string revision;
    check(uname(&host)==0 && bool(ifstream("reference/REVISION") >> revision), "metadata");
    cout << "{\n  \"reference\": \"" << revision << "\", \"arch\": \"" << host.machine
         << "\", \"mode\": \"headless\", \"displayed_fps\": null,\n"
         << "  \"size\": [640,360], \"warmup\": " << warm << ", \"samples\": " << samples
         << ", \"idle_polls\": 1000, \"idle_updates\": 0,\n  \"workloads\": {\n";
    for (string name : {"text","menu","redraw"}) {
        Scene scene(name);
        measure(scene);
        if (name != "redraw") cout << ",\n";
    }
    rusage usage{};
    check(getrusage(RUSAGE_SELF, &usage)==0, "memory");
#ifdef __APPLE__
    usage.ru_maxrss /= 1024; // Darwin reports bytes.
#endif
    cout << "\n  },\n  \"process_peak_rss_kib\": " << usage.ru_maxrss << "\n}\n";
} catch (const exception& e) {
    cerr << e.what() << '\n';
    return 1;
}
