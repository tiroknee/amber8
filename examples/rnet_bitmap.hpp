#pragma once
#include <amber8/sprite.hpp>
#include <optional>

// Proposed RNET application payload. No MeshCore dependencies or radio I/O.
namespace rnet {
constexpr unsigned header = 12, limit = 144;
constexpr std::uint8_t bitmapTag = 0x42;

inline std::uint32_t read32(const std::uint8_t* p) {
    std::uint32_t v=0;
    for (unsigned i=0;i<4;++i) v |= std::uint32_t(p[i])<<(8*i);
    return v;
}

template<unsigned W,unsigned H,unsigned B,bool M>
auto encode(const amber8::Sprite<W,H,B,M>& sprite, std::uint32_t sender, std::uint32_t id) {
    constexpr auto size = sizeof(sprite.data);
    static_assert(W<=255 && H<=255 && size<=limit,"Bitmap exceeds RNET v1 budget");
    std::array<std::uint8_t,header+size> out{};
    for (unsigned i=0;i<4;++i) {
        out[i]=std::uint8_t(sender>>(8*i));
        out[i+4]=std::uint8_t(id>>(8*i));
    }
    out[8]=0x10 | (M?4:0) | B;
    out[9]=W;
    out[10]=H;
    out[11]=bitmapTag;
    std::copy(sprite.data.begin(),sprite.data.end(),out.begin()+header);
    return out;
}

class Bitmap {
    std::array<std::uint8_t,limit> data{};
    Bitmap() = default;
public:
    std::uint32_t sender, id;
    std::uint8_t width, height, depth;
    bool masked;

    static std::optional<Bitmap> decode(const std::uint8_t* p,std::size_t n) {
        if (!p || n<header || n>header+limit || p[11]!=bitmapTag) return {};
        unsigned bits=p[8]&3;
        bool mask=p[8]&4;
        if ((p[8]&0xf8)!=0x10 || !bits || !p[9] || !p[10]) return {};
        unsigned pixels=unsigned(p[9])*p[10];
        unsigned bytes=(pixels*bits+7)/8 + (mask ? (pixels+7)/8 : 0);
        if (n!=header+bytes) return {};
        Bitmap b;
        b.sender=read32(p);
        b.id=read32(p+4);
        b.width=p[9]; b.height=p[10]; b.depth=bits; b.masked=mask;
        std::copy_n(p+header,bytes,b.data.begin());
        return b;
    }

    // Require an exact type match before handing the decoded bytes to Amber8.
    template<unsigned W,unsigned H,unsigned B,bool M>
    bool unpack(amber8::Sprite<W,H,B,M>& out) const {
        if (W!=width || H!=height || B!=depth || M!=masked || out.data.size()>limit) return false;
        std::copy_n(data.begin(),out.data.size(),out.data.begin());
        return true;
    }
};
}
