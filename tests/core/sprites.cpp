#include <amber8/amber8.hpp>
#include <climits>
#include <cstdio>
#include <cstdlib>

using namespace amber8;
#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::fprintf(stderr,"sprites.cpp:%d: %s\n",__LINE__,#__VA_ARGS__); std::abort(); \
} } while (false)

constexpr Sprite<3,2> rgb{{0,0,0,18,52,86,255,255,255,0,255,0,255,0,0,0,0,255}};
constexpr Sprite<3,2,Mask::Binary> masked{{0,0,0,18,52,86,255,255,255,0,255,0,255,0,0,0,0,255,0x3b}};
static_assert(masked.at(2,0)==-1 && masked.at(2,1)==255 && masked.at(1,0)==0x123456);
static_assert(rgb.at(2,0)==0xffffff && rgb.at(0,0)==0 && rgb.at(3,0)==-1);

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
                           : SpriteView::fromRaw(bytes+1,length,{3,2},compiled.masked()?Mask::Binary:Mask::None);
        CHECK(result);
        auto image=result.value();
        CHECK(image.data()==bytes+1+(header?8:0));
        CHECK(image.size().width==3 && image.size().height==2);
        CHECK(image.masked()==compiled.masked());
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
    std::uint8_t b[27]{};
    CHECK(masked.view().writeTo(b,sizeof b));
    CHECK(SpriteView::fromBytes(nullptr,12).error()==Error::IncompleteData);
    CHECK(SpriteView::fromRaw(nullptr,18,{3,2}).error()==Error::IncompleteData);
    for (auto size : {Size{0,1},Size{1,0},Size{65536,1},Size{1,INT_MAX}})
        CHECK(SpriteView::fromRaw(b,1,size).error()==Error::InvalidDimensions);
    const auto huge=SIZE_MAX==UINT32_MAX ? Error::InvalidDimensions : Error::IncompleteData;
    CHECK(SpriteView::fromRaw(b,1,{65535,65535},Mask::Binary).error()==huge);
    CHECK(SpriteView::fromRaw(b,1,{1,1},Mask(2)).error()==Error::InvalidFormat);
    CHECK(SpriteView::fromRaw(b,18,{3,2},Mask::Binary).error()==Error::IncompleteData);
    CHECK(SpriteView::fromRaw(b,20,{3,2},Mask::Binary).error()==Error::InvalidFormat);
    auto view=SpriteView::fromBytes(b,sizeof b).value();
    b[26]=0x3f;
    CHECK(view.at(2,0)==0xffffff);
    b[8]=0x89;
    CHECK(view.at(0,0)==0x890000);
    CHECK(view.writeTo(b,11).error()==Error::BufferTooSmall && b[8]==0x89);
    CHECK(view.writeTo(nullptr,12).error()==Error::BufferTooSmall);
    for (unsigned flags=1;flags<256;++flags) {
        if (flags==4) continue;
        b[3]=std::uint8_t(flags);
        CHECK(SpriteView::fromBytes(b,sizeof b).error()==Error::InvalidFormat);
    }
    b[3]=4; b[4]=0;
    CHECK(SpriteView::fromBytes(b,sizeof b).error()==Error::InvalidDimensions);
    b[2]=1;
    CHECK(SpriteView::fromBytes(b,sizeof b).error()==Error::UnsupportedVersion);
    b[1]='9';
    CHECK(SpriteView::fromBytes(b,sizeof b).error()==Error::InvalidFormat);
    std::uint8_t wide[779]={1};
    auto raw=SpriteView::fromRaw(wide,771,{257,1}).value();
    CHECK(raw.writeTo(wide,sizeof wide).value()==779);
    CHECK(wide[4]==1 && wide[5]==1 && wide[8]==1);
    CHECK(SpriteView::fromBytes(wide,779).value().size().width==257);
}

// Place each source cell forwards, independently of the renderer's inverse lookup.
template<class Image>
static void transforms(const Image& image, std::array<int,6> pixels) {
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
            if (pixels[i]<0) continue;
            int x=i%3, y=i/3;
            if (flip==Flip::Horizontal || flip==Flip::Both) x=2-x;
            if (flip==Flip::Vertical || flip==Flip::Both) y=1-y;
            Point q{x,y};
            if (turn==Rotation::Deg90) q={1-y,x};
            if (turn==Rotation::Deg180) q={2-x,1-y};
            if (turn==Rotation::Deg270) q={y,2-x};
            reference.rect({p.x+q.x*s,p.y+q.y*s,s,s},Color{unsigned(pixels[i])},style.opacity);
        }
        CHECK(std::equal(actual.data(),actual.data()+132,expected.data()));
        for (int i=0;i<132;++i) std::printf("%06x",unsigned(actual.data()[i]));
        std::puts("");
    }
}

static void blits() {
    Canvas c{5,4};
    c.clear(Color{0x112233});
    auto panel=c.region({1,1,3,2});
    auto flush=[&]{ CHECK(c.present([](auto,const auto&){return true;})); };
    flush();
    panel.blit(masked,{2,0,1,1},{0,0});
    CHECK(c.pending().empty());
    panel.blit(masked.view(),{1,0,2,1},{1,0});
    CHECK(c.data()[7]==0x123456 && c.data()[8]==0x112233);
    CHECK(c.pending().size()==1);
    auto dirty=*c.pending().begin();
    CHECK(dirty.x==2 && dirty.y==1 && dirty.width==1 && dirty.height==1);
    flush();
    panel.blit(masked,{-1,0,4,2},{-1,0});
    CHECK(c.data()[6]==0 && c.data()[8]==0x112233);
    CHECK(c.data()[11]==0xff00 && c.data()[12]==0xff0000 && c.data()[13]==255);
    panel.blit(rgb,{1,0,2,2},{-1,0});
    CHECK(c.data()[6]==0xffffff && c.data()[11]==255);
    for (int i=0;i<20;++i) std::printf("%06x",unsigned(c.data()[i]));
    std::puts("");
}

int main() {
    blits();
    fixture("rgb",rgb.view(),0);
    fixture("rgb-mask",masked.view(),4);
    validation();
    constexpr std::array<int,6> colors{0,0x123456,0xffffff,0xff00,0xff0000,255};
    auto visible=colors;
    visible[2]=-1;
    transforms(rgb,colors);
    transforms(masked,visible);
    std::uint8_t binary[27]{};
    CHECK(masked.view().writeTo(binary,sizeof binary));
    transforms(SpriteView::fromBytes(binary,sizeof binary).value(),visible);
    transforms(SpriteView::fromRaw(masked.data.data(),18,{3,2}).value(),colors);
    Canvas c{4,4};
    CHECK(c.present([](auto,const auto&){return true;}));
    c.sprite(masked,{INT_MIN,INT_MAX});
    c.sprite(masked,{0,0},{Scale{1},Flip::Both,Rotation::Deg90,Opacity{0}});
    c.sprite(Sprite<1,1,Mask::Binary>{},{0,0});
    CHECK(c.pending().empty());
    masked.draw(c,{-254,-254},{Scale{255},Flip::None,Rotation::Deg90});
    CHECK(c.data()[0]==0xff00 && c.data()[1]==0);
}
