#pragma once
#include <amber8/sprite.hpp>

// Example source artwork and radio payloads retain RC1's LSB-first layout.
// Resolve a theme at load time. Keep the resulting RGB sprite until it changes.
namespace artwork {
template<unsigned W, unsigned H, unsigned Bits, bool Masked=false>
struct Packed {
    static_assert(W && H && W<=65535 && H<=65535 && Bits>=1 && Bits<=4);
    static constexpr unsigned depth=Bits, maximum=(1u<<Bits)-1;
    static constexpr std::uint64_t count=std::uint64_t(W)*H;
    static constexpr auto bytes=(count*Bits+7)/8;
    std::array<std::uint8_t,bytes+(Masked ? (count+7)/8 : 0)> data{};

    static constexpr unsigned shade(unsigned index) { return (index*7+maximum/2)/maximum; }
private:
    constexpr unsigned indexAt(std::uint64_t i) const {
        auto pos=i*Bits;
        unsigned word=data[pos/8];
        if (pos%8+Bits>8) word|=unsigned(data[pos/8+1])<<8;
        return (word>>(pos%8)) & maximum;
    }
public:
    constexpr int at(unsigned x,unsigned y) const {
        if (x>=W || y>=H) return -1;
        auto i=std::size_t(y)*W+x;
        if (Masked && !(data[bytes+i/8] & (1u<<(i%8)))) return -1;
        return int(indexAt(i));
    }
    // Legacy expansion: preserve the original 8-level palette exactly.
    constexpr auto expand(const amber8::Ramp& colors) const {
        static_assert(Bits<=3, "Use the 16-tone overload for four-bit artwork");
        amber8::Sprite<W,H,Masked ? amber8::Mask::Binary : amber8::Mask::None> result{};
        for (std::size_t i=0;i<count;++i) {
            auto rgb=colors[shade(indexAt(i))].value();
            result.data[3*i]=std::uint8_t(rgb>>16);
            result.data[3*i+1]=std::uint8_t(rgb>>8);
            result.data[3*i+2]=std::uint8_t(rgb);
        }
        for (std::size_t i=bytes;i<data.size();++i) result.data[3*count+i-bytes]=data[i];
        return result;
    }
    // Render a common four-bit source at any selected 1/2/3/4-bit depth.
    // Choose actual colors from the 16-tone ramp; the mask is independent.
    constexpr auto expand(const amber8::ToneRamp& colors,unsigned depth=Bits) const {
        amber8::Sprite<W,H,Masked ? amber8::Mask::Binary : amber8::Mask::None> result{};
        const unsigned max=(1u<<(depth>=1 && depth<=4?depth:Bits))-1;
        for (std::size_t i=0;i<count;++i) {
            unsigned level=(indexAt(i)*max+maximum/2)/maximum;
            auto rgb=colors[(level*15+max/2)/max].value();
            result.data[3*i]=std::uint8_t(rgb>>16);
            result.data[3*i+1]=std::uint8_t(rgb>>8);
            result.data[3*i+2]=std::uint8_t(rgb);
        }
        for (std::size_t i=bytes;i<data.size();++i) result.data[3*count+i-bytes]=data[i];
        return result;
    }
};
}
