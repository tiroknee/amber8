#pragma once
#include <amber8/widgets.hpp>
#include <string>

namespace demo::reading {
using namespace amber8;

inline void terminalText(Surface& c,int x,int y,std::string_view text,int scale,Color ink) {
    auto face=font::Font::open(font::Face::Terminal,12*scale);
    if (!face) return;
    TextStyle style;
    style.font=&face.value();
    style.color=ink;
    c.text(text,Point{x,y},style);
}

// Synthetic radio traffic. Faces live through preparation only.
inline void specimen(Canvas& c,WidgetStyle theme,int size=21,int weight=450,
                     std::string_view sample={},int leading=1) {
    c.clear(theme.background);
    auto terminal=font::Font::open(font::Face::Terminal,24);
    auto reading=font::Font::open(weight==650 ? font::Face::Next650 :
                                weight==400 ? font::Face::Next400 : font::Face::Next450,size);
    auto mono=font::Font::open(font::Face::Mono520,17);
    if (!terminal || !reading || !mono) {
        c.text("Font unavailable",Point{16,16},TextStyle{Scale{2},theme.foreground});
        return;
    }
    constexpr std::string_view passage=
        "The morning is quiet. The radio listened while you slept. "
        "A few messages wait. Read them when you are ready.";
    if (sample.empty()) sample=passage;
    auto heading=TextStyle{Scale{2},theme.accent};
    c.text("TERMINAL / READING FONTS",Point{16,12},heading);
    c.rect({16,36,608,2},theme.track);
    c.text("ANAKRON / 24 PX",Point{16,48},heading);
    c.text("NEXT "+std::to_string(weight)+" / "+std::to_string(size)+" PX",Point{332,48},heading);
    c.rect({316,45,2,229},theme.track);
    TextStyle body;
    body.font=&terminal.value();
    body.color=theme.foreground;
    body.wrap=TextWrap::Word;
    body.overflow=TextOverflow::Ellipsis;
    body.lineSpacing=LineSpacing{4};
    body.sixteenTones=true;
    c.text(sample,Rect{16,74,292,200},body);
    body.font=&reading.value();
    body.lineSpacing=LineSpacing{leading};
    c.text(sample,Rect{332,74,292,200},body);
    c.rect({16,281,608,2},theme.track);
    c.text("MONO 520 / 17 PX",Point{16,291},heading);
    c.text("PIXEL / NATIVE GRID",Point{332,291},heading);
    constexpr std::string_view status="Relay 07:30 | O0 I1l 5S B8";
    body.font=&mono.value();
    c.text(status,Point{16,309},body);
    c.text(status,Point{332,313},TextStyle{Scale{1},theme.foreground});
    c.rect({16,333,608,2},theme.track);
    c.text("640x360 LOGICAL PIXELS  /  SDL3_TTF  /  16 TONES",Point{16,342},
           TextStyle{Scale{1},theme.muted});
}
}
