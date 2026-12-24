#include "show.hpp"
#ifdef __EMSCRIPTEN__
#include "web/input.hpp"
#endif
#include <amber8/viewport.hpp>
#include <amber8/text_input.hpp>
#include "../pixelart/pixel_editor.hpp"
#include <amber8/animation.hpp>
#include "spectrum.hpp"
#include "reading.hpp"
#include "../pixelart/comparison.hpp"
#include "../radio/receiver.hpp"
#include "../radio/rnet.hpp"
#ifdef ORACLE
#include <cstdio>
#include "controller.hpp"
#endif

namespace {
using namespace amber8;
Canvas canvas;
Animation animation;
unsigned positionMs=0;
int scanFps=30;
bool adaptive=false;
constexpr int rates[]={5,15,30};
bool scanDirty=true, partial=false;
unsigned lastMs=0;
int lastFps=0;
demo::Receiver receiver;
Radio radio;
int active = -1;
Menu<6> list{std::array<Item,6>{{{"VOLUME"},{"SQUELCH"},{"BALANCE"},{"GAIN"},{"FILTER"},{"OUTPUT"}}}};
int levels[] = {72,38,50,88,64,22};
static char readingSample[512]{};
static int readingSize=21,readingWeight=450,readingLeading=1;
static bool readingDirty=false;
extern "C" void setReading(const char* value,int size,int weight,int leading) {
    readingSample[0]=0;
    TextInput field{readingSample,sizeof readingSample};
    if (value) field.handle(TextEvent{value});
    readingSize=std::clamp(size,12,32);
    readingWeight=weight==400 || weight==650 ? weight : 450;
    readingLeading=std::clamp(leading,0,12);
    readingDirty=true;
}
char sample[193] = "Amber8 / Radio 145.5 MHz";
int zoom = 4;
bool edited = false;

void specimen() {
    WidgetStyle t = receiver.themes[receiver.palette];
    canvas.clear(t.background);
    using font::Weight;
    for (auto weight : {Weight::Regular,Weight::Bold}) {
        bool bold = weight == Weight::Bold;
        int y = bold ? 72 : 0;
        canvas.text(bold ? "BOLD" : "REGULAR", Point{24, y+7}, TextStyle{Scale{1}, t.muted});
        canvas.text(sample, Point{24, y+20}, TextStyle{Scale{zoom}, t.accent, weight});
        canvas.rect({24,y+69,592,2},t.track);

        int x = bold ? 340 : 24;
        canvas.text(bold ? "BOLD" : "REGULAR", Point{x, 160}, TextStyle{Scale{2}, t.accent, weight});
        TextStyle alphabet{Scale{2}, t.foreground, weight};
        alphabet.spacing = Spacing{3};
        canvas.text("ABCDEFGHIJKLM", Point{x, 191}, alphabet);
        canvas.text("NOPQRSTUVWXYZ", Point{x, 212}, alphabet);
        canvas.text("abcdefghijklm", Point{x, 239}, alphabet);
        canvas.text("nopqrstuvwxyz", Point{x, 260}, alphabet);
        canvas.text("0123456789  0O 1Il 5S 8B", Point{x, 289}, TextStyle{Scale{2}, t.accent, weight});
        canvas.text(R"SYM(!"#$%&'()*+,-./:;<=>?@[\]^_`{|}~)SYM", Point{x, 319}, TextStyle{Scale{1}, t.foreground, weight});
        canvas.text("The quick brown fox jumps over the lazy dog.", Point{x, 337}, TextStyle{Scale{1}, t.foreground, weight});
    }
    canvas.rect({319,158,2,188},t.track);
}

void widgets() {
    const auto& t = receiver.themes[receiver.palette];
    Widgets w{canvas,t};
    canvas.clear(t.background);
    canvas.text("AUDIO MATRIX", Point{30, 26}, TextStyle{Scale{3}, t.accent});
    canvas.rect({30,68,580,2},t.track);
    list.list(w,{30,95,160,204});
    for (int i=0; i<6; ++i) {
        auto row=layout::row({218,95,380,204},i,6);
        w.meter({row.x,row.y+8,320,10}, levels[i]);
        w.toggle({row.x+352,row.y+4}, levels[i]>0);
    }
    canvas.text("ARROWS MOVE    ENTER ADJUST    SPACE MUTE", Point{30, 322}, TextStyle{Scale{2}, t.muted});
}
}

namespace {
demo::Directory directoryState;
bool directoryDirty=false;
}
demo::Directory& directoryDemo() { return directoryState; }
bool directoryEvent(const amber8::Event& event) {
    bool changed=directoryState.handle(event);
    directoryDirty |= changed;
    return changed;
}
#ifdef __EMSCRIPTEN__
extern "C" int directoryKey(const char* name,unsigned mask,int repeat) {
    auto mods=web::modifiers(mask);
    return directoryEvent(amber8::KeyEvent{web::key(name,mods),amber8::KeyAction::Down,mods,bool(repeat)});
}
extern "C" int directoryText(const char* text) { return directoryEvent(amber8::TextEvent{text}); }
extern "C" int directoryPoint(int x,int y,double dy) {
    using namespace amber8;
    if (dy) return directoryEvent(WheelEvent{{x,y},0,dy});
    return directoryEvent(PointerEvent{{x,y},PointerAction::Down,PointerSource::Mouse,Button::Primary});
}
extern "C" int directoryEditing() { return directoryState.searching(); }
#endif

void partialScans(bool enabled) { partial=enabled; }
amber8::Canvas& showroomCanvas() { return canvas; }

extern "C" void playScan(double nowMs,int rate) {
    adaptive=false;
    scanFps=rates[std::clamp(rate,0,2)];
    animation.start(std::uint64_t(nowMs),scanFps,demo::scanDuration);
    scanDirty=animation.tick(std::uint64_t(nowMs),positionMs);
}
void startAdaptiveScan(std::uint64_t now,int fps) {
    adaptive=true;
    scanFps=fps;
    animation.start(now,fps,demo::scanDuration);
    scanDirty=animation.tick(now,positionMs);
}
void retimeScan(std::uint64_t now,int fps) {
    scanFps=fps;
    animation.setRate(now,fps);
}
extern "C" int scanWait(double nowMs) { return animation.waitMs(std::uint64_t(nowMs)); }
extern "C" int advanceScan(double nowMs) {
    if (!animation.tick(std::uint64_t(nowMs),positionMs)) return 0;
    scanDirty=true;
    return 1;
}
extern "C" void stopScan() { animation.stop(); }

static void sampleInput(amber8::TextEvent event) {
    sample[0]=0;
    TextInput field{sample,sizeof sample,TextInputOptions{0,24}};
    field.handle(event);
    edited = true;
}
extern "C" void setSample(const char* value) { sampleInput({value}); }
extern "C" const unsigned char* initialSprite() { return artwork::star3.data.data(); }
amber8::Ramp artworkColors() { return demo::artworkRamp(receiver.themes[receiver.palette]); }
extern "C" unsigned swatch(int i) { return artworkColors()[i&7].value(); }
extern "C" void setSprite(const unsigned char* bytes) {
    std::copy_n(bytes,art::custom.data.size(),art::custom.data.begin());
    art::changed=true;
}
extern "C" int palette() { return receiver.palette; }
extern "C" int selected() { return int(receiver.menu.selected()); }
const std::uint32_t* drawEditor(const amber8::PixelEditor& editor,int theme,const char* status) {
    active=-1; // Force a full repaint when returning to a comparison or other scene.
    if (theme>=0 && theme<demo::themeCount) receiver.palette=theme;
    editor.draw(canvas,receiver.themes[receiver.palette],status);
    return canvas.data();
}

// Scenes 0..2 are interactive examples. The test-only build adds two pinned scenes.
// Key -1 polls without input. Palette -1 keeps the current theme.
extern "C" const std::uint32_t* step(int scene, int key, int theme) {
    bool changed = active != scene;
    active = scene;
    if (theme >= 0 && theme < demo::themeCount && receiver.palette != theme) {
        receiver.palette = theme;
        changed = true;
    }
    bool input = key >= 0 && key <= int(Key::escape);
    if (scene == 0) {
        if (changed) receiver.dirty.invalidate();
        if (input) receiver.press(Key(key));
        return receiver.paint(canvas) ? canvas.data() : nullptr;
    }
    if (scene == 1) {
        if (input) {
            auto action = list.handle(KeyEvent{Key(key),KeyAction::Down});
            changed |= action == Action::moved;
            if (action == Action::activate) {
                int& value = levels[list.selected()];
                int next = Key(key)==Key::space ? (value ? 0 : 50) : (value >= 100 ? 0 : std::min(100,value+10));
                changed |= value != next;
                value = next;
            }
        }
        if (!changed) return nullptr;
        widgets();
    } else if (scene == 2) {
        if (!changed) return nullptr;
        radio.draw(canvas);
    } else if (scene == 5) {
        if (key >= 1 && key <= 4 && zoom != key) { zoom = key; changed = true; }
        if (!changed && !edited) return nullptr;
        edited = false;
        specimen();
#ifdef ORACLE
    } else if (scene == 3 || scene == 4) {
        static runtime::Controller app(8);
        app.ui.prefs.value[lakeside::Animation] = 0;
        app.ui.page = scene == 3 ? lakeside::Menu : lakeside::Lake;
        if (changed || input) app.invalidate();
        auto view = app.render(0,1735732800);
        return view.updated ? view.pixels : nullptr;
#endif
    } else if (scene == 6) {
        if (!changed) return nullptr;
        auto themeColor = receiver.themes[receiver.palette];
        canvas.clear(themeColor.background);
        for (int i=0; i<int(std::size(font::symbols)); ++i) {
            auto s = font::symbols[i];
            int x = (i%20)*32+16-s.width, y = (i/20)*30+15-s.height;
            canvas.text(font::catalog[i], Point{x, y}, TextStyle{Scale{2}, themeColor.accent});
        }
    } else if (scene == 7) {
        if (!changed && !art::changed) return nullptr;
        art::draw(canvas,receiver.themes[receiver.palette]);
        art::changed=false;
    } else if (scene == 8) {
        if (!changed && !scanDirty) return nullptr;
        auto t=receiver.themes[receiver.palette];
        if (partial && !changed && positionMs>lastMs && positionMs<demo::scanDuration)
            demo::updateSpectrum(canvas,t,lastMs,positionMs,lastFps,scanFps);
        else
            demo::spectrum(canvas,t,positionMs,scanFps,adaptive);
        lastMs=positionMs;
        lastFps=scanFps;
        scanDirty=false;
    } else if (scene == 10) {
        if (!changed && !readingDirty) return nullptr;
        readingDirty=false;
        demo::reading::specimen(canvas,receiver.themes[receiver.palette],readingSize,
                                readingWeight,readingSample,readingLeading);
    } else if (scene == 9) {
        if (input) directoryEvent(KeyEvent{Key(key),KeyAction::Down});
        if (!changed && !directoryDirty) return nullptr;
        directoryState.draw(canvas,receiver.themes[receiver.palette]);
        directoryDirty=false;
    } else return nullptr;
    return canvas.data();
}

#ifdef ORACLE
int main() {
    int scene,key,theme;
    while (std::scanf("%d%d%d",&scene,&key,&theme)==3) {
        auto p = step(scene,key,theme);
        std::putchar(p != nullptr);
        if (p) std::fwrite(p,4,640*360,stdout);
    }
}
#endif
