#pragma once
#include "lake.hpp"

namespace effects {
// Pick one event per time window, independent of frame rate. A missed frame
// never changes the animal, its position, or the schedule of later events.
struct Event {
    double age;
    uint32_t seed;
    static uint32_t hash(uint32_t v){
        v^=v>>16; v*=0x7feb352d; v^=v>>15; v*=0x846ca68b;
        return v^(v>>16);
    }
    static Event at(double t,uint32_t seed,int period,int jitter){
        auto cycle=uint32_t(t/period);
        auto value=hash(seed+cycle);
        return {t-cycle*period-int(value%jitter),hash(value)};
    }
};

struct Activity {
    int scene=-1;
    double time=0;
    Event birds{-1,0},fish{-1,0},star{-1,0};
    Activity()=default;
    Activity(int landscape,double seconds,uint32_t seed,double preview=-1):
        scene(landscape),time(seconds){
        seed+=scene*593;
        birds=Event::at(time,seed+19,86,60);
        fish=Event::at(time,seed+133,111,86);
        star=Event::at(time,seed+307,232,195);
        if(preview>=0){
            birds={preview,790};
            fish={preview-2,4};
            star={preview-6,7};
        }
    }
    bool flock()const{return birds.age>=0&&birds.age<21;}
    bool jumping()const{return scene==lake::Lake&&fish.age>=0&&fish.age<3;}
    bool shooting()const{return star.age>=0&&star.age<1.1;}
    int interval()const{
        if(scene<0)return 0;
        if(jumping()||shooting())return 40;
        if(flock())return 67;
        return scene==lake::Seattle?100:200;
    }
};

// Shared wing motion for the clock's distant birds and Sound Rescue.
inline double wingSlope(double phase,bool condor){
    double wing=condor?.5+.18*sin(phase*2):.35+.13*sin(phase*3);
    if(fmod(phase,3.8)<1.9)wing+=.68*sin(phase*9.92);
    return wing;
}
inline int wingRise(int j,int span,double wing){
    double u=double(j)/span;
    return int(std::round(u*wing*span*.57+1.5*sin(u*3.14)));
}

// Paint only the moving details over a fresh copy of the cached landscape.
class Living {
    using Color=lake::Color;
    lake::Frame& dst;
    const lake::Frame& base;
    Color tint;
    bool scan;
    void dot(int x,int y,Color color,double opacity=1){
        if(x<0||x>=lake::W||y<0||y>=lake::H)return;
        auto index=y*lake::W+x;
        if(base.foreground[index])return;
        if(tint!=lake::ink)color=lake::mix(0,tint,((color>>8)&255)/255.);
        if(scan&&(y&1))color=lake::mix(color,lake::bg,.14);
        dst.pixels[index]=lake::mix(dst.pixels[index],color,opacity);
    }
    void line(int x,int y,int w,Color c,double alpha=1){
        for(int k=0;k<w;k++)dot(x+k,y,c,alpha);
    }
    void birds(const Activity& a){
        auto seed=a.birds.seed;
        int dir=seed&1?-1:1;
        int count=1+(seed>>1)%4;
        bool condor=a.scene==lake::Canyon;
        double t=a.birds.age;
        double speed=condor?37:42+(seed>>7)%10;
        for(int n=0;n<count;n++){
            double phase=t+.19*n;
            int x=int(std::round((dir==1?-16:656)+dir*(speed*t-n*21)));
            if(x< -16||x>656)continue;
            int y=55+(seed>>3)%76+int(9*sin(.55*phase)+13*cos(x*.008+n*.45))
                  +(n%2?1:-1)*n*7;
            double wing=wingSlope(phase,condor);
            int span=condor?11:7+n%2;
            Color edge=lake::mix(0x7ac3a7,0x021511,base.daylight*lake::smooth((y-55)/70.));
            for(int side:{-1,1})for(int j=1;j<=span;j++){
                int v=wingRise(j,span,wing);
                dot(x+j*side,y-v-1,0xb7ffda,.34*base.daylight);
                dot(x+j*side,y-v,edge,.95);
                if(j<span*.7)dot(x+j*side,y-v+1,edge,.8);
            }
            line(x-2,y,5,edge);
            line(x-1,y+1,3,edge);
            dot(x+dir*2,y-1,edge);
        }
    }
    void trout(const Event& e){
        int dir=e.seed&1?-1:1;
        int center=373+(e.seed>>1)%52;
        int water=293+(e.seed>>10)%8;
        double t=e.age;
        auto splash=[&](int x,double s){
            if(s<0||s>=1.75)return;
            double fade=1-s/1.75;
            for(int ring=0;ring<2;ring++){
                double r=3+15*s-ring*5;
                if(r<=0)continue;
                for(int i=0;i<58;i++){
                    double theta=i*.10833;
                    dot(x+int(r*cos(theta)),water+int(.19*r*sin(theta)),lake::ink,.52*fade);
                }
            }
            for(int j=0;j<10;j++){
                double v=s*(1.65+.19*(j%4));
                if(v<1)dot(x+int((j-4.5)*4*v),water-int((30+j*2)*v*(1-v)),0xd6ffec,.9-v*.5);
            }
        };
        splash(center-24*dir,t);
        splash(center+24*dir,t-1.16);
        if(t>=1.16)return;
        // Follow the tangent of a ballistic arc, flexing the tail in flight.
        double u=t/1.16;
        double x=center+dir*48*(u-.5),y=water-112*u*(1-u);
        double angle=atan2(112*(2*u-1),48.);
        double c=cos(angle),s=sin(angle);
        for(int j=-12;j<=12;j++)for(int i=-12;i<=12;i++){
            if(y+j>water)continue;
            double along=dir*i*c+j*s,across=-dir*i*s+j*c;
            if(along< -4)across+=sin(18*t)*(-along-4)*.32;
            bool tail=along< -5&&along>=-10&&std::abs(across)<(-along-4)*.68;
            bool fin=along>=-3&&along<=0&&across<0&&across>=-5-along*.5;
            bool body=along*along/43+across*across/8.6<=1;
            if(!tail&&!fin&&!body)continue;
            Color color=across<-.8?0x103f38:across<.6?0xfb996f:0xd6ffe2;
            if(!body)color=0x55bc99;
            if(along>3&&along<5&&across>=-1&&across<1)color=lake::bg;
            dot(int(std::round(x))+i,int(std::round(y))+j,color);
        }
    }
    void harbour(double t){
        double light=base.daylight;
        Color steel=lake::mix(0x669d90,0xc6f3df,light);
        auto brush=[&](double x,double y,int w,int h,double alpha,Color c){
            for(int i=0;i<h;i++)line(int(std::round(x)),int(std::round(y))+i,w,c,alpha);
        };
        lake::Frame::wheel(brush,t*.074,steel,0xffefac);
        for(auto [x,y]:base.windows){
            double glow=.5+.5*sin(t*.42+x*13+y);
            if(glow>.8)brush(x,y,2,2,(glow-.8)*2.5*(1-light),0xffdc91);
        }
        // Reverse only while beyond the piers. Both pilot houses face out.
        double leg=fmod(t+34.,180.);
        int dir=leg<90?1:-1;
        int x=int(std::round(320+dir*(fmod(leg,90.)-45)*10));
        int y=dir>0?299:294;
        for(int i=0;i<42;i++){
            int d=int(fmod(t*23+i*19,106.));
            int px=x-dir*(44+d);
            line(px,y+(i%2?1:-1)*(d/19+i%3),5+i%12,lake::ink,.57*(1-d/106.));
        }
        for(int i=0;i<16;i++)
            line(x-51+(i*23)%92,y+1+i%6,6+i%10,lake::bg,.5);
        lake::Frame::ferry([&](int u,int v,int w,int h,double opacity,Color color){
            brush(x+u-234,y+v-310,w,h,opacity,color);
        },light,steel,lake::mix(0x092924,0x126374,light));
        dot(x+dir*49,y-7,0xffb18a);
    }
    void water(double t){
        for(int i=0;i<90;i++){
            int x=175+(i*149)%289,y=290+(i*17)%64;
            if(i%3==0){x=347+i*43%150;y=241+i*11%46;}
            double pulse=sin(t*1.7+i*28.);
            if(pulse>.42)line(x+int(2*sin(t+i)),y,3+i%10,lake::ink,.41*(pulse-.42));
        }
        // Thin mist gathers just above the far water at twilight.
        double strength=.085*(1-base.daylight);
        if(strength>0)for(int x=260;x<526;x+=2){
            double u=x*.037-t*.12;
            int y=237+int(3*sin(u));
            for(int j=-4;j<=4;j++)line(x,y+j,2,lake::ink,strength*(1-std::abs(j)*.2)*(.5+.5*cos(u)));
        }
    }
    void shadows(double t){
        for(int x=0;x<lake::W;x+=2){
            double u=(x-t*4)*.022;
            double depth=.18*base.daylight*std::max(0.,sin(u)+.25*cos(2*u));
            if(depth<=0)continue;
            for(int y=base.skyline[x];y<272;y+=2){
                double f=depth*std::max(0.,1-std::abs(y-224-18*cos(u))/36.);
                if(f>0)for(int j=0;j<2;j++)line(x,y+j,2,lake::bg,f);
            }
        }
    }
public:
    Living(lake::Frame& target,const lake::Frame& frame,Color color,bool lines):
        dst(target),base(frame),tint(color),scan(lines){}
    void draw(const Activity& a,double cloud){
        if(cloud==0&&base.daylight>0){
            // Sparse high cirrus drifts more slowly than the weather layer.
            for(int b=0;b<4;b++){
                int left=int(fmod(97+221*b+a.time*(.9+.25*b),840.))-160;
                for(int j=0;j<7;j++){
                    int y=42+39*b-2*j;
                    for(int x=left+4*j;x<left+121-10*j;x++)
                        if(x>=0&&x<lake::W&&y<base.skyline[x])
                            dot(x,y,tint,base.daylight*(.11+.08*cos(j*3.)));
                }
            }
        }
        if(a.scene==lake::Seattle)harbour(a.time);
        if(a.scene==lake::Lake){
            water(a.time);
            if(a.jumping())trout(a.fish);
        }
        if(a.scene==lake::Canyon)shadows(a.time);
        if(a.flock())birds(a);
        if(a.shooting()&&base.daylight<.25&&cloud<.6){
            int x=80+a.star.seed%470;
            int dir=x<320?1:-1;
            for(int j=0;j<28;j++){
                double f=a.star.age-j*.008;
                if(f>=0&&f<.85)dot(x+dir*int(f*117),8+int(f*43),0xd2ffe8,
                    sin(f*3.695)*(1-j/28.)*(1-cloud));
            }
        }
    }
};
}
