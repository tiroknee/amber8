#pragma once
#include "show.hpp"
#include "../radio/styles.hpp"
#include <amber8/sprite.hpp>
#include <amber8/widgets.hpp>

namespace demo {
constexpr unsigned scanDuration = 15000;

inline int scanColumn(unsigned ms) {
    return 96-std::abs(int(ms)*192/3000%192-96);
}

inline int barHeight(int i,unsigned ms,int sweep) {
    int noise=(i*71+int(ms/100)*13+i*i*31)%23;
    int peak=std::max({0,135-std::abs(i-sweep)*20,
                       86-std::abs(i-27)*11,110-std::abs(i-73)*17});
    return 6+noise+peak;
}

inline void drawBar(amber8::Canvas& c,const amber8::ToneRamp& shade,int i,int height) {
    int x=32+i*6;
    c.rect({x,252-height,4,height},shade[4+height/17]);
    c.rect({x,247-height,4,3},shade[15]);
}

inline void rateLabel(amber8::Canvas& c,const amber8::ToneRamp& shade,int fps,
                      bool adaptive,amber8::Color muted) {
    char label[]="00 FPS";
    label[0]=char('0'+fps/10);
    label[1]=char('0'+fps%10);
    if (adaptive) c.text("AUTO", amber8::Point{428, 25}, amber8::TextStyle{amber8::Scale{2}, muted});
    c.text(label, amber8::Point{493, 21}, amber8::TextStyle{amber8::Scale{3}, shade[13]});
}

// Synthetic sweeping receiver. All motion is a function of playback time.
inline void spectrum(amber8::Canvas& c, amber8::WidgetStyle theme, unsigned ms, int fps, bool adaptive) {
    const auto shade = themeTones(theme);
    c.clear(theme.background);
    c.text("RNET / SPECTRUM", amber8::Point{24, 21}, amber8::TextStyle{amber8::Scale{3}, shade[15]});
    rateLabel(c,shade,fps,adaptive,theme.muted);
    c.rect({24,60,592,193},shade[0]);
    for (int y=76;y<253;y+=32) c.rect({24,y,592,1},shade[2]);
    for (int x=32;x<=608;x+=48) c.rect({x,60,1,193},shade[2]);
    const int sweep=scanColumn(ms);
    for (int i=0;i<96;++i) drawBar(c,shade,i,barHeight(i,ms,sweep));
    c.rect({33+sweep*6,61,2,191},shade[15]);
    c.text("144.0", amber8::Point{24, 262}, amber8::TextStyle{amber8::Scale{2}, theme.muted});
    c.text("145.0 MHz", amber8::Point{266, 262}, amber8::TextStyle{amber8::Scale{2}, theme.muted});
    c.text("146.0", amber8::Point{556, 262}, amber8::TextStyle{amber8::Scale{2}, theme.muted});
    c.rect({24,293,592,5},theme.track);
    c.rect({24,293,int(ms*592/scanDuration),5},theme.accent);
    c.text(ms==scanDuration?"COMPLETE":"SCANNING", amber8::Point{24, 320}, amber8::TextStyle{amber8::Scale{2}, theme.accent});
    c.text("LEFT/RIGHT RATE    SPACE REPLAY", amber8::Point{238, 320}, amber8::TextStyle{amber8::Scale{2}, theme.foreground});
}

// Only called for a forward tick in the same scene, palette and playback.
// Group nearby bars to bound the cost of SDL calls on the Pi.
inline void updateSpectrum(amber8::Canvas& c, amber8::WidgetStyle theme,
                           unsigned oldMs, unsigned ms, int oldFps, int fps) {
    auto shade=themeTones(theme);
    int prev=scanColumn(oldMs), sweep=scanColumn(ms);
    for (int first=0; first<96; first+=8) {
        int end=first==88 ? 97 : first+8; // column 96 holds the rightmost cursor
        auto inside=[&](int x) { return first<=x && x<end; };
        bool cursor=inside(prev) || inside(sweep);
        bool changed=cursor && prev!=sweep;
        int top=cursor ? 61 : 252;
        int heights[8];
        for (int i=first;i<first+8;++i) {
            int old=barHeight(i,oldMs,prev);
            int h=heights[i-first]=barHeight(i,ms,sweep);
            changed |= old!=h;
            top=std::min(top,247-std::max(old,h));
        }
        if (!changed) continue;
        int x=32+first*6, w=(end-first)*6;
        c.rect({x,top,w,252-top},shade[0]);
        for (int y=76;y<252;y+=32)
            if (y>=top) c.rect({x,y,w,1},shade[2]);
        c.rect({x,top,1,252-top},shade[2]);
        if (end==97) c.rect({608,top,1,252-top},shade[2]);
        for (int i=first;i<first+8;++i) drawBar(c,shade,i,heights[i-first]);
        if (inside(sweep)) c.rect({33+sweep*6,61,2,191},shade[15]);
    }
    int left=oldMs*592/scanDuration, right=ms*592/scanDuration;
    if (right>left) {
        c.rect({24+left,293,right-left,5},theme.accent);
    }
    if (oldFps!=fps) {
        c.rect({493,21,108,21},theme.background);
        rateLabel(c,shade,fps,false,theme.muted);
    }
}
}
