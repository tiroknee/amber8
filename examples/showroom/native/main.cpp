#include <ctime>
#include <filesystem>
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
constexpr int scenes[]={0,1,2,5,6,7,8,-1,9,10};
constexpr const char* names[]={"Receiver","Widgets","Reference","Font","Symbols","Pixel art","Spectrum","Pixel editor","Directory","Reading"};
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
        if (now-sampleStart<Uint64(controller.goals().sampleIntervalMs) || scanWait(now)<0) return;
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

    static constexpr int editorPage=7, directoryPage=8, readingPage=9;
    demo::Editor editor{artwork::star3};
    const char* status="";

    void edit(demo::Edit cmd) {
        using E=demo::Edit;
        status="";
        if (cmd==E::save || cmd==E::load || cmd==E::header) {
            auto dir=SDL_GetPrefPath("tiroknee","Amber8");
            status=demo::storeIcon(editor,cmd,dir?dir:"",artworkColors());
            SDL_free(dir);
        } else editor.apply(cmd);
        render();
    }
    std::optional<amber8::Event> translateInput(const SDL_Event& e) {
        int w,h,ww,wh;
        require(SDL_GetRenderOutputSize(screen.output(),&w,&h));
        require(SDL_GetWindowSize(screen.handle(),&ww,&wh));
        return input(e,{W,H},{w,h},{ww,wh},SDL_GetModState());
    }
    std::optional<amber8::PointerEvent> stroke;
    void endStroke() {
        editor.endStroke();
        stroke.reset();
    }
    void directoryInput(const amber8::Event& event) {
        bool editing=directoryDemo().searching();
        if (!directoryEvent(event)) return;
        if (editing!=directoryDemo().searching()) {
            if (editing) require(SDL_StopTextInput(screen.handle()));
            else require(SDL_StartTextInput(screen.handle()));
        }
        render();
    }
    void pointerInput(const amber8::PointerEvent& event) {
        using A=amber8::PointerAction;
        using B=amber8::Button;
        if (stroke && (event.id!=stroke->id || event.source!=stroke->source)) return;
        if (event.action==A::Up || event.action==A::Cancel) { endStroke(); return; }
        if (hidden) return;
        if (asleep) { if (event.action==A::Down) wake(); return; }
        auto p=event.position;
        if (event.action==A::Down) {
            if (page!=editorPage || (event.button!=B::Primary && event.button!=B::Secondary)) return;
            stroke=event;
            auto cmd=editor.press(p.x,p.y,event.button==B::Secondary);
            if (cmd==demo::Edit::none) { status=""; render(); }
            else edit(cmd);
        } else {
            if (stroke && page==editorPage && event.action==A::Drag && editor.drag(p.x,p.y)) render();
            if (cursor && (pointer.x!=p.x || pointer.y!=p.y)) {pointer={p.x,p.y}; refresh=true;}
        }
    }
    void title() {
        std::string text=std::string("Amber8 / ")+names[page]+"    1-7 Scenes    8 Sound Rescue    9 Editor    0 Directory    R Reading    T Theme    F11 Fullscreen    F9 Sleep    Esc Exit";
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
            canvas.present([&](const std::uint32_t* data, const amber8::DirtyRegions& regions) {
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
    void key(SDL_Keycode k,SDL_Keymod mods,const amber8::KeyEvent& event) {
        if (event.action!=amber8::KeyAction::Down) return;
        bool repeat=event.repeat;
        if (asleep) { if (!repeat) wake(); return; }
        if (hidden) return;
        if (page==directoryPage && k!=SDLK_F9 && k!=SDLK_F11) {
            if (directoryDemo().searching() || k==SDLK_RETURN || k==SDLK_KP_ENTER ||
                k==SDLK_UP || k==SDLK_DOWN || k==SDLK_HOME || k==SDLK_END ||
                k==SDLK_PAGEUP || k==SDLK_PAGEDOWN) {
                directoryInput(event);
                return;
            }
        }
        if (repeat && k!=SDLK_LEFT && k!=SDLK_RIGHT && k!=SDLK_DOWN && k!=SDLK_UP) return;
        if (page==editorPage) endStroke();
        if (k==SDLK_ESCAPE || k==SDLK_Q) quit=true;
        else if (k==SDLK_F9) sleep();
        else if (k==SDLK_F11) {
            auto w=screen.handle();
            require(SDL_SetWindowFullscreen(w,!(SDL_GetWindowFlags(w)&SDL_WINDOW_FULLSCREEN)));
            refresh=true;
        } else if (k==SDLK_0) {
            stopScan();
            page=directoryPage;
            title();
            render();
        } else if (k==SDLK_R && page!=editorPage) {
            stopScan();
            page=readingPage;
            title();
            render();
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
        } else if (k==SDLK_T && page!=2) render(-1,(palette()+1)%demo::themeCount);
        else if (k==SDLK_C) { cursor=!cursor; refresh=true; }
        else if (page==editorPage) {
            auto cmd=demo::editorKey(k,mods);
            if (cmd!=demo::Edit::none) edit(cmd);
        }
        else if (page==6) {
            if (k==SDLK_SPACE) play(rate);
            else if (k==SDLK_A) {
                automatic=true;
                auto goals=controller.goals();
                goals.maxFPS=std::min(60,refreshLimit(screen));
                controller=amber8::AdaptiveRate{goals};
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
            if (event.key<=Key::escape) render(int(event.key));
        }
    }
    void event(const SDL_Event& e) {
        switch (e.type) {
        case SDL_EVENT_QUIT: case SDL_EVENT_WINDOW_CLOSE_REQUESTED: quit=true; break;
        case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP: case SDL_EVENT_TEXT_INPUT:
        case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_BUTTON_UP:
        case SDL_EVENT_MOUSE_MOTION: case SDL_EVENT_MOUSE_WHEEL:
        case SDL_EVENT_FINGER_DOWN: case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_MOTION: case SDL_EVENT_FINGER_CANCELED:
            if (auto translated=translateInput(e)) {
                if (auto k=std::get_if<amber8::KeyEvent>(&*translated)) key(e.key.key,e.key.mod,*k);
                else if (page==directoryPage && !hidden && !asleep &&
                         (e.type!=SDL_EVENT_MOUSE_MOTION || !cursor)) directoryInput(*translated);
                else if (auto p=std::get_if<amber8::PointerEvent>(&*translated)) pointerInput(*p);
            }
            break;
        case SDL_EVENT_WINDOW_MINIMIZED: case SDL_EVENT_WINDOW_HIDDEN:
        case SDL_EVENT_DID_ENTER_BACKGROUND: endStroke(); hidden=true; break;
        case SDL_EVENT_WINDOW_RESTORED: case SDL_EVENT_WINDOW_SHOWN:
        case SDL_EVENT_DID_ENTER_FOREGROUND: hidden=false; sampleStart=0; refresh=true; break;
        case SDL_EVENT_WINDOW_EXPOSED: case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        case SDL_EVENT_WINDOW_RESIZED: refresh=true; break;
        case SDL_EVENT_RENDER_DEVICE_RESET: screen.reset(); showroomCanvas().invalidate(); break;
        case SDL_EVENT_RENDER_TARGETS_RESET: showroomCanvas().invalidate(); break;
        case SDL_EVENT_RENDER_DEVICE_LOST: throw std::runtime_error("SDL renderer lost");
        case SDL_EVENT_WINDOW_FOCUS_LOST: endStroke(); break;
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

// Capture logical RGB only after verifying every pixel of the scaled SDL target.
void tour(App& app,const std::filesystem::path& folder) {
    check(std::filesystem::create_directory(folder),"Tour needs a new output directory");
    auto send=[&](SDL_Keycode key) {
        SDL_Event e{};
        e.type=SDL_EVENT_KEY_DOWN;
        e.key.key=key;
        app.event(e);
        app.flush();
    };
    auto capture=[&](const char* name) {
        app.flush();
        verifyPixels(app);
        app.screen.present();
        auto path=folder/(std::string(name)+".bmp");
        std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> frame(
            SDL_CreateSurfaceFrom(W,H,SDL_PIXELFORMAT_XRGB8888,showroomCanvas().data(),W*4),SDL_DestroySurface);
        require(frame && SDL_SaveBMP(frame.get(),path.string().c_str()));
        std::cout<<name<<" readback passed"<<std::endl;
        SDL_Delay(500);
    };
    int w,h;
    require(SDL_GetRenderOutputSize(app.screen.output(),&w,&h));
    std::cout<<SDL_GetCurrentVideoDriver()<<" / "<<SDL_GetRendererName(app.screen.output())
             <<" "<<w<<"x"<<h<<" fullscreen="<<bool(SDL_GetWindowFlags(app.screen.handle())&SDL_WINDOW_FULLSCREEN)<<std::endl;
    capture("receiver");
    send(SDLK_RIGHT);
    send(SDLK_RETURN);
    check(selected()==1,"Receiver selection");
    send(SDLK_F9);
    check(app.asleep,"Sleep");
    send(SDLK_LEFT);
    check(!app.asleep && selected()==1,"Wake must consume the first key");
    capture("wake");
    send(SDLK_2);
    send(SDLK_DOWN);
    send(SDLK_SPACE);
    capture("widgets");
    send(SDLK_3);
    capture("reference");
    send(SDLK_4);
    capture("type");
    send(SDLK_5);
    capture("symbols");
    send(SDLK_6);
    capture("art");
    send(SDLK_7);
    if (advanceScan(SDL_GetTicks()+5200)) app.render();
    capture("spectrum");
    send(SDLK_9);
    capture("editor");
    send(SDLK_0);
    capture("directory");
    send(SDLK_RETURN);
    SDL_Event e{};
    e.type=SDL_EVENT_TEXT_INPUT;
    e.text.text="lake";
    app.event(e);
    check(directoryDemo().count()==3,"Search");
    capture("filtered");
    send(SDLK_RETURN);
    send(SDLK_DOWN);
    send(SDLK_PAGEDOWN);
    send(SDLK_T);
    check(directoryDemo().selected()==1 && directoryDemo().offset()==120,"Scroll");
    capture("activity");
    send(SDLK_T);
    capture("ice");
    auto& canvas=showroomCanvas();
    rescue::preview(canvas.data());
    canvas.invalidate();
    capture("rescue");
}

void test(App& app) {
    auto& d=app.screen;
    using namespace amber8;
    SDL_Event sample{};
    auto translateSample=[&] { return input(sample,{W,H},{1366,768},{683,384},SDL_KMOD_CTRL); };
    sample.type=SDL_EVENT_KEY_UP;
    sample.key.key=SDLK_A;
    sample.key.mod=SDL_KMOD_SHIFT;
    auto keyUp=std::get<KeyEvent>(translateSample().value());
    check(keyUp.key==Key::a && keyUp.modifiers.shift && keyUp.action==KeyAction::Up,"Key release");
    sample={};
    sample.type=SDL_EVENT_TEXT_INPUT;
    sample.text.text="é";
    check(std::get<TextEvent>(translateSample().value()).text=="é","Text");
    sample={};
    sample.type=SDL_EVENT_FINGER_MOTION;
    sample.tfinger.x=sample.tfinger.y=.5f;
    sample.tfinger.fingerID=123;
    auto touch=std::get<PointerEvent>(translateSample().value());
    check(touch.position.x==320 && touch.position.y==180 && touch.id==123 &&
          touch.source==PointerSource::Touch && touch.action==PointerAction::Drag,"Touch drag");
    sample.type=SDL_EVENT_FINGER_UP;
    sample.tfinger.x=0;
    check(std::get<PointerEvent>(translateSample().value()).action==PointerAction::Cancel,"Outside release");
    sample={};
    sample.type=SDL_EVENT_MOUSE_WHEEL;
    sample.wheel.mouse_x=21.25f;
    sample.wheel.mouse_y=12;
    sample.wheel.y=1.5f;
    check(!translateSample(),"Fractional letterbox");
    sample.wheel.mouse_x=21.5f;
    auto wheel=std::get<WheelEvent>(translateSample().value());
    check(wheel.position.x==0 && wheel.dy==-1.5 && wheel.modifiers.control,"Wheel");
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
    send(SDL_EVENT_MOUSE_MOTION); // (0,0) is in the letterbox.
    check(d.presents==before+2,"Letterbox moved cursor");
    SDL_Event motion{};
    motion.type=SDL_EVENT_MOUSE_MOTION;
    motion.motion.x=v.x+2;
    motion.motion.y=v.y+4;
    app.event(motion);
    app.flush();
    check(app.pointer.x==1 && app.pointer.y==2,"Scaled cursor");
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
        for (int j=0;j<demo::themeCount;++j) {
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
    send(SDL_EVENT_KEY_DOWN,SDLK_0);
    verifyPixels(app);
    send(SDL_EVENT_KEY_DOWN,SDLK_END);
    check(directoryDemo().selected()==23,"Last station");
    send(SDL_EVENT_KEY_DOWN,SDLK_PAGEDOWN);
    check(directoryDemo().offset()==120,"Activity log");
    send(SDL_EVENT_KEY_DOWN,SDLK_RETURN);
    send(SDL_EVENT_KEY_DOWN,SDLK_Q);
    check(!app.quit && SDL_TextInputActive(d.handle()),"Search owns shortcuts");
    sample={};
    sample.type=SDL_EVENT_TEXT_INPUT;
    sample.text.text="lake";
    app.event(sample);
    app.flush();
    check(directoryDemo().count()==3 && !directoryDemo().offset(),"Directory filter");
    verifyPixels(app);
    sample.text.text="x";
    app.event(sample);
    check(directoryDemo().count()==0,"Empty directory");
    send(SDL_EVENT_KEY_DOWN,SDLK_ESCAPE);
    check(!app.quit && !SDL_TextInputActive(d.handle()),"Leave search");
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
    std::string tourPath;
    bool flight=false, flightTest=false, openEditor=false;
    bool animate=false,inputWait=false,full=false,testing=false,bench=false,idle=false,sync=true;
    int scale=1,budget=25,gameBudget=85;
    bool adaptiveTest=false,partial=true;
    for (int i=1;i<argc;++i) {
        std::string arg=argv[i];
        if (arg=="--fullscreen") full=true;
        else if (arg=="--tour" && i+1<argc) tourPath=argv[++i];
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
            std::cout<<"showroom [--editor] [--fullscreen] [--2x] [--no-vsync] [--input-wait] [--partial | --full] [--cpu-budget PCT] [--game-cpu-budget PCT] [--tour NEW_DIR | --rescue | --rescue-check | --adaptive-check | --test | --benchmark | --idle-check | --animation-check]\n"
                     <<"1-7 scenes, 8 Sound Rescue, 9 editor, 0 directory, R reading, T palette, C crosshair, F9 blank, F11 fullscreen, Esc exit\n";
            return arg=="--help"?0:2;
        }
    }
    require(SDL_Init(SDL_INIT_VIDEO));
    Display display("Amber8",W,H,scale,full,sync && !testing && !bench);
    InputWait wait(inputWait);
    App app{display};
    app.partial=partial;
    partialScans(partial);
    app.controller.configure({double(budget),1,std::min(60,refreshLimit(display))});
    if (openEditor && !testing && !bench && !idle && !animate && !adaptiveTest) app.page=App::editorPage;
    app.title();
    app.render();
    app.flush();
    if (!tourPath.empty()) tour(app,tourPath);
    else if (flight || flightTest) rescue::run(display,wait,gameBudget,refreshLimit(display),partial,flightTest);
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
