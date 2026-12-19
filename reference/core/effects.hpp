#pragma once
#include "lake.hpp"
#include "weather.hpp"
#include "living.hpp"

namespace effects {
enum Sky { Clear, Clouds, Rain, Snow, Storm, Fog };
inline constexpr const char* labels[]={"LIVE","CLOUDS","RAIN","SNOW","STORM","FOG","CLEAR"};
struct Air {
    Sky sky=Clear;
    double wind=0,cover=0;
    int count=0;

    int interval()const{
        switch(sky){
            case Rain:case Storm:return 50;
            case Snow:return 83;
            case Fog:case Clouds:return 250;
            default:return 0;
        }
    }
};
inline Air conditions(const meteo::Report& report,std::time_t now,int preview){
    constexpr int sample[]={0,3,63,73,95,45,0};
    if(!preview&&report.stale(now))return {};
    int code=preview?sample[preview]:report.code;
    double wind=preview?0.52:std::clamp(-std::sin(report.direction*0.01745329252)*report.wind/30.,-1.,1.);
    auto kind=meteo::condition(code);
    if(kind=="STORM")return {Storm,wind,.95,220};
    if(kind=="SNOW")return {Snow,wind,.68,code==71?82:code==75?220:150};
    if(kind=="RAIN"||kind=="ICE"||kind=="DRIZZLE")
        return {Rain,wind,.78,code<60?55:code==65||code==82?240:145};
    if(kind=="FOG")return {Fog,wind,.6,0};
    if(code>=1&&code<=3)return {Clouds,wind,code==1?.2:code==2?.45:.8,0};
    return {};
}

// The expensive terrain, clock and CRT glow are rendered only on a base change.
// Compose moving pixels from that same frame every time, without leaving trails.
class Layer {
    using Color=lake::Color;
    static constexpr int W=lake::W,H=lake::H;
    lake::Frame result;
    const unsigned char* mask=nullptr;
    std::array<int,W> skyline{};
    Color tint=lake::ink;
    bool scan=true;
    static int wrap(int v,int width){return (v%width+width)%width;}

    void spot(int x,int y,double alpha){
        if(x<0||x>=W||y<0||y>=H)return;
        if(mask[y*W+x])return;
        Color& p=result.pixels[y*W+x];
        p=lake::mix(p,tint,alpha*(scan&&(y&1)?.76:1.));
    }
    void clouds(const Air& a,double t){
        // Stepped banks at three distances, clipped to the mountain ridge.
        for(int band=0;band<3;band++){
            double speed=(1.6+band*1.1)*(a.wind<0?-1:1)*(1+std::abs(a.wind)*2);
            int drift=int(t*speed);
            for(int x=0;x<W;x+=2){
                double u=(x-drift)*.013+band*13;
                double bank=sin(u*1.3)+.56*sin(u*3.1)+.3*cos(u*7.3);
                int depth=int((bank+2.3*a.cover-.7)*(band==2?9:13));
                if(depth<2)continue;
                int floor=38+band*66+int(5*sin(u*.8));

                for(int y=floor-depth;y<=floor+4&&y<skyline[x];y+=2){
                    double alpha=(.045+.11*a.cover)*(y>floor?.38:y==floor-depth?1.35:1.);
                    if(a.sky==Fog)alpha*=.78;
                    for(int j=0;j<2;j++)for(int k=0;k<2;k++)spot(x+j,y+k,alpha);
                }
            }
        }
    }
    void fog(const Air& a,double t){
        // Long, low bands cross the foothills and gather along the waterline.
        for(int x=0;x<W;x+=2){
            double u=(x-(a.wind<0?-1:1)*t*4)*.023;
            double edge=std::min(1.,std::min(x,W-x)/128.);
            for(int b=0;b<3;b++){
                int center=207+32*b+int(4*sin(u+b*5)+3*sin(u*.41+b));
                double density=(.11+b*.045+.045*cos(u*1.34+b*2))*edge;
                for(int v=-18;v<=18;v++){
                    double opacity=density*(1-std::abs(v)/19.)*(v%4==0?1.18:1);
                    spot(x,center+v,opacity);spot(x+1,center+v,opacity);
                }
            }
        }
    }
    void bolt(double t){
        // A single local fade with no full-screen flash. First preview at 1.5 s.
        int cycle=int(t/31.);
        double phase=t-cycle*31.-1.5;
        if(phase<0||phase>=.85)return;
        double shine=std::min(1.,phase*8)*(1-phase/.85);
        int side=cycle%2?-1:1;
        int x=side>0?69:570;
        uint32_t seed=71+cycle;
        for(int y=38;y<skyline[x];y+=2){
            seed=seed*1664525u+1013904223u;
            int step=int(seed>>30)-1;
            if(y%26==0)step=-8;
            else if(y%26<10)step+=2;
            int next=std::clamp(x+side*step,18,W-19);
            for(int j=-17;j<=17;j++)
                spot(x+j,y,.16*shine*(1-std::abs(j)/18.));
            for(int j=std::min(x,next);j<=std::max(x,next)+1;j++){
                spot(j,y,shine);spot(j,y+1,shine);
            }
            if(y==90||y==116)for(int j=1;j<26;j++){
                spot(x+side*(j+j/4),y+j+int(3*sin(j*.4)),shine*.6);
            }
            x=next;
        }
    }
    void precipitation(const Air& a,double t,int rippleStart){
        uint32_t seed=12345;
        auto random=[&](){seed=seed*1664525u+1013904223u;return (seed>>8)/16777216.;};
        for(int i=0;i<a.count;i++){
            double depth=random(),origin=random()*W,phase=random()*400;
            bool snow=a.sky==Snow;
            double speed=snow?13+depth*28:86+depth*106;
            double drift=a.wind*(snow?23:86)*(depth+.45);
            int x=wrap(int(origin+drift*t+(snow?9*sin(phase+t*.87):0)),W);
            int y=wrap(int(phase+t*speed),H+14)-12;
            if(snow){
                double alpha=.29+.63*depth;
                spot(x,y,alpha);spot(x+1,y,alpha);spot(x,y+1,alpha);spot(x+1,y+1,alpha);
                if(depth>.85){
                    spot(x-1,y,alpha*.6);spot(x+2,y,alpha*.6);
                    spot(x,y-1,alpha*.6);spot(x,y+2,alpha*.6);
                }
            }else{
                int length=4+int(depth*7);
                for(int j=0;j<length;j++)
                    spot(x-int(std::round(j*drift/speed)),y-j,(.2+.48*depth)*(1-j*.8/length));
            }
        }
        if(a.sky==Rain||a.sky==Storm){
            for(int i=0;i<16;i++){
                double f=t*1.7+random(),y=rippleStart+random()*(326-rippleStart);
                int x=320+int((random()-.5)*(420-5*(y-275)));
                f-=int(f);
                int radius=1+int(f*8);
                for(int j=-radius;j<=radius;j++)spot(x+j,int(y)+(std::abs(j)<radius?1:0),.32*(1-f));
            }
        }
    }
public:
    const Color* compose(const lake::Frame& base,const Air& a,double t,Color color,bool lines,int preview,const Activity& activity={}){
        result.pixels=base.pixels;
        mask=base.foreground.data();
        skyline=base.skyline;
        tint=color;scan=lines;
        if(activity.scene>=0)Living(result,base,tint,scan).draw(activity,a.cover);
        if(a.sky==Fog)fog(a,t);
        else if(a.sky!=Clear)clouds(a,t);
        if(a.sky==Storm)bolt(t);
        if(a.count)precipitation(a,t,base.rippleStart);
        if(preview){
            auto& badge=result;
            badge.box(214,318,212,32,.86,lake::bg);
            badge.text(std::string("W ")+labels[preview]+"  0 LIVE",320,327,2,.92,true,tint);
        }
        return result.pixels.data();
    }
};
}
