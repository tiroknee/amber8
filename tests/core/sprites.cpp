#include <amber8/amber8.hpp>
#include <climits>
#include <cstdio>
#include <cstdlib>

using namespace amber8;
#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::fprintf(stderr,"sprites.cpp:%d: %s\n",__LINE__,#__VA_ARGS__); std::abort(); \
} } while (false)

constexpr Sprite<3,2,1> mono{{0x26}};
constexpr Sprite<3,2,2> four{{0xe4,0x06}};
constexpr Sprite<3,2,3,true> masked{{0x88,0xc6,0x03,0x3b}};
static_assert(masked.at(2,0)==-1 && masked.at(2,1)==7);

static void fixture(const char* name, SpriteView compiled, int flags) {
    char path[128];
    std::uint8_t bytes[32]{}, out[32]{};
    for (bool header : {false,true}) {
        std::snprintf(path,sizeof path,"tests/fixtures/sprites/%s.%s",name,header?"a8":"raw");
        auto file=std::fopen(path,"rb");
        CHECK(file);
        auto length=std::fread(bytes+1,1,sizeof bytes-1,file);
        CHECK(std::feof(file) && !std::ferror(file));
        std::fclose(file);
        auto result=header ? SpriteView::fromBytes(bytes+1,length)
                           : SpriteView::fromRaw(bytes+1,length,{3,2},compiled.depth(),compiled.masked());
        CHECK(result);
        auto image=result.value();
        CHECK(image.data()==bytes+1+(header?8:0));
        CHECK(image.size().width==3 && image.size().height==2);
        CHECK(image.depth()==compiled.depth() && image.masked()==compiled.masked());
        CHECK(image.payloadSize()==compiled.payloadSize());
        CHECK(!std::memcmp(image.data(),compiled.data(),compiled.payloadSize()));
        if (!header) {
            auto written=image.writeTo(out,sizeof out);
            CHECK(written && written.value()==8+image.payloadSize() && out[3]==flags);
        } else {
            CHECK(!std::memcmp(out,bytes+1,length));
            for (std::size_t n=0;n<length;++n)
                CHECK(SpriteView::fromBytes(bytes+1,n).error()==Error::IncompleteData);
            CHECK(SpriteView::fromBytes(bytes+1,length+1).error()==Error::InvalidFormat);
        }
    }
}

static void validation() {
    std::uint8_t b[16]={'A','8',1,7,3,0,2,0,0x88,0xc6,3,0x3b};
    CHECK(SpriteView::fromBytes(nullptr,12).error()==Error::IncompleteData);
    CHECK(SpriteView::fromRaw(nullptr,4,{3,2},Depth::Three,true).error()==Error::IncompleteData);
    for (auto size : {Size{0,1},Size{1,0},Size{65536,1},Size{1,INT_MAX}})
        CHECK(SpriteView::fromRaw(b,1,size,Depth::One).error()==Error::InvalidDimensions);
    CHECK(SpriteView::fromRaw(b,1,{65535,65535},Depth::Three,true).error()==Error::IncompleteData);
    // A 32-bit product would wrap to 32768 bits and accept this tiny payload.
    std::uint8_t shortPlane[4096]{};
    CHECK(SpriteView::fromRaw(shortPlane,sizeof shortPlane,{32768,43691},Depth::Three).error()==Error::IncompleteData);
    CHECK(SpriteView::fromRaw(b,1,{1,1},Depth(4)).error()==Error::InvalidDepth);
    CHECK(SpriteView::fromRaw(b,3,{3,2},Depth::Three,true).error()==Error::IncompleteData);
    CHECK(SpriteView::fromRaw(b,5,{3,2},Depth::Three,true).error()==Error::InvalidFormat);
    auto view=SpriteView::fromBytes(b,12).value();
    b[11]=0x3f;
    CHECK(view.at(2,0)==2);
    b[8]=0x89;
    CHECK(view.at(0,0)==1);
    CHECK(view.writeTo(b,11).error()==Error::BufferTooSmall && b[8]==0x89);
    CHECK(view.writeTo(nullptr,12).error()==Error::BufferTooSmall);
    for (unsigned flags=8;flags<256;++flags) {
        b[3]=std::uint8_t(flags);
        CHECK(SpriteView::fromBytes(b,12).error()==Error::InvalidFormat);
    }
    b[3]=4;
    CHECK(SpriteView::fromBytes(b,12).error()==Error::InvalidDepth);
    b[3]=7; b[4]=0;
    CHECK(SpriteView::fromBytes(b,12).error()==Error::InvalidDimensions);
    b[2]=2;
    CHECK(SpriteView::fromBytes(b,12).error()==Error::UnsupportedVersion);
    b[1]='9';
    CHECK(SpriteView::fromBytes(b,12).error()==Error::InvalidFormat);
    std::uint8_t wide[41]={1};
    auto raw=SpriteView::fromRaw(wide,33,{257,1},Depth::One).value();
    CHECK(raw.writeTo(wide,sizeof wide).value()==41);
    CHECK(wide[4]==1 && wide[5]==1 && wide[8]==1);
    CHECK(SpriteView::fromBytes(wide,41).value().size().width==257);
}

// Place each source cell forwards, independently of the renderer's inverse lookup.
template<class Image>
static void transforms(const Image& image, std::array<int,6> shades) {
    Canvas actual{11,12}, expected{11,12};
    auto target=actual.region({1,1,9,10}).region({1,1,7,8});
    auto reference=expected.region({2,2,7,8});
    for (auto flip : {Flip::None,Flip::Horizontal,Flip::Vertical,Flip::Both})
    for (auto turn : {Rotation::Deg0,Rotation::Deg90,Rotation::Deg180,Rotation::Deg270})
    for (int s : {1,3}) {
        SpriteStyle style{Scale{s},flip,turn,Opacity{.5}};
        bool swap=turn==Rotation::Deg90 || turn==Rotation::Deg270;
        CHECK(image.size(style).width==(swap?2:3)*s && image.size(style).height==(swap?3:2)*s);
        actual.clear(Color{0xaa0022});
        expected.clear(Color{0xaa0022});
        Point p=s==1 ? Point{1,2} : Point{-1,-1};
        target.sprite(image,p,style);
        for (int i=0;i<6;++i) {
            if (shades[i]<0) continue;
            int x=i%3, y=i/3;
            if (flip==Flip::Horizontal || flip==Flip::Both) x=2-x;
            if (flip==Flip::Vertical || flip==Flip::Both) y=1-y;
            Point q{x,y};
            if (turn==Rotation::Deg90) q={1-y,x};
            if (turn==Rotation::Deg180) q={2-x,1-y};
            if (turn==Rotation::Deg270) q={y,2-x};
            reference.rect({p.x+q.x*s,p.y+q.y*s,s,s},Shade{shades[i]},style.opacity);
        }
        CHECK(std::equal(actual.data(),actual.data()+132,expected.data()));
        for (int i=0;i<132;++i) std::printf("%06x",unsigned(actual.data()[i]));
        std::puts("");
    }
}

int main() {
    fixture("mono",mono.view(),1);
    fixture("four",four.view(),2);
    fixture("masked",masked.view(),7);
    validation();
    transforms(mono,{0,7,7,0,0,7});
    transforms(four,{0,2,5,7,5,2});
    std::uint8_t binary[12]{};
    CHECK(masked.view().writeTo(binary,sizeof binary));
    transforms(SpriteView::fromBytes(binary,sizeof binary).value(),{0,1,-1,3,4,7});
    transforms(Sprite<3,2,1,true>{{0x26,0x3b}},{0,7,-1,0,0,7});
    transforms(Sprite<3,2,2,true>{{0xe4,6,0x3b}},{0,2,-1,7,5,2});
    transforms(SpriteView::fromRaw(masked.data.data(),3,{3,2},Depth::Three).value(),{0,1,2,3,4,7});
    Canvas c{4,4};
    CHECK(c.present([](auto,const auto&){return true;}));
    c.sprite(masked,{INT_MIN,INT_MAX});
    c.sprite(masked,{0,0},{Scale{1},Flip::Both,Rotation::Deg90,Opacity{0}});
    c.sprite(Sprite<1,1,1,true>{},{0,0});
    CHECK(c.pending().empty());
    masked.draw(c,{-254,-254},ramp(amber.accent),{Scale{255},Flip::None,Rotation::Deg90});
    CHECK(c.data()[0]==ramp(amber.accent)[3] && c.data()[1]==ramp(amber.accent)[0]);
}
