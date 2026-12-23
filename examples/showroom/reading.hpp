#pragma once
#include <amber8/widgets.hpp>
#include "reading/glyphs.hpp"

namespace demo::reading {
using namespace amber8;

// The specimen's atlas has coverage levels 0..15 and integer glyph bearings
// and advances. No TrueType parsing, dynamic allocation or font files at runtime.
inline const Glyph& glyph(char ch) {
    auto code=static_cast<unsigned char>(ch);
    return glyphs[(code>=32&&code<=126?code:'?')-32];
}
inline void drawGlyph(Surface& c, int x, int baseline, char ch,const ToneRamp& tones) {
    const auto& g=glyph(ch);
    for(int row=0;row<g.height;++row) {
        auto level=[&](int col) {
            unsigned i=row*g.width+col;
            return (coverage[g.offset+i/2]>>(4*(i%2)))&15;
        };
        for(int col=0;col<g.width;) {
            auto ink=level(col);
            int start=col++;
            if(!ink) continue;
            while(col<g.width && level(col)==ink) ++col;
            c.rect({x+g.left+start,baseline+g.top+row,col-start,1},tones[ink]);
        }
    }
}
inline void paragraph(CanvasView& c,std::string_view text,const ToneRamp& tones) {
    int x=0,baseline=18;
    constexpr int leading=23;
    while(!text.empty()&&baseline<c.height()) {
        auto end=text.find(' ');
        auto word=text.substr(0,end);
        int width=0;
        for(char ch:word) width+=glyph(ch).advance;
        if(x&&x+width>c.width()) {x=0;baseline+=leading;}
        if(baseline>=c.height()) break;
        for(char ch:word) {
            const auto& g=glyph(ch);
            if(x&&x+g.advance>c.width()) {x=0;baseline+=leading;}
            if(baseline>=c.height()) break;
            drawGlyph(c,x,baseline,ch,tones);
            x+=g.advance;
        }
        if(end==std::string_view::npos) break;
        text.remove_prefix(end+1);
        x+=glyph(' ').advance;
    }
}

inline void specimen(Canvas& c,WidgetStyle theme) {
    constexpr std::string_view passage=
        "The morning is quiet. The radio listened while you slept. "
        "A few messages wait in the inbox. Read them when you are ready. "
        "No noise and no screen demanding your attention.";
    c.clear(theme.background);
    c.text("READING / FONT COMPARISON",Point{16,12},TextStyle{Scale{2},theme.accent});
    c.rect({16,36,608,2},theme.track);
    c.text("AMBER8 5x7 / 2X",Point{16,48},TextStyle{Scale{2},theme.accent});
    c.text("ATKINSON NEXT / 19 PX",Point{332,48},TextStyle{Scale{2},theme.accent});
    c.rect({316,45,2,265},theme.track);
    TextStyle standard{Scale{2},theme.foreground};
    standard.wrap=TextWrap::Word;
    standard.lineSpacing=LineSpacing{9};
    c.text(passage,Rect{16,77,286,232},standard);
    auto right=c.region({332,74,292,240});
    paragraph(right,passage,toneRamp(theme.background,theme.foreground));
    c.rect({16,317,608,2},theme.track);
    c.text("SAME TEXT / SAME CANVAS / 4-BIT COVERAGE",Point{16,331},TextStyle{Scale{2},theme.muted});
}
}
