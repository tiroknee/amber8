#include <ctime>
#include <amber8/adaptive.hpp>
#include "../show.hpp"
#include "editor_host.hpp"
#include "../../pixelart/art.hpp"
#include "../../rescue/host.hpp"
#include <sdl3/display.hpp>
#include <sdl3/input_wait.hpp>
#include <array>
#include <iostream>
#include <string>
#ifdef __linux__
#include <sys/resource.h>
#endif

namespace {
using namespace amber8::sdl;
using amber8::Key;
constexpr int scenes[]={0,1,2,5,6,7,8};
constexpr const char* names[]={"Receiver","Widgets","Reference","Font","Symbols","Pixel art","Spectrum","Pixel editor"};
constexpr int W=640,H=360;
int refreshLimit(Display& screen) {
    auto m=SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(screen.handle()));
    return m && m->refresh_rate>=1 ? int(m->refresh_rate+0.5f) : 60;
}

struct App {
    Display& screen;
    int page=0, zoom=4, rate=2;
    bool automatic=true, report=false;
    amber8::AdaptiveRate controller{};
    Uint64 sampleStart=0;
    std::clock_t sampleCPU=0;
    unsigned sampleFrames=0;

    void resetSample() {
        sampleCPU=std::clock();
        sampleStart=SDL_GetTicks();
        sampleFrames=screen.presents;
    }
    void observe() {
        auto now=SDL_GetTicks();
        if (now-sampleStart<2000 || scanWait(now)<0) return;
        auto dt=now-sampleStart;
        double cpuMs=1000.*(std::clock()-sampleCPU)/CLOCKS_PER_SEC;
        unsigned count=screen.presents-sampleFrames;
        int old=controller.fps();
        controller.observe(dt,cpuMs,count);
        if (old!=controller.fps()) retimeScan(now,controller.fps());
        if (report)
            std::cout<<"{\"sample_fps\":"<<old<<",\"elapsed_ms\":"<<dt
                     <<",\"presents\":"<<count<<",\"cpu_pct\":"<<100*cpuMs/dt
                     <<",\"next_fps\":"<<controller.fps()<<"}"<<std::endl;
        resetSample();
    }
    bool quit=false, hidden=false, asleep=false, cursor=false, refresh=false;
    SDL_Point pointer{320,180};
    const std::uint32_t* pixels=nullptr;
    unsigned draws=0;
    bool partial=false, rescueRequested=false;

    static constexpr int editorPage=7;
    demo::Editor editor{artwork::star3};
    const char* status="";

    void edit(demo::Edit cmd) {
        using E=demo::Edit;
        status="";
        if (cmd==E::save || cmd==E::load || cmd==E::header) {
            auto dir=SDL_GetPrefPath("tiroknee","Amber8");
            status=demo::storeIcon(editor,cmd,dir?dir:"");
            SDL_free(dir);
        } else editor.apply(cmd);
        render();
    }
    SDL_Point logical(float x,float y) {
        int w,h;
        require(SDL_GetRenderOutputSize(screen.output(),&w,&h));
        auto v=viewport(w,h,W,H);
        float d=SDL_GetWindowPixelDensity(screen.handle());
        if (!v.w || !v.h) return {-1,-1};
        return {int((x*d-v.x)*W/v.w),int((y*d-v.y)*H/v.h)};
    }
    void title() {
        std::string text=std::string("Amber8 / ")+names[page]+"    1-7 Scenes    8 Sound Rescue    9 Editor    T Theme    F11 Fullscreen    F9 Sleep    Esc Exit";
        SDL_SetWindowTitle(screen.handle(),text.c_str());
    }
    void render(int key=-1,int theme=-1) {
        if (auto frame=page==editorPage ? drawEditor(editor,theme,status)
                                        : step(scenes[page],key,theme)) {
            pixels=frame;
            ++draws;
        }
    }
    void flush() {
        if (hidden || asleep) return;
        auto& canvas = showroomCanvas();
        auto present = [&] {
            screen.compose(cursor ? &pointer : nullptr);
            screen.present();
        };
        if (!canvas.pending().empty()) {
            canvas.present([&](const amber8::Color* data, const amber8::DirtyRegions& regions) {
                for (auto r : regions) {
                    SDL_Rect area{r.x, r.y, r.width, r.height};
                    screen.upload(data, &area);
                }
                present();
                return true;
            });
        } else if (refresh) {
            present(); // Expose or cursor movement reuses the texture.
        } else return;
        if (page==6 && automatic && sampleStart==0) resetSample();
        refresh=false;
    }
    void sleep() {
        if (asleep) return;
        asleep=true;
        if (!hidden) { screen.clear(); screen.present(); }
    }
    void wake() { sampleStart=0; asleep=false; refresh=true; }
    void play(int index) {
        sampleStart=0;
        page=6;
        rate=std::clamp(index,0,2);
        title();
        if (automatic) startAdaptiveScan(SDL_GetTicks(),controller.fps());
        else playScan(SDL_GetTicks(),rate);
        render();
    }
    void pump(InputWait& wait,int limit=-1) {
        int delay=hidden || asleep ? -1 : scanWait(SDL_GetTicks());
        if (limit>=0 && (delay<0 || delay>limit)) delay=limit;
        SDL_Event e;
        if (wait.next(e,delay)) {
            do { event(e); } while (!quit && SDL_PollEvent(&e));
        } else if (delay<0) require(false);
        if (quit || hidden || asleep) return;
        bool frame=advanceScan(SDL_GetTicks());
        if (frame) render();
        flush();
        if (automatic && frame) observe();
    }
    void key(SDL_Keycode k,SDL_Keymod mods=0,bool repeat=false) {
        if (asleep) { if (!repeat) wake(); return; }
        if (hidden) return;
        if (repeat && k!=SDLK_LEFT && k!=SDLK_RIGHT && k!=SDLK_DOWN && k!=SDLK_UP) return;
        if (page==editorPage) editor.endStroke();
        if (k==SDLK_ESCAPE || k==SDLK_Q) quit=true;
        else if (k==SDLK_F9) sleep();
        else if (k==SDLK_F11) {
            auto w=screen.handle();
            require(SDL_SetWindowFullscreen(w,!(SDL_GetWindowFlags(w)&SDL_WINDOW_FULLSCREEN)));
            refresh=true;
        } else if (k==SDLK_8) rescueRequested=true;
        else if (k==SDLK_7) play(rate);
        else if (k==SDLK_9 || (page==5 && k==SDLK_E)) {
            stopScan();
            page=editorPage;
            title();
            render();
        } else if (k>=SDLK_1 && k<=SDLK_6) {
            if (k==SDLK_6) setSprite(editor.sprite().data.data());
            stopScan();
            page=int(k-SDLK_1);
            title();
            render(page==3?zoom:-1);
        } else if (k==SDLK_T && page!=2) render(-1,(palette()+1)%3);
        else if (k==SDLK_C) { cursor=!cursor; refresh=true; }
        else if (page==editorPage) {
            auto cmd=demo::editorKey(k,mods);
            if (cmd!=demo::Edit::none) edit(cmd);
        }
        else if (page==6) {
            if (k==SDLK_SPACE) play(rate);
            else if (k==SDLK_A) {
                automatic=true;
                controller=amber8::AdaptiveRate(controller.budget(),refreshLimit(screen));
                play(rate);
            } else if (k==SDLK_LEFT || k==SDLK_RIGHT) {
                automatic=false;
                play(rate+(k==SDLK_RIGHT?1:-1));
            }
        }
        else if (page==3) {
            if (k==SDLK_UP || k==SDLK_DOWN) {
                zoom=std::clamp(zoom+(k==SDLK_UP?1:-1),1,4);
                render(zoom);
            }
        } else if (page<2) {
            if (auto mapped=translate(k,mods)) render(int(*mapped));
        }
    }
    void event(const SDL_Event& e) {
        switch (e.type) {
        case SDL_EVENT_QUIT: case SDL_EVENT_WINDOW_CLOSE_REQUESTED: quit=true; break;
        case SDL_EVENT_KEY_DOWN: key(e.key.key,e.key.mod,e.key.repeat); break;
        case SDL_EVENT_WINDOW_MINIMIZED: case SDL_EVENT_WINDOW_HIDDEN:
        case SDL_EVENT_DID_ENTER_BACKGROUND: editor.endStroke(); hidden=true; break;
        case SDL_EVENT_WINDOW_RESTORED: case SDL_EVENT_WINDOW_SHOWN:
        case SDL_EVENT_DID_ENTER_FOREGROUND: hidden=false; sampleStart=0; refresh=true; break;
        case SDL_EVENT_WINDOW_EXPOSED: case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        case SDL_EVENT_WINDOW_RESIZED: refresh=true; break;
        case SDL_EVENT_RENDER_DEVICE_RESET: screen.reset(); showroomCanvas().invalidate(); break;
        case SDL_EVENT_RENDER_TARGETS_RESET: showroomCanvas().invalidate(); break;
        case SDL_EVENT_RENDER_DEVICE_LOST: throw std::runtime_error("SDL renderer lost");
        case SDL_EVENT_WINDOW_FOCUS_LOST:
        case SDL_EVENT_MOUSE_BUTTON_UP: editor.endStroke(); break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (asleep) { wake(); break; }
            if (!hidden && page==editorPage &&
                (e.button.button==SDL_BUTTON_LEFT || e.button.button==SDL_BUTTON_RIGHT)) {
                auto p=logical(e.button.x,e.button.y);
                auto cmd=editor.press(p.x,p.y,e.button.button==SDL_BUTTON_RIGHT);
                if (cmd==demo::Edit::none) { status=""; render(); }
                else edit(cmd);
            }
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if ((cursor || page==editorPage) && !hidden && !asleep) {
                auto next=logical(e.motion.x,e.motion.y);
                if (page==editorPage && editor.drag(next.x,next.y)) render();
                next.x=std::clamp(next.x,0,W-1);
                next.y=std::clamp(next.y,0,H-1);
                if (cursor && (pointer.x!=next.x || pointer.y!=next.y)) {pointer=next; refresh=true;}
            }
            break;
        }
    }
};

void check(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
}

void verifyPixels(App& app) {
    auto& screen=app.screen;
    screen.compose();
    using Surface=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>;
    Surface raw(SDL_RenderReadPixels(screen.output(),nullptr),SDL_DestroySurface);
    require(bool(raw));
    Surface image(SDL_ConvertSurface(raw.get(),SDL_PIXELFORMAT_XRGB8888),SDL_DestroySurface);
    require(bool(image));
    auto v=viewport(image->w,image->h,W,H);
    int scale=v.w/W;
    check(scale>0,"Test needs at least 640x360");
    for (int y=0;y<image->h;++y) {
        auto row=reinterpret_cast<const Uint32*>(static_cast<const Uint8*>(image->pixels)+image->pitch*y);
        for (int x=0;x<image->w;++x) {
            bool in=x>=v.x && x<v.x+v.w && y>=v.y && y<v.y+v.h;
            auto expected=in ? app.pixels[(y-v.y)/scale*W+(x-v.x)/scale] : 0u;
            check((row[x]&0xffffff)==expected,"SDL readback differs from framebuffer or black bars");
        }
    }
}

void test(App& app) {
    auto& d=app.screen;
    auto v=viewport(1366,768,W,H);
    check(v.w==1280 && v.h==720 && v.x==43 && v.y==24,"Viewport");
    require(SDL_SetWindowSize(d.handle(),1366,768));
    require(SDL_SyncWindow(d.handle()));
    app.refresh=true;
    app.flush();
    verifyPixels(app);
    auto before=d.presents;
    for (int i=0;i<1000;++i) app.flush();
    check(d.uploads==1 && d.presents==before && app.draws==1,"Idle redraw");
    auto send=[&](Uint32 type,SDL_Keycode key=0) {
        SDL_Event e{};
        e.type=type;
        if (key) e.key.key=key;
        app.event(e);
        app.flush();
    };
    send(SDL_EVENT_WINDOW_EXPOSED);
    send(SDL_EVENT_KEY_DOWN,SDLK_C);
    send(SDL_EVENT_MOUSE_MOTION);
    send(SDL_EVENT_KEY_DOWN,SDLK_C);
    check(d.presents==before+4 && d.uploads==1 && app.draws==1,"Overlay or expose");
    send(SDL_EVENT_KEY_DOWN,SDLK_F9);
    before=d.presents;
    send(SDL_EVENT_WINDOW_EXPOSED);
    check(app.asleep && before==d.presents,"Sleep");
    send(SDL_EVENT_KEY_DOWN,SDLK_RIGHT);
    check(!app.asleep && before+1==d.presents && d.uploads==1,"Wake consumed key");
    send(SDL_EVENT_WINDOW_MINIMIZED);
    send(SDL_EVENT_KEY_DOWN,SDLK_RIGHT);
    send(SDL_EVENT_WINDOW_RESTORED);
    check(d.uploads==1 && app.draws==1,"Hidden update");
    send(SDL_EVENT_RENDER_DEVICE_RESET);
    check(d.uploads==2 && app.draws==1,"Texture recovery");
    send(SDL_EVENT_KEY_DOWN,SDLK_RIGHT);
    check(d.uploads==3 && app.draws==2,"Keyboard transition");
    check(translate(SDLK_TAB,SDL_KMOD_SHIFT)==Key::backTab,"Reverse navigation");
    for (int i=0;i<6;++i) {
        send(SDL_EVENT_KEY_DOWN,SDLK_1+i);
        for (int j=0;j<3;++j) {
            send(SDL_EVENT_KEY_DOWN,SDLK_T);
            verifyPixels(app);
        }
    }
    send(SDL_EVENT_KEY_DOWN,SDLK_9);
    verifyPixels(app);
    send(SDL_EVENT_KEY_DOWN,SDLK_N);
    send(SDL_EVENT_KEY_DOWN,SDLK_RIGHT);
    send(SDL_EVENT_KEY_DOWN,SDLK_SPACE);
    check(app.editor.sprite().at(1,0)==7,"Keyboard paint");
    send(SDL_EVENT_KEY_DOWN,SDLK_X);
    check(app.editor.sprite().at(1,0)==-1,"Keyboard erase");
    send(SDL_EVENT_KEY_DOWN,SDLK_U);
    check(app.editor.sprite().at(1,0)==7,"Keyboard undo");
    SDL_Event click{};
    click.type=SDL_EVENT_MOUSE_BUTTON_DOWN;
    click.button.button=SDL_BUTTON_LEFT;
    click.button.x=v.x+2*(demo::Editor::left+9);
    click.button.y=v.y+2*(demo::Editor::top+9);
    app.event(click);
    send(SDL_EVENT_MOUSE_BUTTON_UP);
    check(app.editor.sprite().at(0,0)==7,"Scaled editor click");
    send(SDL_EVENT_KEY_DOWN,SDLK_6);
    verifyPixels(app);
    send(SDL_EVENT_KEY_DOWN,SDLK_E);
    check(app.page==App::editorPage && app.editor.sprite().at(0,0)==7,"Return from comparison");
    send(SDL_EVENT_KEY_DOWN,SDLK_R);
    check(app.editor.sprite().data==artwork::star3.data,"Reset editor");
    send(SDL_EVENT_KEY_DOWN,SDLK_F11);
    require(SDL_SyncWindow(d.handle()));
    check(SDL_GetWindowFlags(d.handle())&SDL_WINDOW_FULLSCREEN,"Enter fullscreen");
    send(SDL_EVENT_KEY_DOWN,SDLK_F11);
    require(SDL_SyncWindow(d.handle()));
    check(!(SDL_GetWindowFlags(d.handle())&SDL_WINDOW_FULLSCREEN),"Leave fullscreen");
    send(SDL_EVENT_KEY_DOWN,SDLK_8);
    check(app.rescueRequested,"Sound Rescue shortcut");
    app.rescueRequested=false;
    send(SDL_EVENT_KEY_DOWN,SDLK_7);
    verifyPixels(app);
    partialScans(true);
    auto now=SDL_GetTicks();
    for (int offset:{250,1500,1600,5300,14990,15000}) {
        if (advanceScan(now+offset)) {
            app.render();
            if (offset<14990) check(!showroomCanvas().pending().full() && !showroomCanvas().pending().empty(),"Expected partial update");
            app.flush();
            verifyPixels(app);
        }
    }
    partialScans(app.partial);
    send(SDL_EVENT_KEY_DOWN,SDLK_LEFT);
    check(app.rate==1 && scanWait(SDL_GetTicks())>=0,"Scan rate");
    send(SDL_EVENT_KEY_DOWN,SDLK_1);
    check(scanWait(SDL_GetTicks())<0,"Cancel scan");
    send(SDL_EVENT_KEY_DOWN,SDLK_ESCAPE);
    check(app.quit,"Exit");
    std::cout<<"SDL3 "<<SDL_GetCurrentVideoDriver()<<" / "<<SDL_GetRendererName(d.output())
             <<" passed readback, scale, idle, overlay, sleep, input, reset and fullscreen\n";
}

void idleCheck(App& app, InputWait& wait) {
    // Let the window manager finish placement before counting clean frames.
    for (int i=0;i<2;++i) {
        auto start=SDL_GetTicks();
        auto cpu=std::clock();
        auto uploads=app.screen.uploads, presents=app.screen.presents, draws=app.draws;
        int duration=i ? 3000 : 500;
        while (!app.quit) {
            auto elapsed=SDL_GetTicks()-start;
            if (elapsed>=unsigned(duration)) break;
            SDL_Event event;
            if (wait.next(event,duration-int(elapsed))) {
                app.event(event);
                app.flush();
            }
        }
        if (app.quit) return;
        if (i) {
            auto ms=SDL_GetTicks()-start;
            std::cout<<"{\"duration_ms\":"<<ms<<",\"cpu_percent_one_core\":"
                     <<100000.0*(std::clock()-cpu)/CLOCKS_PER_SEC/ms
                     <<",\"draws\":"<<app.draws-draws<<",\"uploads\":"<<app.screen.uploads-uploads
                     <<",\"presents\":"<<app.screen.presents-presents<<"}\n";
        }
    }
}
void adaptiveCheck(App& app,InputWait& wait) {
    auto& screen=app.screen;
    int w,h,sync=-1;
    require(SDL_GetRenderOutputSize(screen.output(),&w,&h));
    SDL_GetRenderVSync(screen.output(),&sync);
    auto mode=SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(screen.handle()));
    std::cout<<"{\"driver\":\""<<SDL_GetCurrentVideoDriver()<<"\",\"renderer\":\""
             <<SDL_GetRendererName(screen.output())<<"\",\"output\":["<<w<<","<<h
             <<"],\"refresh_hz\":"<<(mode?mode->refresh_rate:0)<<",\"vsync\":"<<sync
             <<",\"partial\":"<<app.partial<<",\"budget_pct\":"<<app.controller.budget()<<"}"<<std::endl;
    app.report=true;
    for (int run=1;run<=3;++run) {
        unsigned before=screen.presents;
        auto uploaded=screen.uploadedPixels;
        auto start=SDL_GetTicks();
        auto cpu=std::clock();
        int initial=app.controller.fps();
        app.play(2);
        app.flush();
        while (!app.quit && scanWait(SDL_GetTicks())>=0) {
            app.pump(wait);
            check(app.automatic && app.page==6 && !app.asleep && !app.hidden,
                  "Adaptive trial interrupted");
        }
        auto elapsed=SDL_GetTicks()-start;
        check(!app.quit && elapsed>=15000,"Adaptive trial interrupted");
        std::cout<<"{\"run\":"<<run<<",\"initial_fps\":"<<initial
                 <<",\"selected_fps\":"<<app.controller.fps()<<",\"elapsed_ms\":"<<elapsed
                 <<",\"uploaded_pixels\":"<<screen.uploadedPixels-uploaded
                 <<",\"presents\":"<<screen.presents-before
                 <<",\"cpu_pct\":"<<100000.*(std::clock()-cpu)/CLOCKS_PER_SEC/elapsed
                 <<"}"<<std::endl;
    }
    idleCheck(app,wait);
}

void animationCheck(App& app,InputWait& wait) {
    app.automatic=false;
    auto trial=[&](int index) {
        auto first=app.screen.presents;
        auto start=SDL_GetTicks();
        auto cpu=std::clock();
        if (index>=0) {
            app.play(index);
            app.flush();
        }
        while (!app.quit) {
            if (index>=0) {
                if (scanWait(SDL_GetTicks())<0) break;
                app.pump(wait);
            } else {
                int left=5000-int(SDL_GetTicks()-start);
                if (left<=0) break;
                app.pump(wait,left);
            }
        }
        auto elapsed=SDL_GetTicks()-start;
        auto frames=app.screen.presents-first;
        check(!app.quit && elapsed>0,"Interrupted animation check");
        std::cout<<"{\"target_fps\":"<<(index<0?0:index==0?5:index==1?15:30)
                 <<",\"elapsed_ms\":"<<elapsed<<",\"presents\":"<<frames
                 <<",\"cpu_pct\":"<<100000.0*(std::clock()-cpu)/CLOCKS_PER_SEC/elapsed
                 <<"}"<<std::endl;
    };
    for (int i:{-1,0,1,2,-1}) trial(i);
}
void benchmark(App& app) {
    auto& d=app.screen;
    constexpr int N=300;
    std::array<double,N> stages[4];
    double total=0;
    int w,h,sync=-1;
    require(SDL_GetRenderOutputSize(d.output(),&w,&h));
    SDL_GetRenderVSync(d.output(),&sync);
    for (int i=-30;i<N;++i) {
        SDL_PumpEvents();
        auto a=SDL_GetTicksNS();
        app.render(int(Key::right));
        auto b=SDL_GetTicksNS();
        d.upload(app.pixels);
        auto c=SDL_GetTicksNS();
        d.compose();
        auto e=SDL_GetTicksNS();
        d.present();
        auto f=SDL_GetTicksNS();
        if (i<0) continue;
        stages[0][i]=(b-a)/1000.;
        stages[1][i]=(c-b)/1000.;
        stages[2][i]=(e-c)/1000.;
        stages[3][i]=(f-e)/1000.;
        total+=(f-a)/1e9;
    }
    auto mode=SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(d.handle()));
    std::cout<<"{\n  \"driver\": \""<<SDL_GetCurrentVideoDriver()<<"\", \"renderer\": \""
             <<SDL_GetRendererName(d.output())<<"\", \"sdl_version\": "<<SDL_GetVersion()
             <<",\n  \"output\": ["<<w<<","<<h<<"], \"vsync\": "<<sync
             <<", \"reported_hz\": "<<(mode?mode->refresh_rate:0)
             <<",\n  \"samples\": "<<N<<", \"warmup\": 30, \"displayed_fps\": null,"
             <<"\n  \"workload\": \"receiver navigation\", \"pipeline_frames_per_second\": "<<N/total;
#ifdef __linux__
    rusage usage{};
    if (!getrusage(RUSAGE_SELF,&usage)) std::cout<<", \"peak_rss_kib\": "<<usage.ru_maxrss;
#endif
    int j=0;
    for (auto name : {"render","upload","compose","present"}) {
        auto& values=stages[j++];
        std::sort(values.begin(),values.end());
        std::cout<<",\n  \""<<name<<"\": {\"median_us\": "<<(values[149]+values[150])/2
                 <<", \"p95_us\": "<<values[284]<<"}";
    }
    std::cout<<"\n}\n";
}

int run(int argc,char** argv) {
    bool flight=false, flightTest=false, openEditor=false;
    bool animate=false,inputWait=false,full=false,testing=false,bench=false,idle=false,sync=true;
    int scale=1,budget=25,gameBudget=85;
    bool adaptiveTest=false,partial=true;
    for (int i=1;i<argc;++i) {
        std::string arg=argv[i];
        if (arg=="--fullscreen") full=true;
        else if (arg=="--editor") openEditor=true;
        else if (arg=="--rescue") flight=true;
        else if (arg=="--rescue-check") flightTest=true;
        else if (arg=="--partial") partial=true;
        else if (arg=="--full") partial=false;
        else if (arg=="--input-wait") inputWait=true;
        else if (arg=="--test") testing=true;
        else if (arg=="--idle-check") idle=true;
        else if (arg=="--adaptive-check") adaptiveTest=true;
        else if (arg=="--cpu-budget" || arg=="--game-cpu-budget") {
            if (++i>=argc) throw std::runtime_error("Missing CPU budget");
            std::size_t consumed=0;
            int& target=arg=="--game-cpu-budget" ? gameBudget : budget;
            target=std::stoi(argv[i],&consumed);
            check(!argv[i][consumed] && target>=1 && target<=100,"Expected a CPU budget of 1 to 100");
        }
        else if (arg=="--animation-check") animate=true;
        else if (arg=="--benchmark") bench=true;
        else if (arg=="--no-vsync") sync=false;
        else if (arg=="--2x") scale=2;
        else {
            std::cout<<"showroom [--editor] [--fullscreen] [--2x] [--no-vsync] [--input-wait] [--partial | --full] [--cpu-budget PCT] [--game-cpu-budget PCT] [--rescue | --rescue-check | --adaptive-check | --test | --benchmark | --idle-check | --animation-check]\n"
                     <<"1-7 scenes, 8 Sound Rescue, 9 editor, T palette, C crosshair, F9 blank, F11 fullscreen, Esc exit\n";
            return arg=="--help"?0:2;
        }
    }
    require(SDL_Init(SDL_INIT_VIDEO));
    Display display("Amber8",W,H,scale,full,sync && !testing && !bench);
    InputWait wait(inputWait);
    App app{display};
    app.partial=partial;
    partialScans(partial);
    app.controller=amber8::AdaptiveRate(budget,refreshLimit(display));
    if (openEditor && !testing && !bench && !idle && !animate && !adaptiveTest) app.page=App::editorPage;
    app.title();
    app.render();
    app.flush();
    if (flight || flightTest) rescue::run(display,wait,gameBudget,refreshLimit(display),partial,flightTest);
    else if (testing) test(app);
    else if (bench) benchmark(app);
    else if (idle) idleCheck(app,wait);
    else if (adaptiveTest) adaptiveCheck(app,wait);
    else if (animate) animationCheck(app,wait);
    else while (!app.quit) {
        app.pump(wait);
        if (app.rescueRequested && !app.quit) {
            app.rescueRequested=false;
            stopScan();
            if (!rescue::run(display,wait,gameBudget,refreshLimit(display),partial,false)) break;
            app.page=0;
            app.title();
            app.render();
            showroomCanvas().invalidate();
            app.flush();
        }
    }
    return 0;
}
}
int main(int argc,char** argv) {
    int result=1;
    try { result=run(argc,argv); }
    catch (const std::exception& e) { std::cerr<<"Amber8: "<<e.what()<<"\n"; }
    SDL_Quit();
    return result;
}
