#pragma once
#include "art.hpp"
#include "../radio/styles.hpp"

namespace art {
using namespace amber8;
// The editor still saves the legacy 3-bit format. Show that custom star
// quantized from its existing source; do not invent precision in user art.
inline auto custom = artwork::star3;
inline bool changed = false;

inline void panel(Canvas& c, int x, int y, const ToneRamp& tones,
                  unsigned depth, const char* title) {
    using namespace artwork;
    TextStyle heading{Scale{2},tones[15]};
    c.text(title, Point{x+4,y+2}, heading);
    const unsigned max=(1u<<depth)-1;
    // Exactly 2/4/8/16 equally sized swatches of the selected quantization.
    for (unsigned i=0;i<=max;++i) {
        int left=x+int(i*304/(max+1)),right=x+int((i+1)*304/(max+1));
        c.rect({left,y+20,right-left,9},tones[(i*15+max/2)/max]);
    }
    radio4.expand(tones,depth).draw(c,Point{x,y+34},SpriteStyle{Scale{2}});
    lake4.expand(tones,depth).draw(c,Point{x+206,y+36},SpriteStyle{Scale{1}});
    smile4.expand(tones,depth).draw(c,Point{x+206,y+88},SpriteStyle{Scale{2}});
    heart4.expand(tones,depth).draw(c,Point{x+248,y+88},SpriteStyle{Scale{2}});
    folder4.expand(tones,depth).draw(c,Point{x+206,y+124},SpriteStyle{Scale{2}});
    // Default star comes from the real 4-bit source; when edited, keep the
    // custom 3-bit data unchanged and only map its values for preview.
    if (custom.data==star3.data)
        star4.expand(tones,depth).draw(c,Point{x+248,y+124},SpriteStyle{Scale{2}});
    else
        custom.expand(tones,depth).draw(c,Point{x+248,y+124},SpriteStyle{Scale{2}});
}

inline void draw(Canvas& c,WidgetStyle theme) {
    auto tones=demo::themeTones(theme);
    c.clear(tones[0]);
    panel(c,12,6,tones,1,"1 BIT / 2");
    panel(c,324,6,tones,2,"2 BIT / 4");
    panel(c,12,184,tones,3,"3 BIT / 8");
    panel(c,324,184,tones,4,"4 BIT / 16");
}
}
