#pragma once
#include <amber8/sprite.hpp>
#include <amber8/widgets.hpp>

namespace demo {
constexpr unsigned scanDuration = 15000;

// Synthetic sweeping receiver. All motion is a function of playback time.
inline void spectrum(amber8::Canvas& c, amber8::Theme theme, unsigned ms, int fps, bool adaptive) {
    const auto shade = amber8::ramp(theme.accent);
    c.clear(theme.paper);
    c.text("RNET / SPECTRUM",24,21,3,shade[7]);
    char label[]="00 FPS";
    label[0]=char('0'+fps/10);
    label[1]=char('0'+fps%10);
    if (adaptive) c.text("AUTO",428,25,2,theme.muted);
    c.text(label,493,21,3,shade[6]);
    c.rect(24,60,592,193,shade[0]);
    for (int y=76;y<253;y+=32) c.rect(24,y,592,1,shade[1]);
    for (int x=32;x<=608;x+=48) c.rect(x,60,1,193,shade[1]);
    int phase=int(ms)*192/3000;
    int sweep=96-std::abs(phase%192-96);
    for (int i=0;i<96;++i) {
        int noise=(i*71+int(ms/100)*13+i*i*31)%23;
        int peak=std::max({0,135-std::abs(i-sweep)*20,
                           86-std::abs(i-27)*11,110-std::abs(i-73)*17});
        int height=6+noise+peak;
        int x=32+i*6;
        c.rect(x,252-height,4,height,shade[2+height/34]);
        c.rect(x,247-height,4,3,shade[7]);
    }
    c.rect(33+sweep*6,61,2,191,shade[7]);
    c.text("144.0",24,262,2,theme.muted);
    c.text("145.0 MHz",266,262,2,theme.muted);
    c.text("146.0",556,262,2,theme.muted);
    c.rect(24,293,592,5,theme.track);
    c.rect(24,293,int(ms*592/scanDuration),5,theme.accent);
    c.text(ms==scanDuration?"COMPLETE":"SCANNING",24,320,2,theme.accent);
    c.text("LEFT/RIGHT RATE    SPACE REPLAY",238,320,2,theme.text);
}
}
