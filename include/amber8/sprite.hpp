#pragma once
#include "canvas.hpp"
#include <array>

namespace amber8 {
// Rows run together, least significant bits first. Mask bit one means opaque.
template<unsigned W, unsigned H, unsigned Bits, bool Masked=false>
struct Sprite {
    static_assert(W && H && W<=65535 && H<=65535);
    static_assert(Bits>=1 && Bits<=3);
    static constexpr unsigned depth=Bits;
    static constexpr std::size_t count = std::size_t(W)*H;
    static_assert(count <= (SIZE_MAX-7)/Bits);
    static constexpr std::size_t bytes = (count*Bits+7)/8;
    std::array<std::uint8_t,bytes+(Masked ? (count+7)/8 : 0)> data{};

    constexpr int at(unsigned x,unsigned y) const {
        if (x>=W || y>=H) return -1;
        auto i=std::size_t(y)*W+x;
        if constexpr (Masked)
            if (!(data[bytes+i/8] & (1u<<(i%8)))) return -1;
        auto pos=i*Bits;
        unsigned raw=data[pos/8];
        if (pos%8+Bits>8) raw |= unsigned(data[pos/8+1])<<8;
        return (raw>>(pos%8)) & ((1u<<Bits)-1);
    }
    static constexpr int shade(unsigned index) {
        constexpr unsigned max=(1u<<Bits)-1;
        return int((index*7+max/2)/max);
    }
    void draw(Surface& c,int x,int y,const Ramp& colors,std::uint16_t scale=1) const {
        if (!scale || !c.clip_.width) return;
        Rect batch{};
        for (unsigned row=0;row<H;++row) {
            auto top=std::int64_t(y)+std::int64_t(row)*scale;
            if (top>=c.height()) break;
            if (top+scale<=0) continue;
            for (unsigned col=0;col<W;++col) {
                auto left=std::int64_t(x)+std::int64_t(col)*scale;
                if (left>=c.width()) break;
                if (left+scale<=0) continue;
                int v=at(col,row);
                if (v>=0) c.fill(left,top,scale,scale,colors[shade(v)],1,&batch);
            }
        }
        c.record(batch);
    }
};
}
