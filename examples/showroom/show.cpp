#include "show.hpp"
#include <amber8/pixel_editor.hpp>
#include <amber8/animation.hpp>
#include "spectrum.hpp"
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
ScanDamage damage{};
unsigned lastMs=0;
int lastFps=0;
demo::Receiver receiver;
Radio radio;
int active = -1;
Menu<6> list{std::array<Item,6>{{{"VOLUME"},{"SQUELCH"},{"BALANCE"},{"GAIN"},{"FILTER"},{"OUTPUT"}}}};
int levels[] = {72,38,50,88,64,22};
char sample[193] = "Amber8 / Radio 145.5 MHz";
int zoom = 4;
bool edited = false;

void specimen() {
    Theme t = receiver.themes[receiver.palette];
    canvas.clear(t.paper);
    using font::Weight;
    for (auto weight : {Weight::Regular,Weight::Bold}) {
        bool bold = weight == Weight::Bold;
        int y = bold ? 72 : 0;
        canvas.text(bold ? "BOLD" : "REGULAR",24,y+7,1,t.muted);
        canvas.text(sample,24,y+20,zoom,weight,t.accent);
        canvas.rect(24,y+69,592,2,t.track);

        int x = bold ? 340 : 24;
        canvas.text(bold ? "BOLD" : "REGULAR",x,160,2,weight,t.accent);
        canvas.text("ABCDEFGHIJKLM",x,191,2,weight,t.text,1,false,3);
        canvas.text("NOPQRSTUVWXYZ",x,212,2,weight,t.text,1,false,3);
        canvas.text("abcdefghijklm",x,239,2,weight,t.text,1,false,3);
        canvas.text("nopqrstuvwxyz",x,260,2,weight,t.text,1,false,3);
        canvas.text("0123456789  0O 1Il 5S 8B",x,289,2,weight,t.accent);
        canvas.text(R"SYM(!"#$%&'()*+,-./:;<=>?@[\]^_`{|}~)SYM",x,319,1,weight,t.text);
        canvas.text("The quick brown fox jumps over the lazy dog.",x,337,1,weight,t.text);
    }
    canvas.rect(319,158,2,188,t.track);
}

void widgets() {
    Theme t = receiver.themes[receiver.palette];
    Widgets w{canvas,t};
    canvas.clear(t.paper);
    canvas.text("AUDIO MATRIX", 30,26,3,t.accent);
    canvas.rect(30,68,580,2,t.track);
    list.list(w,30,95,160);
    for (int i=0; i<6; ++i) {
        w.meter(218,103+i*34,320,levels[i]);
        w.toggle(570,99+i*34,levels[i]>0);
    }
    canvas.text("ARROWS MOVE    ENTER ADJUST    SPACE MUTE",30,322,2,t.muted);
}
}

void partialScans(bool enabled) { partial=enabled; }
const ScanDamage& scanDamage() { return damage; }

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

extern "C" void setSample(const char* value) {
    std::size_t n = std::min(std::string_view(value).size(), sizeof(sample)-1);
    std::copy_n(value, n, sample);
    sample[n] = 0;
    edited = true;
}
extern "C" const unsigned char* initialSprite() { return artwork::star3.data.data(); }
extern "C" unsigned swatch(int i) { return amber8::ramp(receiver.themes[receiver.palette].accent)[i&7]; }
extern "C" void setSprite(const unsigned char* bytes) {
    std::copy_n(bytes,art::custom.data.size(),art::custom.data.begin());
    art::changed=true;
}
extern "C" int palette() { return receiver.palette; }
extern "C" int selected() { return int(receiver.menu.selected()); }
const std::uint32_t* drawEditor(const amber8::PixelEditor& editor,int theme,const char* status) {
    active=-1; // Force a full repaint when returning to a comparison or other scene.
    if (theme>=0 && theme<3) receiver.palette=theme;
    editor.draw(canvas,receiver.themes[receiver.palette],status);
    return canvas.data();
}

// Scenes 0..2 are interactive examples. The test-only build adds two pinned scenes.
// Key -1 polls without input. Palette -1 keeps the current theme.
extern "C" const std::uint32_t* step(int scene, int key, int theme) {
    damage.count=0;
    bool changed = active != scene;
    active = scene;
    if (theme >= 0 && theme < 3 && receiver.palette != theme) {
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
            auto action = list.press(Key(key));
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
        canvas.clear(themeColor.paper);
        for (int i=0; i<int(std::size(font::symbols)); ++i) {
            auto s = font::symbols[i];
            int x = (i%20)*32+16-s.width, y = (i/20)*30+15-s.height;
            canvas.text(font::catalog[i],x,y,2,themeColor.accent);
        }
    } else if (scene == 7) {
        if (!changed && !art::changed) return nullptr;
        art::draw(canvas,receiver.themes[receiver.palette].accent);
        art::changed=false;
    } else if (scene == 8) {
        if (!changed && !scanDirty) return nullptr;
        auto t=receiver.themes[receiver.palette];
        if (partial && !changed && positionMs>lastMs && positionMs<demo::scanDuration)
            demo::updateSpectrum(canvas,t,lastMs,positionMs,lastFps,scanFps,damage);
        else
            demo::spectrum(canvas,t,positionMs,scanFps,adaptive);
        lastMs=positionMs;
        lastFps=scanFps;
        scanDirty=false;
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
