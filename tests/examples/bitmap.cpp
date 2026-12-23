#include "../../examples/radio/rnet_bitmap.hpp"
#include <cstdlib>
#include <iostream>

#define CHECK(x) do { if (!(x)) { std::cerr<<"Failure at "<<__LINE__<<'\n'; std::exit(1); } } while(0)

template<unsigned W,unsigned H,unsigned B,bool M>
void roundtrip() {
    artwork::Packed<W,H,B,M> src{},dst{};
    for (unsigned i=0;i<src.data.size();++i) src.data[i]=std::uint8_t(i*71+13);
    auto packet=rnet::encode(src,0x12345678,0x98765432);
    CHECK(packet[0]==0x78 && packet[7]==0x98 && packet[8]==0x10+B+4*M);
    auto b=rnet::Bitmap::decode(packet.data(),packet.size());
    CHECK(b && b->sender==0x12345678 && b->id==0x98765432);
    CHECK(b->unpack(dst) && src.data==dst.data);
    artwork::Packed<W,H,B==3?1:3,M> wrong{};
    CHECK(!b->unpack(wrong));
    for(unsigned n=0;n<packet.size();++n) CHECK(!rnet::Bitmap::decode(packet.data(),n));
}

int main() {
    roundtrip<32,32,1,false>();
    roundtrip<24,24,2,false>();
    roundtrip<16,16,3,false>();
    roundtrip<7,5,1,true>();
    roundtrip<7,5,2,true>();
    roundtrip<16,16,3,true>();
    auto p=rnet::encode(artwork::Packed<24,24,2>{},1,2);
    static_assert(sizeof(p)==156);
    for(int flag : {0,0x10,0x11,0x13,0x16,0x1a,0x22}) {
        p[8]=flag;
        CHECK(!rnet::Bitmap::decode(p.data(),p.size()));
    }
    p[8]=0x12;
    for(int i : {9,10,11}) {
        auto bad=p;
        bad[i]=0;
        CHECK(!rnet::Bitmap::decode(bad.data(),bad.size()));
    }
    CHECK(!rnet::Bitmap::decode(nullptr,0));
    CHECK(!rnet::Bitmap::decode(p.data(),157));
    std::cout<<"RNET bitmap header and round trips passed\n";
}
