#include "host.hpp"
#include "controls.hpp"
#include <amber8/adaptive.hpp>
#include <amber8/animation.hpp>
#include <cstring>
#include <ctime>
#include <iostream>

namespace rescue {
namespace {
using namespace amber8::sdl;

// Compare the completed image with the last submitted image. During camera
// motion the whole panorama shifts, so bypass the comparison in that case.
struct View {
    gfx::Frame frames[2];
    int next=0, previous=-1;
    void paint(Display& display,const Game& game,const HighScores& scores,bool partial) {
        auto& frame=frames[next];
        draw(frame,game,scores);
        int offset=game.camera()/3;
        if (!partial || previous!=offset) display.upload(frame.data());
        else {
            auto old=frames[1-next].data();
            constexpr int w=640, h=360, band=12;
            for (int y=0;y<h;y+=band) {
                int left=w,right=0;
                for (int row=y;row<y+band;++row) {
                    auto a=old+row*w, b=frame.data()+row*w;
                    if (!std::memcmp(a,b,w*sizeof(*a))) continue;
                    int x=0;
                    while (x<left && a[x]==b[x]) ++x;
                    left=x;
                    x=w;
                    while (x>right && a[x-1]==b[x-1]) --x;
                    right=x;
                }
                if (left<right) {
                    SDL_Rect area{left,y,right-left,band};
                    display.upload(frame.data(),&area);
                }
            }
        }
        previous=offset;
        next=1-next;
        display.compose();
        display.present();
    }
};

int command(SDL_Keycode key) {
    switch(key) {
        case SDLK_RETURN: case SDLK_KP_ENTER:return Enter;
        case SDLK_ESCAPE:return Escape;
        case SDLK_TAB:return Tab;
        case SDLK_BACKSPACE:return Erase;
        case SDLK_UP:return Up;
        case SDLK_DOWN:return Down;
        default:
            if (key>=SDLK_A && key<=SDLK_Z) return 'A'+int(key-SDLK_A);
            if (key==SDLK_SPACE || (key>=SDLK_0 && key<=SDLK_9)) return int(key);
            return 0;
    }
}

struct Cadence {
    amber8::AdaptiveRate rate;
    amber8::Animation timer;
    Uint64 start=0;
    std::clock_t cpu=0;
    unsigned frames=0;
    void sample(Uint64 now) { start=now; cpu=std::clock(); frames=0; }
    void begin(Uint64 now) {
        timer.start(now,rate.fps(),3600000);
        sample(now);
    }
    void presented(Uint64 now) {
        ++frames;
        if (now-start<Uint64(rate.goals().sampleIntervalMs)) return;
        int old=rate.fps();
        rate.observe(now-start,1000.*(std::clock()-cpu)/CLOCKS_PER_SEC,frames);
        if (rate.fps()!=old) timer.setRate(now,rate.fps());
        sample(now);
    }
};

bool trial(Display& display,InputWait& wait,int budget,int hz,bool partial,View& view) {
    HighScores scores;
    for (bool moving:{false,true}) {
        Game game;
        game.start(Mode::Free,false,1984);
        game.w=true;
        advance(game,950);
        game.w=false;
        game.a=moving;
        advance(game,2000);
        view.paint(display,game,scores,partial); // populate panorama before timing
        Cadence cadence{amber8::AdaptiveRate{amber8::AdaptiveRate::Goals{double(budget),1,std::min(hz,60)}},{}};
        auto start=SDL_GetTicks(),last=start;
        cadence.begin(start);
        for (int i=0;i<2;++i) {
            auto first=display.presents;
            auto pixels=display.uploadedPixels;
            auto begin=SDL_GetTicks();
            auto cpu=std::clock();
            while (SDL_GetTicks()-begin<10000) {
                auto now=SDL_GetTicks();
                unsigned pos;
                if (!cadence.timer.tick(now,pos)) {
                    SDL_Event e;
                    if (wait.next(e,cadence.timer.waitMs(now)) &&
                        (e.type==SDL_EVENT_QUIT || e.type==SDL_EVENT_KEY_DOWN))
                        throw std::runtime_error("Flight trial interrupted");
                    continue;
                }
                advance(game,now-last);
                last=now;
                view.paint(display,game,scores,partial);
                cadence.presented(SDL_GetTicks());
            }
            auto ms=SDL_GetTicks()-begin;
            auto count=display.presents-first;
            double pct=100000.*(std::clock()-cpu)/CLOCKS_PER_SEC/ms;
            std::cout<<"{\"moving\":"<<moving<<",\"partial\":"<<partial<<",\"budget\":"<<budget
                     <<",\"sample\":"<<i<<",\"elapsed_ms\":"<<ms<<",\"presents\":"<<count
                     <<",\"fps\":"<<count*1000./ms<<",\"target\":"<<cadence.rate.fps()
                     <<",\"cpu_pct\":"<<pct<<",\"upload_pct\":"
                     <<100.*(display.uploadedPixels-pixels)/(640.*360*count)
                     <<",\"x\":"<<game.x<<",\"sim_s\":"<<game.time<<"}"<<std::endl;
        }
    }
    return true;
}
}

// One deterministic frame for the showroom tour. No persisted scores.
void preview(std::uint32_t* pixels) {
    gfx::Frame frame;
    Game game;
    HighScores scores;
    game.start(Mode::Free,false,1984);
    game.w=true;
    advance(game,950);
    game.w=false;
    advance(game,2000);
    draw(frame,game,scores);
    std::copy_n(frame.data(),gfx::W*gfx::H,pixels);
}

bool run(amber8::sdl::Display& display,amber8::sdl::InputWait& wait,int budget,int hz,bool partial,bool benchmark) {
    SDL_SetWindowTitle(display.handle(),"Amber8 / Sound Rescue");
    View view;
    if (benchmark) return trial(display,wait,budget,hz,partial,view);
    HighScores scores;
    if (char* folder=SDL_GetPrefPath("Amber8","SoundRescue")) {
        scores.load(std::filesystem::path(folder)/"scores");
        SDL_free(folder);
    }
    Game game;
    game.start(Mode::Free,true,1984);
    Cadence cadence{amber8::AdaptiveRate{amber8::AdaptiveRate::Goals{double(budget),1,std::min(hz,60)}},{}};
    bool dirty=true, shifts[2]={};
    auto last=SDL_GetTicks();
    for (;;) {
        auto now=SDL_GetTicks();
        if (game.active()) advance(game,now-last);
        last=now;
        unsigned pos;
        if ((game.active() && cadence.timer.tick(now,pos)) || dirty ||
            (!game.active() && cadence.timer.running())) {
            view.paint(display,game,scores,partial);
            dirty=false;
            if (game.active() && !cadence.timer.running()) cadence.begin(SDL_GetTicks());
            else if (game.active()) cadence.presented(SDL_GetTicks());
            else cadence.timer.stop();
        }
        SDL_Event event;
        if (!wait.next(event,game.active()?cadence.timer.waitMs(SDL_GetTicks()):-1)) continue;
        now=SDL_GetTicks();
        if (game.active()) advance(game,now-last);
        last=now;
        switch (event.type) {
            case SDL_EVENT_QUIT: case SDL_EVENT_WINDOW_CLOSE_REQUESTED:return false;
            case SDL_EVENT_WINDOW_FOCUS_LOST: case SDL_EVENT_WINDOW_HIDDEN:
                game.pause(); shifts[0]=shifts[1]=false; dirty=true; break;
            case SDL_EVENT_RENDER_DEVICE_RESET: display.reset(); [[fallthrough]];
            case SDL_EVENT_RENDER_TARGETS_RESET: view.previous=-1; [[fallthrough]];
            case SDL_EVENT_WINDOW_EXPOSED: case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                dirty=true; break;
            case SDL_EVENT_KEY_UP: case SDL_EVENT_KEY_DOWN: {
                auto key=event.key.key;
                bool down=event.type==SDL_EVENT_KEY_DOWN;
                if (event.key.repeat) break;
                if (key==SDLK_LSHIFT || key==SDLK_RSHIFT) {
                    shifts[key==SDLK_RSHIFT]=down;
                    game.boost=shifts[0]||shifts[1];
                    break;
                }
                int k=command(key);
                if (!down) { game.key(k,false); break; }
                bool active=game.active();
                if (!press(game,scores,k,Uint32(now))) return true;
                if (!active && game.active()) cadence.begin(now);
                if (!game.active()) shifts[0]=shifts[1]=game.boost=false;
                dirty=dirty || !active || !game.active() || k=='V' || (k>='0' && k<='6');
                break;
            }
        }
    }
}
}
