#pragma once
#include "../../examples/radio/styles.hpp"
#include "renderer.hpp"

struct Scene {
    static constexpr std::array<amber8::Item,4> items{{{"INBOX"},{"CONTACTS"},{"MAP"},{"SETTINGS"}}};
    amber8::Menu<4> menu{items};
    amber8::Invalidation dirty;
    int newest=9, scroll=0, signal=4;
    bool ice=false;

    void event(int tick,std::string_view mode) {
        if (mode=="idle") return;
        dirty.invalidate();
        signal=1+tick%5;
        if (mode=="partial") return;
        menu.press(tick%7 ? amber8::Key::right : amber8::Key::left);
        if (tick%15==0) ++newest;
        scroll=(tick/10)%4;
        ice=(tick/45)%2;
    }

    bool paint(Renderer& r,bool partial) {
        if (!dirty.consume()) return false;
        auto c=amber8::ramp((ice?demo::ice:demo::amber).accent);
        if (partial) r.rect({486,8,140,30},c[0]); else r.rect({0,0,640,360},c[0]);
        for (int i=0;i<5;++i) r.rect({490+i*10,32-4*(i+1),7,4*(i+1)},c[i<signal?7:2]);
        r.rect({558,14,54,18},c[6]);
        r.rect({612,19,4,8},c[6]);
        r.rect({560,16,50,14},c[0]);
        r.rect({562,18,36,10},c[6]);
        if (partial) return true;
        constexpr const char* ridge[]={"00070000","00656000","06544600","54332350","32111234"};
        for (int y=0;y<5;++y) for (int x=0;x<8;++x)
            r.rect({16+x*5,10+y*5,5,5},c[ridge[y][x]-'0']);
        label(r,74,16,"RNET  /  NORTH RIDGE",c[7]);
        r.rect({16,44,608,2},c[4]);
        constexpr const char* messages[]={"BASE    ALL STATIONS CHECK IN","RIDGE   SIGNAL GOOD AT SUMMIT",
            "CAMP    TWO RADIOS READY","RELAY   ROUTE VIA NORTH PASS","LAKE    BACK AT THE DOCK"};
        for (int i=0;i<9;++i) {
            int n=newest-scroll-8+i;
            char id[8];
            std::snprintf(id,sizeof id,"%04d",(n+10000)%10000);
            label(r,18,60+28*i,id,c[4]);
            label(r,100,60+28*i,messages[(n+10)%5],c[i==8?7:6]);
        }
        for (int i=0;i<4;++i) {
            bool selected=menu.selected()==unsigned(i);
            r.rect({16+i*154,316,146,34},c[selected?7:2]);
            label(r,30+i*154,326,items[i].title,c[selected?0:7]);
        }
        return true;
    }
};
