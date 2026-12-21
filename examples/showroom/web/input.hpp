#pragma once
#include <amber8/input.hpp>
#include <amber8/viewport.hpp>
#include <array>

namespace web {
using namespace amber8;
constexpr Size screen{640,360};

inline Modifiers modifiers(unsigned mask) {
    return {bool(mask&1),bool(mask&2),bool(mask&4),bool(mask&8)};
}

inline Key key(std::string_view name, Modifiers mods) {
    if (name=="Tab") return mods.shift ? Key::backTab : Key::tab;
    if (name.size()==1) {
        char c=name.front();
        if (c>='A' && c<='Z') return Key(int(Key::a)+c-'A');
        if (c>='a' && c<='z') return Key(int(Key::a)+c-'a');
        if (c>='0' && c<='9') return Key(int(Key::digit0)+c-'0');
    }
    constexpr std::pair<std::string_view,Key> names[]={
        {"ArrowLeft",Key::left},{"ArrowRight",Key::right},{"ArrowUp",Key::up},{"ArrowDown",Key::down},
        {"Home",Key::home},{"End",Key::end},{"Enter",Key::enter},{" ",Key::space},{"Escape",Key::escape},
        {"Backspace",Key::backspace},{"Delete",Key::deleteKey},{"Insert",Key::insert},
        {"PageUp",Key::pageUp},{"PageDown",Key::pageDown},{"Shift",Key::shift},
        {"Control",Key::control},{"Alt",Key::alt},{"Meta",Key::meta}
    };
    for (auto entry:names) if (entry.first==name) return entry.second;
    return Key::unknown;
}

// The DOM owns focus and default scrolling. Only navigation and inspection
// are routed to the showroom, leaving Tab available for browser navigation.
inline int route(const Event& event) {
    if (auto k=std::get_if<KeyEvent>(&event)) {
        if (k->action==KeyAction::Up || k->key==Key::tab || k->key==Key::backTab ||
            k->key>Key::escape) return -1;
        return int(k->key);
    }
    if (auto p=std::get_if<PointerEvent>(&event)) {
        if (p->action==PointerAction::Cancel) return -1;
        return p->position.y*screen.width+p->position.x;
    }
    if (auto w=std::get_if<WheelEvent>(&event)) return w->position.y*screen.width+w->position.x;
    return -1;
}

extern "C" const int* webBounds(int width,int height) {
    static std::array<int,4> bounds;
    auto r=Viewport::fit(screen,{width,height}).bounds;
    bounds={r.x,r.y,r.width,r.height};
    return bounds.data();
}
extern "C" int webKey(const char* name,int down,unsigned mask,int repeat) {
    auto mods=modifiers(mask);
    return route(KeyEvent{key(name,mods),down ? KeyAction::Down : KeyAction::Up,mods,bool(repeat)});
}

extern "C" int webPointer(int width,int height,double x,double y,int action,int source,
                          int button,unsigned id,unsigned mask,double dx,double dy,int unit) {
    auto p=Viewport::fit(screen,{width,height}).map(x,y);
    if (!p) return -1;
    if (action==5) {
        auto units=unit==0 ? WheelUnit::Pixels : unit==2 ? WheelUnit::Pages : WheelUnit::Steps;
        return route(WheelEvent{*p,dx,dy,units,modifiers(mask)});
    }
    if (action<0 || action>4 || source<0 || source>2) return -1;
    auto b=button==0 ? Button::Primary : button==1 ? Button::Middle :
           button==2 ? Button::Secondary : Button::None;
    return route(PointerEvent{*p,PointerAction(action),PointerSource(source),b,id,modifiers(mask)});
}
}
