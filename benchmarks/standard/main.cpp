// Standard workload suite. One process per case keeps peak RSS independent.
#include <cstdio>
#include <chrono>
#include <thread>
#include <sys/resource.h>
#include "../compare/scene.hpp"
#include "../../examples/pixelart/art.hpp"
#include "../../examples/showroom/spectrum.hpp"
#include "../../examples/rescue/controls.hpp"

using Clock = std::chrono::steady_clock;
using namespace std::chrono;
#ifdef STANDARD_DISPLAY
#include "output.hpp"
#endif
constexpr int secondsPerRun = 10;

double cpuSeconds() {
    timespec value{};
    if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &value)) throw std::runtime_error("process clock");
    return value.tv_sec + value.tv_nsec * 1e-9;
}

void sprites(amber8::Canvas& canvas, int tick) {
    using namespace amber8;
    static constexpr auto star = artwork::star3.expand(ramp(demo::ice.accent));
    canvas.clear(demo::ice.background);
    for (int i = 0; i < 48; ++i) {
        int x = (tick * (2 + i%5) + i*97) % 688 - 48;
        int y = 156 + (i%3 - 1)*92 + 48 - std::abs((tick*2 + i*31)%192 - 96);
        star.draw(canvas, Point{x,y}, SpriteStyle{Scale{3}});
    }
}

struct Workload {
    std::string_view name;
    rescue::gfx::Frame canvas;
    Scene terminal;
    rescue::Game game;
    rescue::HighScores scores;
    int last = 0;

    explicit Workload(std::string_view id) : name(id) {
        if (name == "game") {
            game.start(rescue::Mode::Free,false,1984);
            game.w = true;
            rescue::advance(game,950);
            game.w = false;
            game.a = true;
            game.weatherPreview = 1; // rain
            rescue::advance(game,2000);
        }
    }

    void draw(int tick, int rate) {
        // Replay every simulation step even when a presentation slot is skipped.
        if (name == "terminal" || name == "idle") {
            for (int i = last+1; i <= tick; ++i) terminal.event(i,"active");
            terminal.paint(canvas,false);
        } else if (name == "dashboard") {
            if (!last) demo::spectrum(canvas,demo::amber,tick*1000/60,rate,false);
            else demo::updateSpectrum(canvas,demo::amber,last*1000/60,tick*1000/60,rate,rate);
        } else if (name == "animation") {
            sprites(canvas,tick);
        } else if (name == "overlay") {
            canvas.clear(demo::ice.background);
            canvas.rect({0,0,640,302},amber8::Color{0x071926},
                        amber8::Opacity{tick%2 ? .29 : .48});
        } else if (name == "game") {
            for (int i = last+1; i <= tick; ++i) game.advance(1./60);
            rescue::draw(canvas,game,scores);
        } else throw std::invalid_argument("unknown scene");
        last = tick;
        // Make the entire buffer observable without timing a checksum per frame.
        asm volatile("" : : "r"(canvas.data()) : "memory");
    }
};

int main(int argc, char** argv) {
    const bool samples = argc == 4 && std::string_view(argv[3]) == "--samples";
    if (argc != 3 && !samples) return 2;
    std::string_view scene = argv[1];
    int target = std::stoi(argv[2]);
    if (target != 0 && target != 15 && target != 30 && target != 60) return 2;
    bool idle = scene == "idle";
    if (samples && (idle || target)) return 2;
    if (idle && target) return 2;
    int rate = target ? target : 60;
#ifdef STANDARD_DISPLAY
    Output output(target != 0 || idle);
#endif
    {
        Workload warm(scene);
        for (int i = 1; i <= (idle ? 1 : 30); ++i) {
            warm.draw(i,rate);
#ifdef STANDARD_DISPLAY
            output.submit(warm.canvas);
#endif
        }
    }
    Workload work(scene);
    work.draw(0,rate);
#ifdef STANDARD_DISPLAY
    output.submit(work.canvas);
    output.reset();
#endif
    std::array<double,60*secondsPerRun> times{};
    int count = 0, late = 0, skipped = 0;
    double cpu = cpuSeconds();
    auto start = Clock::now();
    auto slotTime = [&](int slot) { return start + nanoseconds(slot*1000000000LL/rate); };
    if (idle) std::this_thread::sleep_until(start + seconds(secondsPerRun));
    const int slots = samples ? 300 : secondsPerRun*rate;
    for (int slot = 0; !idle && slot < slots; ++slot) {
        if (target) std::this_thread::sleep_until(slotTime(slot));
        auto begin = Clock::now();
        if (target && begin >= slotTime(slot+1)) {
            ++skipped;
            continue;
        }
        work.draw((slot+1)*60/rate,rate);
#ifdef STANDARD_DISPLAY
        output.submit(work.canvas);
#endif
        auto end = Clock::now();
        times[count++] = duration<double,std::milli>(end-begin).count();
        if (target && end > slotTime(slot+1)) ++late;
    }
    if (target) std::this_thread::sleep_until(slotTime(secondsPerRun*rate));
    double elapsed = duration<double>(Clock::now()-start).count();
    cpu = cpuSeconds()-cpu;
    rusage usage{};
    if (getrusage(RUSAGE_SELF,&usage)) return 1;
#ifdef __APPLE__
    usage.ru_maxrss /= 1024;
#endif
    // Write in draw order after measurement. Leave the original v1 report unchanged.
    if (samples) {
        std::printf("{\"samples_ms\":[");
        for (int i = 0; i < count; ++i)
            std::printf("%s%.6f", i ? "," : "", times[i]);
        std::printf("],");
    } else std::putchar('{');
    std::sort(times.begin(),times.begin()+count);
    uint32_t hash = 2166136261u;
    for (int i = 0; i < 640*360; ++i) hash = (hash ^ work.canvas.data()[i])*16777619u;

#ifdef STANDARD_DISPLAY
    output.report(count);
#endif
    std::printf("\"scene\":\"%s\",\"target\":%d,\"frames\":%d,\"seconds\":%.6f,"
                "\"fps\":%.3f,\"cpu_pct\":%.4f,\"peak_kib\":%ld,\"p95_ms\":%.4f,"
                "\"late\":%d,\"skipped\":%d,\"last_tick\":%d,\"hash\":\"%08x\"}\n",
                argv[1],target,count,elapsed,count/elapsed,100*cpu/elapsed,usage.ru_maxrss,
                count ? times[(count*95-1)/100] : 0.,late,skipped,work.last,hash);
}
