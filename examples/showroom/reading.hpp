#pragma once
#include <amber8/widgets.hpp>
#include "reading/glyphs.hpp"
#include "reading/terminal_glyphs.hpp"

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
    constexpr int leading=28;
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

// Fixed 8x12 strike with exact integer magnification. No resampling.
inline const std::uint8_t* terminalGlyph(char ch) {
    const auto code=static_cast<unsigned char>(ch);
    return terminalGlyphs[(code>=32&&code<=126?code:'?')-32];
}
inline void terminalText(Surface& c, int x, int y, std::string_view text, int scale, Color ink) {
    for(char ch:text) {
        const auto* rows=terminalGlyph(ch);
        for(int row=0;row<12;++row) {
            for(int col=0;col<8;) {
                if(!(rows[row]&(0x80>>col))) {++col; continue;}
                int start=col++;
                while(col<8&&(rows[row]&(0x80>>col))) ++col;
                c.rect({x+start*scale,y+row*scale,(col-start)*scale,scale},ink);
            }
        }
        x+=8*scale;
    }
}
inline void terminalParagraph(CanvasView& c,std::string_view text,int scale,Color ink) {
    int x=0,y=0;
    const int advance=8*scale, leading=14*scale;
    while(!text.empty()&&y+12*scale<=c.height()) {
        auto end=text.find(' ');
        auto word=text.substr(0,end);
        if(x&&x+int(word.size())*advance>c.width()) {x=0;y+=leading;}
        for(char ch:word) {
            if(x+advance>c.width()) {x=0;y+=leading;}
            if(y+12*scale>c.height()) return;
            terminalText(c,x,y,std::string_view(&ch,1),scale,ink);
            x+=advance;
        }
        if(end==std::string_view::npos) break;
        text.remove_prefix(end+1);
        x+=advance;
    }
}

inline void specimen(Canvas& c,WidgetStyle theme) {
    constexpr std::string_view passage=
        "The morning is quiet. The radio listened while you slept. "
        "A few messages wait. Read them when you are ready.";
    c.clear(theme.background);
    c.text("TERMINAL / READING FONTS",Point{16,12},TextStyle{Scale{2},theme.accent});
    c.rect({16,36,608,2},theme.track);
    c.text("8x12 TERMINAL / 2X",Point{16,48},TextStyle{Scale{2},theme.accent});
    c.text("ATKINSON NEXT / 19 PX",Point{332,48},TextStyle{Scale{2},theme.accent});
    c.rect({316,45,2,229},theme.track);
    auto left=c.region({16,74,292,200});
    terminalParagraph(left,passage,2,theme.foreground);
    auto right=c.region({332,76,292,198});
    paragraph(right,passage,toneRamp(theme.background,theme.foreground));
    c.rect({16,281,608,2},theme.track);
    c.text("8x12 AT 1X",Point{16,291},TextStyle{Scale{1},theme.accent});
    c.text("5x7 AT 1X (DENSE STATUS)",Point{332,291},TextStyle{Scale{1},theme.accent});
    constexpr std::string_view status="Relay 07:30 | O0 I1l 5S B8";
    terminalText(c,16,307,status,1,theme.foreground);
    c.text(status,Point{332,309},TextStyle{Scale{1},theme.foreground});
    c.rect({16,328,608,2},theme.track);
    c.text("MATCHED X-HEIGHT / 640x360 LOGICAL PIXELS",Point{16,339},TextStyle{Scale{1},theme.muted});
}
}
