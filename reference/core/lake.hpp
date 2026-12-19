#pragma once
#include <algorithm>
#include "scenery.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
#include <initializer_list>

namespace lake {
constexpr std::array<int,6> previewHours{6,9,12,15,18,23};
constexpr int previewCount=previewHours.size();
inline std::tm sceneTime(std::tm local,int scene){
    if(scene){
        local.tm_hour=previewHours.at(scene-1);
        local.tm_min=local.tm_sec=0;
    }
    return local;
}

using Color = uint32_t;
constexpr int W=640,H=360;
constexpr Color ink=0x89ffad,bg=0x020c09;
inline double smooth(double v){
    v=std::clamp(v,0.,1.);
    return v*v*(3-2*v);
}
inline Color mix(Color a,Color b,double f){
    if(f>=1) return b;
    if(f<=0) return a;
    Color out=0;
    for(int k:{0,8,16}){
        int x=(a>>k)&255,y=(b>>k)&255;
        out |= Color(x+(y-x)*f+.5)<<k;
    }
    return out;
}

struct Sun {
    double x,y;
    int radius;
    Color tint;
};

inline Sun sunAt(double hour){
    // Constant horizontal speed and a parabolic arc, independent of the text.
    const double t=(hour-12)/6;
    const double edge=std::min(1.,std::abs(t));
    const double x=320+240*t;
    const double y=23+161*t*t;
    const Color horizon=t<0?0xffce69:0xff944b;
    return {x,y,17+int(std::round(7*smooth((edge-.67)/.33))),
            mix(0xfffef1,horizon,smooth(edge))};
}

struct Shift { int x=0,y=0; };
inline Shift clockShift(std::time_t now){
    // One logical pixel per step around a small square, with no jump at wrap.
    constexpr Shift path[]={{0,-2},{1,-2},{2,-2},{2,-1},{2,0},{2,1},{2,2},{1,2},
                            {0,2},{-1,2},{-2,2},{-2,1},{-2,0},{-2,-1},{-2,-2},{-1,-2}};
    return path[(uint64_t(now)/300)%16];
}

struct Frame {
    Shift shift;
    std::array<int,W> skyline{};
    int rippleStart=275;
    bool moving=false;
    double daylight=0;
    std::vector<std::pair<int,int>> windows;
    std::vector<unsigned char> foreground=std::vector<unsigned char>(W*H);
    bool protect=false;
    std::vector<Color> pixels=std::vector<Color>(W*H,bg);
    void box(double x,double y,int w,int h,double a=1,Color col=ink){
        int left=std::lround(x),top=std::lround(y);
        for(int j=std::max(0,top);j<std::min(H,top+h);++j)
            for(int i=std::max(0,left);i<std::min(W,left+w);++i){
                if(protect)foreground[j*W+i]=1;
                auto &p=pixels[j*W+i];
                p=mix(p,col,a);
            }
    }

    void text(const std::string& str,int x,int y,int z,double a=1,bool center=false,Color col=ink,int space=1){
        static constexpr std::string_view chars="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ:>-. /~%()+";
        static constexpr uint64_t glyph[]={
0x0e11131519110eULL, 0x040c040404040eULL, 0x0e11010204081fULL, 0x1e01010e01011eULL,
0x02060a121f0202ULL, 0x1f10101e01011eULL, 0x0e10101e11110eULL, 0x1f010204080808ULL,
0x0e11110e11110eULL, 0x0e11110f01010eULL, 0x0e11111f111111ULL, 0x1e11111e11111eULL,
0x0f10101010100fULL, 0x1e11111111111eULL, 0x1f10101e10101fULL, 0x1f10101e101010ULL,
0x0f10101311110fULL, 0x1111111f111111ULL, 0x0e04040404040eULL, 0x0702020212120cULL,
0x11121418141211ULL, 0x1010101010101fULL, 0x111b1515111111ULL, 0x11191513111111ULL,
0x0e11111111110eULL, 0x1e11111e101010ULL, 0x0e11111115120dULL, 0x1e11111e141211ULL,
0x0f10100e01011eULL, 0x1f040404040404ULL, 0x1111111111110eULL, 0x11111111110a04ULL,
0x1111111515150aULL, 0x11110a040a1111ULL, 0x11110a04040404ULL, 0x1f01020408101fULL,
0x00040000000400ULL, 0x00100804081000ULL, 0x0000001f000000ULL, 0x00000000000004ULL,
0x0ULL, 0x01010204081010ULL, 0x0c120c00000000ULL, 0x19190204081313ULL,
0x02040808080402ULL, 0x08040202020408ULL, 0x0004041f040400ULL,
        };
        static_assert(sizeof(glyph)/sizeof(*glyph)==chars.size());
        int step=(5+space)*z;
        if(center)x-=(int(str.size())*step-space*z)/2;
        for(char ch:str){
            auto n=chars.find(ch);
            if(n!=std::string_view::npos)
                for(int r=0;r<7;r++)for(int b=0;b<5;b++)
                    if((glyph[n]>>((6-r)*8+4-b))&1)box(x+b*z,y+r*z,z,z,a,col);
            x+=step;
        }
    }

    void moon(double angle,double opacity){
        if(opacity<=0||cos(angle)>.998)return;
        constexpr int radius=19;
        for(int y=-radius;y<=radius;y++){
            double half=sqrt(radius*radius-y*y);
            for(int x=-int(half);x<=int(half);x++){
                bool lit=(sin(angle)>0?x:-x)>=half*cos(angle);
                box(554+x,58+y,1,1,opacity,lit?0xc7f6df:bg);
            }
        }
    }

    // South Rim overlook. Each profile traces the upper edge of a separate
    // ridge. Bedding runs across the rock, while gullies follow the slopes.
    void canyon(double light,double warm,const Sun& sun,double sunlight){
        using Point=std::pair<int,int>;
        const double day=smooth(light*2.45+warm*.31);
        auto tone=[&](Color dark,Color noon,Color twilight){
            return mix(dark,mix(noon,twilight,warm),day);
        };
        const Color mist=tone(0x235753,0x76a2b5,0xe69d82);
        const Color sandstone=tone(0x358978,0xeb8548,0xfb6439);
        const Color ledge=tone(0x72d6ab,0xffe2a0,0xffbd60);
        const Color shade=tone(0x031d1d,0x522f4a,0x4b2648);
        const Color deep=tone(0x031513,0x301f35,0x241629);
        const Color river=tone(0x67c7a2,0x48dfd2,0xffb871);
        skyline.fill(H);
        uint32_t seed=314159;
        auto roll=[&](int n){seed=seed*1664525u+1013904223u;return int((seed>>8)%n);};
        auto ridge=[&](std::initializer_list<Point> profile,int layer){
            const double fog[]={.77,.52,.28,.09,0};
            const int scale=layer+2;
            const auto rock=mix(sandstone,mist,fog[layer]);
            const auto shadow=mix(shade,mist,fog[layer]);
            const auto cap=mix(ledge,mist,fog[layer]);
            int phase=layer*83;
            auto a=profile.begin();
            for(auto b=a+1;b!=profile.end();a=b,++b){
                int dx=b->first-a->first,dy=b->second-a->second;
                for(int x=a->first;x<b->first;x+=2){
                    int u=x+phase;
                    int y=a->second+dy*(x-a->first)/dx+roll(3)-1;
                    if(y>=H)continue;
                    skyline[x]=skyline[x+1]=std::min(skyline[x],y);
                    double slope=double(dy)/dx;
                    double aspect=std::clamp((sun.x-320)/180.,-1.,1.);
                    double face=.48+.43*aspect*std::clamp(slope,-1.,1.);
                    face+=.22*sin(u*.071)+.10*cos(u*.026);
                    double flute=.09*sin(u*.37)+.05*sin(u*.89);
                    int drift=int(2*sin(u*.04)+sin(u*.19));
                    for(int j=y;j<H;j++){
                        int depth=j-y;
                        int band=(j+drift+phase)%(scale*7);
                        double lit=face+flute+.02*roll(4)-.03;
                        if(depth<3*scale)lit+=.17;
                        if(band<scale*2)lit-=.21;
                        if(band<scale)lit+=.09;
                        if(band>scale*5)lit-=.21;
                        if(band==scale*5)lit-=.32;
                        if(depth>scale*4)lit-=.32;
                        if(depth>scale*8)lit-=.30;
                        Color c=mix(shadow,rock,lit);
                        if(band==0||band==scale*2)c=mix(c,cap,.21*face);
                        if(depth<2)c=mix(c,cap,(.36+face*.48)/(1+std::abs(slope)));
                        if(layer==4)c=mix(c,deep,.29);
                        if(depth>scale*10)c=mix(c,deep,.36);
                        pixels[j*W+x]=pixels[j*W+x+1]=c;
                    }
                }
            }
        };
        // Distant North Rim and receding spurs.
        ridge({{0,170},{88,186},{122,184},{152,192},{200,193},{222,202},{268,201},
               {278,205},{352,202},{374,196},{434,196},{462,187},{524,189},{544,179},{640,166}},0);
        ridge({{0,184},{116,207},{144,196},{188,197},{194,207},{220,219},{240,219},
               {250,208},{278,209},{284,222},{316,230},{354,216},{364,218},{378,207},
               {412,208},{424,216},{478,198},{548,211},{640,194}},1);
        ridge({{0,196},{86,211},{122,224},{160,221},{184,236},{230,243},{264,238},
               {282,232},{292,217},{308,214},{314,223},{328,225},{340,241},{368,248},
               {406,230},{428,231},{454,212},{520,219},{566,210},{640,203}},2);
        // A tall, broken temple on the left, broad stepped palisades to the right.
        ridge({{0,163},{52,163},{56,178},{74,182},{82,197},{106,214},{128,211},
               {140,196},{148,195},{150,173},{176,172},{180,190},{190,193},{196,211},
               {216,224},{222,240},{254,254},{282,260},{300,268},{328,261},{366,266},
               {398,257},{416,239},{442,230},{456,203},{464,200},{470,177},{506,176},
               {510,188},{530,191},{556,153},{602,152},{610,163},{640,160}},3);
        // A thin distant channel opens into two wide bends below the overlook.
        for(int y=260;y<H;y++){
            double t=(y-260)/100.;
            int x=320+int((24+90*t)*sin(10.4*t-.35));
            int r=3+int(22*t*t+9*t+14*t*std::abs(cos(10.4*t-.35)));
            box(x-r-5,y,2*r+10,1,1,deep);
            box(x-r-1,y,2*r+2,1,.65,ledge);
            box(x-r,y,2*r,1,1,mix(river,shade,.12+.18*t));
            if(y%3==1)box(x-r+roll(r),y,r,1,.54,mix(ink,sun.tint,sunlight));
        }
        ridge({{0,204},{40,206},{50,230},{88,231},{96,243},{132,249},{156,266},
               {200,274},{208,291},{246,306},{274,321},{290,334},{324,350},{336,361}},4);
        ridge({{308,361},{328,341},{362,331},{372,309},{412,294},{436,277},{462,273},{472,244},{492,238},{504,219},
               {564,217},{568,230},{604,220},{640,202}},4);
        if(!moving)for(auto [x,y]:{Point{205,218},Point{222,210}}){
            for(int dx=-6;dx<=6;dx++)
                box(x+dx,y-std::min(2,std::abs(dx)/2),1,dx%5?1:2,.88,deep);
        }
        // Foreground shelves and a wind-shaped juniper in silhouette.
        auto stroke=[&](int x,int y,int dx,int dy,int w){
            int steps=std::max(std::abs(dx),std::abs(dy));
            for(int i=0;i<=steps;i++)box(x+dx*i/steps,y+dy*i/steps,w,w,1,bg);
        };
        auto crown=[&](int x,int y,int w){
            for(int i=0;i<w*2;i++){
                int u=roll(w*2)-w;
                int v=roll(10)-int(9*(1.-double(u*u)/(w*w)));
                // Draw random values in a fixed order across GCC and Clang.
                int width=roll(7)+2;
                box(x+u,y+v,width,roll(5)+2,1,bg);
                if(i%7==0)box(x+u,y+v,2,1,.6,0x216651);
            }
        };
        for(int x=0;x<W;x+=2){
            int edge=std::min(x,W-x);
            int y=(x<320?281:254)+edge/4+(edge/47)*8+roll(4);
            if(y>=H)continue;
            box(x,y,2,H-y,1,bg);
            box(x,y,2,2+roll(6),.56,shade);
            box(x,y,2,1,.51,ledge);
            if(roll(9)==0)crown(x,y,6+roll(7));
        }
        stroke(57,296,19,-38,10);
        stroke(76,259,-16,-26,9);
        stroke(60,234,12,-28,7);
        stroke(66,247,-35,-11,5);
        stroke(70,214,-23,-9,4);
        stroke(72,259,29,-15,5);
        stroke(101,244,11,-17,4);
        stroke(65,229,22,-10,4);
        crown(33,231,22);crown(49,203,26);crown(74,195,29);
        crown(92,215,18);crown(113,228,20);crown(606,260,24);
    }

    // Looking across Elliott Bay. Draw the waterfront first so each wave
    // can sample the lights and silhouettes immediately above it.
    void seattle(double light,Color haze,const Sun& sun,double sunlight){
        constexpr int shore=268;
        constexpr Color lamps=0xffd38d;
        const auto glass=mix(0x092924,0x126374,light);
        const auto steel=mix(0x669d90,0xb5e0cf,light);
        auto cityLight=mix(lamps,haze,light);
        uint32_t seed=816;
        auto roll=[&](int n){seed=seed*1664525u+1013904223u;return int((seed>>8)%n);};
        skyline.fill(shore);
        auto block=[&](int x,int y,int w,int h,Color color){
            box(x,y,w,h,1,color);
            for(int i=std::max(0,x);i<std::min(W,x+w);i++)skyline[i]=std::min(skyline[i],y);
        };

        // Snowfields and ridgelines beyond the low buildings.
        for(int x=0;x<W;x+=2){
            int d=std::abs(x-293);
            int top=193+std::max(0,d-11)*4/10+int(2*sin(x*.22)+sin(x*.45));
            int ridge=228+int(7*sin(x*.061)+4*sin(x*.14))+roll(3);
            if(top<ridge){
                block(x,top,2,ridge-top,mix(glass,haze,.12+.25*light));
                int snow=std::max(0,16-d/6+int(4*sin(x*.49)+4*sin(x*.21)));
                block(x,top,2,std::min(snow,ridge-top),mix(glass,0xe1fff1,.26+light*.64));
            }
            block(x,ridge,2,shore-ridge,mix(glass,haze,.12));
        }
        windows.clear();
        auto tower=[&](int x,int y,int w,int style){
            Color face=mix(glass,bg,.12*style);
            block(x,y,w,shore-y,face);
            int edge=x+w*2/3;
            box(edge,y,x+w-edge,shore-y,.48,bg);
            box(x,y,2,shore-y,.35,haze);
            box(x,y,w,1,.4,haze);
            for(int j=y+4;j<shore-2;j+=5){
                for(int i=x+3;i<x+w-2;i+=4){
                    int k=roll(16);
                    if(moving&&k==1&&x>=390&&j<234)windows.emplace_back(i,j);
                    if(k<7)box(i,j,2,2,(.44+.08*k)*(1-.74*light),k<4?cityLight:ink);
                    else if(style==1)box(i,j,2,2,.18,haze);
                }
            }
        };
        for(int x=-5;x<W;){
            int w=9+roll(14),h=13+roll(26);
            if(x<205||x>340)h+=roll(22);
            tower(x,shore-h,w,1);
            x+=w+roll(5);
        }
        // Downtown, including the stepped crown of Columbia Center.
        tower(122,196,24,2);
        tower(154,210,15,3);
        tower(375,204,17,2);
        tower(397,190,25,3);
        tower(432,192,21,2);
        tower(461,170,26,3);
        tower(490,192,18,2);
        tower(519,161,24,2);
        tower(549,143,12,4);
        tower(561,122,17,5);
        tower(578,132,11,4);
        block(564,115,2,7,steel);
        box(564,114,2,2,1,0xff7959);
        tower(600,162,25,2);
        tower(620,187,21,4);
        for(int x=0;x<W;x+=18) tower(x,shore-9-roll(19),17,4);
        tower(488,214,14,1);
        for(int i=0;i<8;i++)block(494-i,190+3*i,2*i+1,3,steel);
        block(494,184,1,7,lamps);

        // Space Needle: tapered tripod, central elevator core and saucer.
        constexpr int cx=73;
        for(int y=116;y<shore;y++){
            double t=(y-157)/105.;
            int width=6+int(17*t*t)+(y<157?(157-y)/4:0);
            block(cx-2,y,5,1,glass);
            block(cx-1,y,1,1,steel);
            for(int side:{-1,1}){
                int x=cx+side*width;
                block(x-3,y,7,1,bg);
                block(x-2,y,4,1,steel);
                box(x+1,y,1,1,.45,bg);
            }
        }
        block(cx-2,185,5,10,cityLight);
        block(cx-1,50,3,39,steel);
        block(cx-2,74,5,15,steel);
        block(cx-1,48,3,3,0xff7158);
        for(int i=0;i<10;i++)block(cx-5-i*3,86+i,11+6*i,1,steel);
        block(cx-36,96,73,3,bg);
        block(cx-40,99,81,2,ink);
        for(int i=0;i<10;i++){
            int r=34-i/2;
            block(cx-r,101+i,2*r+1,1,glass);
        }
        for(int x=cx-28;x<=cx+28;x+=5)box(x,103,3,6,.95,cityLight);
        block(cx-32,111,65,2,steel);
        for(int i=0;i<8;i++)block(cx-28+2*i,113+i,57-4*i,1,i<3?glass:steel);
        block(cx-15,121,31,3,bg);
        block(cx-14,124,29,2,lamps);
        for(int x=0;x<124;x+=6)block(x,251+roll(9),6,19,bg);

        // Pier lights and the Great Wheel.
        for(int x=0;x<W;x+=6){
            int y=262+roll(3);
            box(x,y,3,2,.4+roll(6)*.1,cityLight);
        }
        auto paint=[&](double x,double y,int w,int h,double a,Color c){box(x,y,w,h,a,c);};
        if(!moving)wheel(paint,0,steel,cityLight);
        for(int i=0;i<128;i++)box(365+cos(i*.04909)*18,242+sin(i*.04909)*18,2,2,.85,ink);
        for(int i=0;i<24;i++)for(int side:{-1,1})box(365+side*i/3,242+i,2,2,1,steel);
        box(0,shore-2,W,2,1,bg);

        for(int y=shore;y<H;y++){
            int d=y-shore;
            box(0,y,W,1,1,mix(glass,bg,.2+.007*d));
            for(int x=0;x<W;){
                int len=2+roll(9);
                int ray=std::clamp(x+roll(7+d/5)-3-d/10,0,W-1);
                Color reflected=pixels[(shore-1-std::min(175,d*2+roll(6)))*W+ray];
                box(x,y,len,1,(.26+roll(6)*.1)*(1-d*.007),reflected);
                x+=len+roll(4);
            }
            for(int i=0;i<5;i++){
                int x=roll(W),width=3+roll(20);
                box(x,y,width,1,.13+roll(20)*.01,haze);
            }
            if(y%3){
                auto x=sun.x+roll(41)-25;
                box(x,y,4+roll(19),1,sunlight*.7,sun.tint);
            }
        }
        if(!moving){
            for(int i=0;i<12;i++){
                int x=93+roll(90),y=309+roll(5);
                box(x,y,18+roll(35),1,.48,haze);
            }
            ferry(paint,light,steel,glass);
            for(int i=0;i<12;i++){
                int x=187+roll(81),y=311+roll(7);
                box(x,y,6+roll(16),1,.55,bg);
            }
        }
    }

    template<class Paint>
    static void wheel(Paint paint,double angle,Color steel,Color cityLight){
        for(int i=0;i<12;i++){
            double a=angle+i*3.14159265/6;
            for(int j=0;j<19;j++)paint(365+cos(a)*j,242+sin(a)*j,1,1,.6,steel);
            paint(364+cos(a)*19,241+sin(a)*19,3,3,.95,cityLight);
        }
    }

    // Double-ended ferry, green vehicle deck and twin pilot houses.
    template<class Paint>
    static void ferry(Paint paint,double light,Color steel,Color glass){
        constexpr Color lamps=0xffd38d;
        for(int i=0;i<8;i++)paint(181+i,303+i,106-2*i,1,1,bg);
        paint(182,303,104,3,1,0x27a479);
        paint(190,295,88,8,1,steel);
        paint(187,294,94,2,1,bg);
        for(int x=193;x<277;x+=5)paint(x,297,3,4,1,light>.6?glass:lamps);
        for(int x:{200,254}){
            paint(x,288,14,6,1,steel);
            paint(x-1,287,16,2,1,bg);
            paint(x+2,289,10,3,1,glass);
        }
        paint(229,283,10,11,1,bg);
        paint(229,286,10,3,1,0x27a479);
        paint(222,278,2,16,1,steel);
        paint(219,281,8,1,1,steel);
    }

    // Crater Lake from the south rim. Keep the shoreline and the island
    // independent of time so the light moves over a fixed landscape.
    void craterLake(double light,double warm,const Sun& sun,double sunlight){
        const double day=smooth(light*2.4+.36*warm);
        auto tone=[&](Color dark,Color noon,Color twilight){
            return mix(dark,mix(noon,twilight,warm),day);
        };
        Color snow=tone(0x64ab96,0xd6faff,0xffd9af);
        Color cliff=tone(0x195149,0x526f8e,0x835778);
        Color fir=tone(0x082722,0x0a4549,0x243443);
        Color rock=tone(0x18453a,0x648689,0xaa6b59);
        Color far=tone(0x145149,0x196bd1,0xb16e92);
        Color deep=tone(0x021511,0x031a69,0x0e2259);
        Color shoal=tone(0x317f69,0x32dacf,0xec9c82);
        uint32_t seed=1997;
        auto roll=[&](int n){seed=seed*1664525u+1013904223u;return int((seed>>8)%n);};
        const double east=std::clamp((320-sun.x)/200.,-1.,1.)*day;
        std::array<int,W> shore{};
        // The caldera wraps toward the viewer on either side of the lake.
        constexpr std::pair<int,int> rim[]={
            {0,135},{28,144},{52,161},{85,176},{110,175},{124,162},{156,170},
            {169,190},{200,196},{226,191},{257,201},{275,200},{296,192},{315,201},
            {349,196},{377,199},{418,190},{437,194},{462,183},{481,172},{497,179},
            {528,176},{550,167},{578,171},{611,138},{640,132}};
        int segment=1;
        double noise=0;
        for(int x=0;x<W;x+=2){
            while(x>=rim[segment].first)++segment;
            auto [x0,y0]=rim[segment-1];
            auto [x1,y1]=rim[segment];
            double slope=double(y1-y0)/(x1-x0);
            noise=.68*noise+(roll(7)-3)*.55;
            double edge=std::abs((x-320)/320.);
            int top=int(y0+slope*(x-x0)+noise+1.5*sin(x*.17));
            int base=int(223+44*pow(edge,3)+2*sin(x*.081)+sin(x*.19));
            shore[x]=shore[x+1]=base;
            skyline[x]=skyline[x+1]=top;
            int flume=int(6*sin(x*.24)+3*sin(x*.52)+roll(4));
            for(int y=top;y<=base;++y){
                int depth=y-top;
                double t=double(depth)/(base-top);
                int u=x+int((x<320?-1:1)*depth*.42);
                double face=.46-.33*east*slope+.17*sin(u*.18)+.09*sin(u*.48);
                auto stone=mix(fir,cliff,face+.28);
                if(depth<3+flume*(1-t)&&t<.76)
                    stone=mix(stone,snow,.58+.5*face);
                if(t>.35+.16*sin(x*.064)+.09*sin(u*.26)+roll(4)*.027)
                    stone=mix(stone,fir,.52+.44*t);
                if(t>.93)stone=mix(rock,cliff,.35);
                stone=mix(stone,snow,(1-edge)*.18);
                pixels[y*W+x]=pixels[y*W+x+1]=stone;
            }
        }
        // Broken reflections of the headlands in the blue basin.
        for(int x=0;x<W;x+=2){
            for(int y=shore[x]+1;y<H;y++){
                int d=y-shore[x];
                auto water=mix(far,deep,smooth((y-217)/119.));
                int ray=std::clamp(x+roll(7)-3,0,W-1);
                int sy=shore[ray]-d*2-roll(5);
                if(sy>=skyline[ray])water=mix(water,pixels[sy*W+ray],.56*(1-smooth(d/31.)));
                if(d<6)water=mix(water,shoal,.78*(1.-d/6.));
                pixels[y*W+x]=pixels[y*W+x+1]=water;
            }
        }
        for(int j=0;j<980;j++){
            int y=225+roll(135),x=roll(W);
            if(y<=shore[x]+3)continue;
            int length=2+roll(3+(y-220)/8);
            box(x,y,length,1,.04+.02*roll(8),j%4?shoal:snow);
            if(j%4==0){
                int w=4+roll(16);
                double center=sun.x+(roll(101)-50)*(y-194)/168.;
                double glow=sunlight*(.25+.08*roll(10));
                if(y>shore[std::clamp(int(center),0,W-1)]+2)
                    box(center-w/2,y,w,1,glow,sun.tint);
            }
        }

        // Wizard Island: a shallow summit crater, forested cinder cone and
        // an irregular apron of lava reaching into turquoise shallows.
        seed=1863;
        noise=0;
        for(int x=108;x<350;x+=2){
            double d=x-209;
            int beach=int(274+12*cos(d*.014)+2*sin(x*.15)+roll(3));
            int crest=int(222+std::max(0.,std::abs(d)-12)*.65+noise);
            noise=.58*noise+roll(4)-1.5;
            crest+=int(4*exp(-d*d/49.));
            crest=std::min(crest,int(265+4*sin(x*.069)+3*cos(x*.16)));
            crest+=int(std::max(0.,std::abs(d-17)-83)*.55);
            if(crest>=beach)continue;
            int trees=crest<230?0:roll(7);
            for(int y=crest-trees;y<=beach;y++){
                double slope=(d+sin(.17*x)*8)/(y-201.);
                double shade=.44-east*std::clamp(slope,-1.,1.)*.29+.12*sin(13*slope);
                Color c=mix(bg,fir,shade+.27);
                if(y<crest+4||y>beach-3||roll(14)==0)c=mix(c,rock,shade);
                if(y<crest)c=fir;
                if(y<crest+2&&std::abs(d)<15)c=mix(rock,snow,.43);
                if(y>=crest+2&&y<crest+8&&std::abs(d)<14)c=mix(rock,fir,.68);
                if(y>241&&y<beach-5&&roll(28)==0)
                    box(x-1,y-4,2,5,.85,fir);
                pixels[y*W+x]=pixels[y*W+x+1]=c;
            }
            box(x,beach+1,2,2+roll(3),.83,shoal);
            for(int j=4;j<(beach-crest)/2+4;j+=2){
                int dx=roll(7)-3;
                box(x+dx,beach+j,3+roll(6),1,.48,fir);
            }
        }

        // Rim-side conifers frame the view, clear of the clock and readouts.
        seed=1984;
        auto pine=[&](int x,int y,int h){
            int top=y-h;
            box(x-1,top,3,h,1,bg);
            for(int i=2;i<h*9/10;i+=2){
                int spread=1+int((.12*i+h*.03)*(.48+.1*roll(8)));
                for(int side:{-1,1}){
                    int w=spread+roll(3);
                    for(int j=0;j<=w;j+=2){
                        int p=x+j*side;
                        int v=top+i+j/3+roll(3);
                        box(p,v,3,3+roll(4),1,bg);
                        if(p>=0&&p<W)skyline[p]=std::min(skyline[p],v);
                    }
                    if(roll(5)==0)box(x+w*side,top+i+w/3,3,1,.44,rock);
                }
            }
        };
        for(int x=0;x<W;x+=2){
            int edge=std::min(x,W-x);
            int y=282+int(.43*edge+7*sin(x*.07)+4*sin(x*.17))+roll(6);
            if(y>=H)continue;
            box(x,y,2,H-y,1,bg);
            if(x%10==0)pine(x,y,13+roll(22)+std::max(0,62-edge));
        }
        pine(39,306,181);pine(82,323,105);
        pine(576,322,94);pine(613,308,161);
    }

    void landscape(double hour,double cover=0,int scene=Lake,double phase=0){
        // Restart the same random sequence so the terrain stays fixed all day.
        int64_t seed=387;
        auto rnd=[&](){seed=seed*16807%2147483647;return seed/2147483647.;};
        double light=smooth((7.5-std::abs(hour-12))/3);
        daylight=light;
        double warm=1-smooth(std::abs(std::abs(hour-12)-6)/2);
        double night=(1-smooth((light-.02)/.44))*(1-cover);
        Color gold=mix(0xffda90,0xff976c,smooth((hour-10)/4));
        Color haze=mix(0x69edd4,gold,warm);
        const Sun sun=sunAt(hour);
        const double sunlight=smooth(light*3)*(1-cover);
        for(int y=0;y<270;y+=2){
            double f=y/270.,edge=warm*exp(-pow((y-203)/62.,2));
            box(0,y,W,2,light*(.045+.6*f*f),0x52d0dc);
            box(0,y,W,2,edge*.53,gold);
        }
        for(int j=0;j<145;j++){
            int x=rnd()*W,y=rnd()*210;
            double a=(.2+rnd()*.6)*night;
            if(x>107&&x<531&&y>22&&y<183)continue;
            box(x,y,2,2,a);
            if(j%11==0){box(x-2,y,6,2,a);box(x,y-2,2,6,a);}
        }
        auto disk=[&](double x,double y,int r,double a,Color tint){
            for(int k=5;k>=0;k--){
                int radius=r+k*8;
                for(int v=-radius;v<=radius;v+=k?2:1){
                    int w=sqrt(radius*radius-v*v);
                    if(!k&&v>r*.4&&v%4==0)continue;
                    box(x-w,y+v,w*2+1,k?2:1,k?.036*a:a,tint);
                }
            }
        };
        if(sunlight>0)disk(sun.x,sun.y,sun.radius,sunlight,sun.tint);
        moon(phase,night);
        const int clouds[][3]={{-15,79,100},{26,146,145},{480,158,137},{550,88,120},{248,201,108}};
        if(!cover&&!moving)for(auto [x,y,w]:clouds){
            for(int v=0;v<10;v++)
                box(x+v*3+sin(v*1.7+x)*5,y-v*2,w*(1-v/11.),2,light*(.12+.12*cos(v)),haze);
            box(x-10,y+5,w+21,2,light*.36,haze);
        }
        if(cover)box(0,0,W,270,cover*.32,bg);
        // Keep rain rings below Wizard Island's nearest shore.
        rippleStart=(scene==Lake||scene==Photos)?290:275;
        if(scene==Seattle)return seattle(light,haze,sun,sunlight);
        if(scene==Canyon)return canyon(light,warm,sun,sunlight);
        craterLake(light,warm,sun,sunlight);
    }
    // Two sliding box passes approximate the preview's soft phosphor bloom.
    void bloom(){
        auto soft=pixels;
        for(int pass=0;pass<2;pass++){
            for(int step:{1,W}){
                auto src=soft;
                int length=step==1?W:H;
                for(int line=0;line<W*H/length;line++){
                    int base=step==1?line*W:line;
                    int sum[3]={};
                    auto add=[&](int i,int sign){
                        Color v=src[base+std::clamp(i,0,length-1)*step];
                        for(int k=0;k<3;k++)sum[k]+=sign*int((v>>(8*k))&255);
                    };
                    for(int i=-4;i<=4;i++)add(i,1);
                    for(int i=0;i<length;i++){
                        soft[base+i*step]=sum[0]/9+((sum[1]/9)<<8)+((sum[2]/9)<<16);
                        add(i-4,-1);add(i+5,1);
                    }
                }
            }
        }
        for(int i=0;i<W*H;i++){
            Color out=0;
            for(int k:{0,8,16}){
                int v=((pixels[i]>>k)&255)+(((soft[i]>>k)&255)*3/8);
                out|=Color(std::min(v,255))<<k;
            }
            pixels[i]=out;
        }
    }
    void draw(std::tm local,bool scan=true,bool glow=true,bool military=false,double solarHour=-1,double cover=0,
              int scene=Lake,double phase=0,const std::vector<Color>* photo=nullptr,Shift offset={}){
        shift=offset;
        std::fill(pixels.begin(),pixels.end(),bg);
        const double hour=solarHour<0?local.tm_hour+local.tm_min/60.:solarHour;
        if(photo&&photo->size()==pixels.size()){
            pixels=*photo;
            for(int y=0;y<H;y++)
                box(0,y,W,1,.19+.56*smooth((233-y)/100.)+.5*smooth((y-259)/74.),bg);
        }else landscape(hour,cover,scene,phase);
        std::fill(foreground.begin(),foreground.end(),0);
        protect=true;
        char date[48],clock[8];
        strftime(date,sizeof date,"%A  %d %b",&local);
        strftime(clock,sizeof clock,military?"%H:%M":"%I:%M",&local);
        for(char& ch:date){if(!ch)break;if(ch>='a'&&ch<='z')ch-=32;}
        text(date,321+shift.x,171+shift.y,2,.92,true,bg,2);
        // Outline only the strokes, leaving the sun visible between them.
        const auto sun=sunAt(hour);
        if(photo||(sun.y+sun.radius>=48 && sun.y-sun.radius<=145)){
            for(int dx:{-2,2})for(int dy:{-2,2}){
                text(clock,310+shift.x+dx,51+shift.y+dy,13,1,true,bg);
            }
            for(int dx:{-1,1})for(int dy:{-1,1})
                if(!military)text(local.tm_hour<12?"AM":"PM",508+shift.x+dx,128+shift.y+dy,2,1,false,bg);
        }
        text(clock,310+shift.x,51+shift.y,13,1,true);
        if(!military)text(local.tm_hour<12?"AM":"PM",508+shift.x,128+shift.y,2,.85);
        text(date,320+shift.x,169+shift.y,2,.98,true,ink,2);
        text(">",28+shift.x,328+shift.y,2);
        protect=false;
        for(int y=327;y<344;y++)std::fill_n(foreground.begin()+(y+shift.y)*W+43+shift.x,12,1);
        if(glow)bloom();
        if(scan)for(int y=1;y<H;y+=2)box(0,y,W,1,.14,bg);
    }
};
}
