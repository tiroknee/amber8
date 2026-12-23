#pragma once
#include "art.hpp"

namespace art {
using namespace amber8;
inline auto custom = artwork::star3;
inline bool changed = false;

template<class Radio,class Lake,class Icon>
void column(Canvas& c, int x, const Ramp& shades, const char* title,
            const Radio& radio, const Lake& lake, const Icon& smile,
            const Icon& folder, const Icon& heart) {
    TextStyle heading{Scale{2},shades[7]};
    heading.horizontal = HorizontalAlign::Center;
    c.text(title, Point{x+96,16}, heading);
    for (int i=0;i<8;++i)
        c.rect({x+i*24,39,24,8},shades[Radio::shade((i*((1<<Radio::depth)-1)+3)/7)]);
    c.rect({x,54,192,128},shades[0]);
    radio.expand(shades).draw(c,Point{x,54},SpriteStyle{Scale{2}});
    lake.expand(shades).draw(c,Point{x,190},SpriteStyle{Scale{2}});
    smile.expand(shades).draw(c,Point{x,298},SpriteStyle{Scale{3}});
    heart.expand(shades).draw(c,Point{x+48,298},SpriteStyle{Scale{3}});
    folder.expand(shades).draw(c,Point{x+96,298},SpriteStyle{Scale{3}});
    for (int row=0;row<16;++row)
        for (int col=0;col<16;++col) {
            int v=custom.at(col,row);
            if (v>=0) c.rect({x+144+col*3,298+row*3,3,3},
                shades[Icon::shade((v*((1<<Icon::depth)-1)+3)/7)]);
        }
}
inline void draw(Canvas& c,Color accent) {
    using namespace artwork;
    auto colors=ramp(accent);
    c.clear(colors[0]);
    column(c,16,colors,"1 BIT / 2",radio1,lake1,smile1,folder1,heart1);
    column(c,224,colors,"2 BIT / 4",radio2,lake2,smile2,folder2,heart2);
    column(c,432,colors,"3 BIT / 8",radio3,lake3,smile3,folder3,heart3);
}
}
