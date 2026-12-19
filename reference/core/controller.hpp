#pragma once
#include "lakeside.hpp"

namespace runtime {

// Both hosts supply monotonic milliseconds for interaction and a separate
// wall clock for the scene. Pixels remain valid until the next render.
struct Presentation {
    const lake::Color* pixels=nullptr;
    bool updated=false,cursor=false;
    int x=0,y=0,brightness=255;
    lake::Color color=lake::ink;
};

class Controller {
    lakeside::Screen frame;
    effects::Layer animation;
    const lake::Color* pixels=nullptr;
    uint32_t seed;
    uint64_t lastTick=0,activeMs=0,skyStart=0,demoUntil=0,nextFrame=0;
    std::time_t lastMinute=-1;
    std::time_t shownStart=0,dismissedStart=0;
    int shownMinutes=0;
    double previousCover=-1;
    int interval=0;
    bool dirty=true;

public:
    lakeside::UI ui;
    int preview=0,sky=0;
    bool grid=false,scan=true,glow=true;

    explicit Controller(uint32_t animationSeed):seed(animationSeed){}
    void invalidate(){dirty=true;}
    bool playing()const{return ui.page==lakeside::Rescue&&ui.game.active();}
    bool album()const{
        return ui.page==lakeside::Lake&&!grid&&!preview&&!sky&&ui.artPreview<0;
    }
    bool reminding()const{return shownStart!=0;}
    const lakeside::Appointment* reminder(std::time_t wall)const{
        int leadMinutes=lakeside::reminderMinutes[ui.prefs[lakeside::Reminder]];
        if(!leadMinutes||ui.page!=lakeside::Lake||grid||preview||sky||!ui.agenda.fresh(wall))return nullptr;
        auto event=ui.agenda.upcoming(wall);
        if(!event||event->start==dismissedStart||event->start-wall>leadMinutes*60)return nullptr;
        return event;
    }
    void demo(bool enabled){demoUntil=enabled?activeMs+21000:0;invalidate();}
    void setSky(int value){sky=value;skyStart=activeMs;grid=false;invalidate();}
    void setPreview(int value){preview=value;grid=false;invalidate();}
    void blur(){
        if(ui.page==lakeside::Rescue){ui.game.pause();invalidate();}
    }
    // Exclude suspended browser time without advancing the simulation.
    void rebase(uint64_t now){lastTick=now;invalidate();}
    void advance(uint64_t now,bool dim=false){
        auto delta=now-lastTick;
        lastTick=now;
        if(!dim&&ui.page==lakeside::Lake&&!grid)activeMs+=delta;
        if(playing()){
            ui.game.advance(delta/1000.);
            if(!playing())invalidate();
        }
    }
    void release(int key){
        if(ui.page==lakeside::Rescue)ui.game.key(key,false);
    }
    enum class Save {None,Preferences,Scores};
    Save press(int key,uint64_t now){
        using namespace lakeside;
        if(reminding()){
            if(key==Escape){
                dismissedStart=shownStart;
                shownStart=0;
                invalidate();
            }
            return Save::None;
        }
        if(ui.page==Lake&&!ui.clockTyping()){
            if(key>='A'&&key<='Z'&&key!='G')grid=false;
            if(key=='G')grid=!grid;
            if(key=='A')demo(true);
            if(key=='W')setSky((sky+1)%7);
            if(key>='0'&&key<='0'+lake::previewCount)setPreview(key-'0');
            if(key=='0'||key==' '){setPreview(0);setSky(0);demo(false);}
        }
        bool score=ui.page==Rescue&&ui.game.entering(ui.scores)&&key==Enter&&ui.game.initials.size()==3;
        bool save=ui.press(key,now);
        if(ui.page==Rescue&&key==Enter){setPreview(0);setSky(0);demo(false);}
        invalidate();
        if(save)return Save::Preferences;
        return score&&!ui.scores.saveFailed?Save::Scores:Save::None;
    }
    bool expire(uint64_t now){
        if(!ui.expire(now))return false;
        invalidate();
        return true;
    }

    Presentation render(uint64_t now,std::time_t wall,bool dim=false){
        using namespace lakeside;
        auto local=*std::localtime(&wall);
        bool clock=ui.page==Lake&&!grid;
        int scene=ui.scene(wall);
        bool photo=album()&&scene==lake::Photos&&!ui.photo.empty();
        auto air=clock&&!photo?effects::conditions(ui.report,wall,sky):effects::Air{};
        bool animate=clock&&!photo&&(ui.prefs[Animation]||activeMs<demoUntil);
        effects::Activity activity;
        if(animate){
            if(scene==lake::Photos)scene=lake::Lake;
            activity=effects::Activity(scene,activeMs/1000.,seed,
                activeMs<demoUntil?21.-(demoUntil-activeMs)/1000.:-1.);
        }
        auto event=reminder(wall);
        auto start=event?event->start:0;
        int minutes=event?int((start-wall+59)/60):0;
        bool refresh=dirty||shownStart!=start||shownMinutes!=minutes||
                     (playing()&&now>=nextFrame)||lastMinute!=wall/60||
                     air.cover!=previousCover||frame.moving!=animate;
        if(refresh){
            shownStart=start;
            shownMinutes=minutes;
            frame.moving=animate;
            frame.render(lake::sceneTime(local,preview),ui,scan,glow,preview!=0,air.cover,wall,sky!=0,event,minutes);
            lastMinute=wall/60;
            previousCover=air.cover;
            dirty=false;
        }
        interval=playing()?16:activity.interval();
        if(animate&&air.interval())interval=std::min(interval,air.interval());
        if(dim)interval=0;
        Presentation out;
        out.color=phosphor(ui.prefs[Tone]);
        out.brightness=ui.level(dim,local.tm_hour);
        if(refresh||(interval&&now>=nextFrame)){
            pixels=frame.pixels.data();
            if(clock&&(animate||sky||air.interval()))
                pixels=animation.compose(frame,air,animate?(activeMs-skyStart)/1000.:0.,
                                         out.color,scan&&ui.prefs[Scan],sky,activity);
            nextFrame=now+interval;
            out.updated=true;
        }
        out.pixels=pixels;
        out.cursor=!reminding()&&!dim&&!grid&&!ui.shake&&!ui.shortcuts&&ui.page<=Menu&&now%1200<750;
        out.x=(clock?44+frame.shift.x:54)+12*int(ui.input.size());
        out.y=clock?328+frame.shift.y:121;
        return out;
    }
    // Hosts may wake sooner for hardware polling or display synchronization.
    int delay(uint64_t now)const{
        uint64_t wait=interval?(nextFrame>now?nextFrame-now:1):1000;
        if(ui.shake)wait=std::min<uint64_t>(wait,15);
        if(ui.page<=lakeside::Menu&&!grid){
            auto phase=now%1200;
            wait=std::min(wait,(phase<750?750:1200)-phase);
        }
        return int(wait);
    }
};
}
