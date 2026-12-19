#include "../examples/receiver.hpp"
#include "../examples/rnet.hpp"
#ifndef __EMSCRIPTEN__
#include <cstdio>
#endif
#ifdef ORACLE
#include "controller.hpp"
#endif

namespace {
using namespace amber8;
Canvas canvas;
demo::Receiver receiver;
Radio radio;
int active = -1;
Menu<6> list{std::array<Item,6>{{{"VOLUME"},{"SQUELCH"},{"BALANCE"},{"GAIN"},{"FILTER"},{"OUTPUT"}}}};
int levels[] = {72,38,50,88,64,22};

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

extern "C" int palette() { return receiver.palette; }
extern "C" int selected() { return int(receiver.menu.selected()); }
// Scenes 0..2 are interactive examples. The test-only build adds two pinned scenes.
// Key -1 polls without input. Palette -1 keeps the current theme.
extern "C" const std::uint32_t* step(int scene, int key, int theme) {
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
#ifdef ORACLE
    } else if (scene == 3 || scene == 4) {
        static runtime::Controller app(8);
        app.ui.prefs.value[lakeside::Animation] = 0;
        app.ui.page = scene == 3 ? lakeside::Menu : lakeside::Lake;
        if (changed || input) app.invalidate();
        auto view = app.render(0,1735732800);
        return view.updated ? view.pixels : nullptr;
#endif
    } else return nullptr;
    return canvas.data();
}

#ifndef __EMSCRIPTEN__
int main() {
    int scene,key,theme;
    while (std::scanf("%d%d%d",&scene,&key,&theme)==3) {
        auto p = step(scene,key,theme);
        std::putchar(p != nullptr);
        if (p) std::fwrite(p,4,640*360,stdout);
    }
}
#endif
