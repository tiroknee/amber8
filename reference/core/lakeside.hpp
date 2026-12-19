#pragma once
#include "lake.hpp"
#include "rescue.hpp"
#include "weather.hpp"
#include "agenda.hpp"
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <sstream>

namespace lakeside {
namespace fs=std::filesystem;
using std::string;
using std::to_string;

enum Setting { Units, Tone, Clock, Scan, Glow, Brightness, MotionOn, DimAfter, IdleReturn, NextEvent, Backdrop, Rotation, Moon, NightLevel, NightStart, NightEnd, Animation, HideTitles, PixelShift, Reminder, Count };
inline constexpr int Location=Count, Restore=Count+1;
inline constexpr std::array<int,Count+2> settingOrder{
    Units,Clock,Tone,Brightness,Scan,Glow,PixelShift,
    Backdrop,Rotation,Animation,Moon,NightLevel,NightStart,NightEnd,
    MotionOn,DimAfter,IdleReturn,NextEvent,Reminder,HideTitles,Restore,Location};
inline constexpr int pageStarts[]={0,7,14,Count+2};
inline constexpr int reminderMinutes[]={0,1,5,10,15,30};
inline constexpr const char* tabs[]={"1 DISPLAY","2 SCENES","3 SYSTEM"};
inline constexpr int rotationMinutes[]={1,5,10,15,30,60};
inline constexpr const char* scenes[]={"LAKE","CANYON","SEATTLE","ROTATE ART","PHOTOS"};
inline constexpr int dimMinutes[]={1,5,10,15,30};
inline constexpr int idleSeconds[]={30,60,120,300};
inline constexpr const char* names[]={"UNITS","PHOSPHOR","CLOCK","SCANLINES","GLOW",
    "BRIGHTNESS","MOTION","IDLE AFTER","IDLE RETURN","NEXT ON CLOCK",
    "SCENE","ROTATE EVERY","MOON PHASE","NIGHT LIMIT","NIGHT START","NIGHT END","ANIMATION","HIDE TITLES","PIXEL SHIFT","REMINDER","LOCATION","RESTORE DEFAULTS"};

inline fs::path preferences(){
    const char* base=std::getenv("XDG_CONFIG_HOME");
    const char* home=std::getenv("HOME");
    if(base&&*base=='/')return fs::path(base)/"phosphor/settings";
    if(home&&*home)return fs::path(home)/".config/phosphor/settings";
    return {};
}

struct Settings {
    std::array<int,Count> value{0,0,0,1,1,10,2,1,2,0,0,1,0,0,22,7,1,0,0,2};
    static constexpr int choices[Count]={2,3,2,2,2,11,3,5,4,2,lake::SceneCount,6,2,10,24,24,2,2,2,6};
    int operator[](int i) const{return value.at(i);}
    void change(int i,int step){
        int n=choices[i];
        value[i]=i==Brightness?std::clamp(value[i]+step,0,n-1):(value[i]+n+step)%n;
    }
    uint64_t rotationMs()const{return 60000ULL*rotationMinutes[value[Rotation]];}
    bool atNight(int hour)const{
        int start=value[NightStart],end=value[NightEnd];
        return start>end?hour>=start||hour<end:hour>=start&&hour<end;
    }
    string label(int i)const{
        int v=value[i];
        switch(i){
            case Backdrop:return scenes[v];
            case Rotation:return to_string(rotationMinutes[v])+" MIN";
            case NightLevel:return v?to_string(v*10)+"%":"OFF";
            case NightStart:case NightEnd:
                if(value[Clock])return (v<10?"0":"")+to_string(v)+":00";
                return to_string((v+11)%12+1)+(v<12?":00 AM":":00 PM");
            case Units:return v?"METRIC   ~C  KM/H":"IMPERIAL ~F  MPH";
            case Tone:return v==0?"GREEN":v==1?"AMBER":"PAPERWHITE";
            case Clock:return v?"24 HOUR":"12 HOUR";
            case Brightness:return to_string(10*v)+"%";
            case MotionOn:return v==2?"SLEEP":v?"DIM":"OFF";
            case Reminder:return v?to_string(reminderMinutes[v])+" MIN":"OFF";
            case DimAfter:return to_string(dimMinutes[v])+" MIN";
            case IdleReturn:return v?to_string(idleSeconds[v]/60)+" MIN":"30 SEC";
            default:return v?"ON":"OFF";
        }
    }
    bool load(const fs::path& file){
        std::ifstream in(file);
        string version;
        if(!(in>>version)||version.size()!=9||version.compare(0,8,"PHOSPHOR")!=0||
           version.back()<'1'||version.back()>'9')return false;
        int schema=version.back()-'0';
        auto parsed=Settings{}.value;
        int fields=schema==1?int(NextEvent):schema<4?int(Backdrop):schema<7?int(Animation):schema<8?int(HideTitles):schema<9?int(Reminder):int(Count);
        for(int i=0;i<fields;++i){
            int limit=choices[i]+(i==Backdrop&&schema==5?1:0);
            if(!(in>>parsed[i])||parsed[i]<0||parsed[i]>=limit)return false;
        }
        if(schema<=2&&parsed[MotionOn]==1)parsed[MotionOn]=2;
        // Older scene lists included a retired landscape in slot 1.
        // Map it to Lake and preserve each remaining selection.
        if(schema==4){
            constexpr int legacy[]={lake::Lake,lake::Lake,lake::Canyon,lake::Rotate,lake::Photos};
            parsed[Backdrop]=legacy[parsed[Backdrop]];
        }else if(schema==5&&parsed[Backdrop]>0)--parsed[Backdrop];
        if(in>>version)return false;
        value=parsed;
        return true;
    }
    bool save(const fs::path& file)const{
        if(file.empty())return false;
        std::error_code ec;
        fs::create_directories(file.parent_path(),ec);
        if(ec)return false;
        auto temp=file;
        temp+=".tmp";
        std::ofstream out(temp);
        out<<"PHOSPHOR9";
        for(int v:value)out<<' '<<v;
        out<<'\n';
        out.close();
        if(!out)return false;
        fs::rename(temp,file,ec);
        return !ec;
    }
};

enum Page { Lake, Menu, Weather, Today, Preferences, About, Rescue };
inline constexpr const char* commands[]={"WEATHER","TODAY","SETTINGS","ABOUT"};
enum Key { Left=256,Right,Up,Down,Enter,Escape,Erase,Tab };

struct UI {
    bool browserDemo=false;
    rescue::Game game;
    rescue::HighScores scores;
    meteo::Report report;
    Agenda agenda;
    std::vector<lake::Color> photo;
    bool photoMissing=false,moonPreview=false;
    int artPreview=-1;
    int scene(std::time_t now)const{
        if(artPreview>=0)return artPreview;
        if(prefs[Backdrop]==lake::Rotate)return int((now/(prefs.rotationMs()/1000))%lake::Rotate);
        return prefs[Backdrop];
    }
    bool shortcuts=false,confirmReset=false,resetDone=false;
    int position()const{
        return int(std::find(settingOrder.begin(),settingOrder.end(),row)-settingOrder.begin());
    }
    int settingsPage()const{
        int pos=position();
        return pos<pageStarts[1]?0:pos<pageStarts[2]?1:2;
    }
    string appointmentTitle(const Appointment& event)const{
        return prefs[HideTitles]?"BUSY":event.title;
    }
    bool refreshAgenda=false;
    int scroll=0;
    bool editing=false,fetching=false,failed=false;
    string zip,request,notice;
    Page page=Lake;
    Settings prefs;
    string input;
    int pick=0,row=0,offset=0;
    uint64_t lastKey=0;
    bool unknown=false,saveFailed=false;
    int shake=0;
    bool clockTyping()const{return page==Lake&&!input.empty()&&!shake;}
    void home(){
        shake=0;
        shortcuts=confirmReset=resetDone=false;
        page=Lake;editing=false;zip.clear();input.clear();unknown=false;offset=0;pick=0;
    }
    void openRescue(){
        input.clear();
        artPreview=-1;
        moonPreview=false;
        page=Rescue;
        game.start(rescue::Mode::Free,true);
    }
    bool expire(uint64_t now){
        if(page==Lake&&shake){
            constexpr int offsets[]={-4,4,-3,3,-1,1};
            auto step=(now-lastKey)/45;
            if(step>=std::size(offsets)){
                input.clear();
                shake=0;
                return true;
            }
            if(shake==offsets[step])return false;
            shake=offsets[step];
            return true;
        }
        if(clockTyping()&&now-lastKey>=10000){
            input.clear();
            return true;
        }
        if(page==Lake||page==Rescue||now-lastKey<uint64_t(idleSeconds[prefs[IdleReturn]])*1000)return false;
        home();
        return true;
    }
    // Return true when the caller should save clock preferences.
    bool press(int k,uint64_t now){
        if(page==Lake&&!k)return false;
        lastKey=now;
        if(page==Lake){
            // A new attempt can interrupt the rejection animation.
            if(shake){input.clear();shake=0;}
            if(k==Enter){
                if(input=="RESCUE")openRescue();
                else if(!input.empty())shake=-4;
                return false;
            }
            if(k==Erase){if(!input.empty())input.pop_back();return false;}
            if(k==Escape){input.clear();return false;}
            // Once typing starts, letters and digits are part of the guess.
            // Don't reveal how much of the hidden command matches.
            bool letter=k>='A'&&k<='Z';
            if((letter&&std::string_view("PAMWG").find(char(k))==std::string_view::npos)||
               (clockTyping()&&(letter||(k>='0'&&k<='9')||k==' '))){
                if(input.size()<22)input+=char(k);
                return false;
            }
            if(k=='P')artPreview=artPreview>=0?(artPreview+1)%lake::Rotate:
                prefs[Backdrop]>=lake::Rotate?lake::Lake:(prefs[Backdrop]+1)%lake::Rotate;
            if(k=='M')moonPreview=!moonPreview;
            if(k=='0'||k==' '){artPreview=-1;moonPreview=false;}
            if(k==' ')page=Menu;
            return false;
        }
        if(page==Rescue){
            using rescue::Mode;
            using rescue::Stage;
            if(game.stage==Stage::Complete){
                if(k==Enter)game.continueShift();
                else if(k==Escape)game.stage=Stage::Over;
            }else if(game.showScores){
                if(game.stage==Stage::Over&&k==Enter)game.start(game.mode);
                else if(game.stage==Stage::Over&&k=='M')game.start(game.mode,true);
                else if(k==Escape||k==Tab||k==Enter)game.showScores=false;
            }else if(game.entering(scores)){
                if(k>='A'&&k<='Z'&&game.initials.size()<3)game.initials+=char(k);
                else if(k==Erase&&!game.initials.empty())game.initials.pop_back();
                else if(k==Escape)game.entryDone=true;
                else if(k==Enter&&game.initials.size()==3){
                    game.scoreRank=scores.insert(game.initials,game.score);
                    scores.saveFailed=!scores.save();
                    game.entryDone=game.showScores=true;
                }
            }else if(k==Tab&&(game.stage==Stage::Select||game.stage==Stage::Over)){
                game.showScores=true;
            }else if(game.stage==Stage::Select){
                if(k==Escape)home();
                else if(k==Enter)game.start(game.mode);
                else if(k=='1')game.mode=Mode::Free;
                else if(k=='2')game.mode=Mode::Arcade;
                else if(k=='W'||k=='S'||k==Up||k==Down)
                    game.mode=game.mode==Mode::Free?Mode::Arcade:Mode::Free;
            }else if(game.stage==Stage::Play&&k>='0'&&k<='6'){
                game.skyPreview=k-'0';
                if(k=='0')game.weatherPreview=-1;
            }else if(game.stage==Stage::Play&&k=='V'){
                game.cycleWeather();
            }else if(game.stage==Stage::Over||game.paused){
                if(k==Escape)home();
                else if(k=='M')game.start(game.mode,true);
                else if(k==Enter){
                    if(game.paused)game.paused=false;
                    else game.start(game.mode);
                }
            }else if(k==Escape)game.pause();
            else game.key(k,true);
            return false;
        }
        resetDone=false;
        if(shortcuts){
            if(k==Tab||k==Escape||k==Enter)shortcuts=false;
            return false;
        }
        if(confirmReset){
            if(k==Escape||k=='N')confirmReset=false;
            if(k!='Y')return false;
            confirmReset=false;
            int privacy=prefs[HideTitles];
            prefs=Settings{};
            prefs.value[HideTitles]=privacy;
            row=Units;
            resetDone=true;
            return true;
        }
        if(editing){
            if(k==Escape){editing=false;zip.clear();}
            else if(k==Erase&&!zip.empty())zip.pop_back();
            else if(k>='0'&&k<='9'&&zip.size()<5)zip+=char(k);
            else if(k==Enter&&zip.size()==5){
                request=zip;zip.clear();editing=false;notice="LOOKING UP ZIP";
            }
            return false;
        }
        if(k==Escape){
            if(page==Menu)home();
            else page=Menu;
            input.clear();unknown=false;
            return false;
        }
        int step=(k==Right||k==Down)?1:(k==Left||k==Up)?-1:0;
        if(page==Menu){
            unknown=false;
            if(k==Tab){shortcuts=true;return false;}
            if(step){pick=(pick+step+4)%4;input.clear();}
            if(k==Erase&&!input.empty())input.pop_back();
            if(k>='A'&&k<='Z'&&input.size()<22)input+=char(k);
            if(!input.empty()){
                for(int n=0;n<4;n++)if(string(commands[n]).find(input)==0)pick=n;
            }
            if(k==Enter){
                if(input=="RESCUE")openRescue();
                else if(!input.empty()&&input!=commands[pick])unknown=true;
                else {page=Page(Weather+pick);scroll=row=offset=0;}
                input.clear();
            }
        }else if(page==Today){
            if(k=='R'&&agenda.connected&&!agenda.updating)refreshAgenda=true;
            if(k==Left||k==Right)offset=std::clamp(offset+step,-3650,3650);
            if(k=='T')offset=0;
            if(k=='T'||k==Left||k==Right)scroll=0;
            if(k==Up||k==Down)scroll=std::max(0,scroll+step);
        }else if(page==Preferences){
            int pos=position();
            if(k==Tab)row=settingOrder[pageStarts[(settingsPage()+1)%3]];
            if(k>='1'&&k<='3')row=settingOrder[pageStarts[k-'1']];
            if(k==Up||k==Down)row=settingOrder[(pos+step+Count+2)%(Count+2)];
            if(row==Restore){
                if(k==Enter)confirmReset=true;
                return false;
            }
            if(row==Location){
                if(k==Enter){editing=true;zip.clear();notice.clear();}
                return false;
            }
            if(k==Left||k==Right||k==Enter){
                if(k==Enter&&row==Brightness&&prefs[row]==10)prefs.value[row]=0;
                else prefs.change(row,k==Enter?1:step);
                return true;
            }
        }
        return false;
    }
    // Preserve a readable path back to settings even at zero clock brightness.
    int level(bool dim,int hour=12)const{
        int v=page==Lake?prefs[Brightness]:std::max(3,prefs[Brightness]);
        if(page==Lake&&prefs[NightLevel]&&prefs.atNight(hour))v=std::min(v,prefs[NightLevel]);
        return (dim?64:255)*v/10;
    }
};

inline string format(std::tm t,const char* pattern){
    char buffer[64]={};
    std::strftime(buffer,sizeof buffer,pattern,&t);
    for(char& c:buffer)if(c>='a'&&c<='z')c-=32;
    return buffer;
}
inline std::tm dayAt(std::tm day,int delta){
    day.tm_hour=12;day.tm_min=day.tm_sec=0;day.tm_isdst=-1;
    day.tm_mday+=delta;
    std::mktime(&day);
    return day;
}
inline string temperature(int f,bool metric){
    return to_string(metric?int(std::round((f-32)*5./9)):f);
}
inline string reading(double celsius,bool metric){
    return to_string(int(std::round(metric?celsius:celsius*1.8+32)));
}
inline lake::Color phosphor(int tone){
    return tone==1?0xffbe61:tone==2?0xfff5da:lake::ink;
}

struct Screen:lake::Frame {
    using Frame::text;
    void band(int x,int y,int w,const string& label,bool on){
        if(on)box(x,y,w,26);
        text(label,x+w/2,y+6,2,on?1:.9,true,on?lake::bg:lake::ink);
    }
    void menu(const UI& ui){
        for(int y=0;y<250;y+=2)
            box(0,y,640,2,.96*(1-lake::smooth((y-165)/85.)),lake::bg);
        if(ui.shortcuts){
            box(0,63,640,297,1,lake::bg);
            text("CLOCK KEYS",30,81,3);
            const char* keys[]={"1-6","P","A","M","W","G","0"};
            const char* actions[]={"DAWN THROUGH NIGHT","CYCLE SCENES","PREVIEW ANIMATION","TOGGLE MOON","CYCLE WEATHER","CALIBRATION GRID","RESTORE LIVE VIEW"};
            for(int i=0;i<7;i++){
                text(keys[i],32,121+23*i,2);
                text(actions[i],125,121+23*i,2,.9);
            }
            box(30,293,580,2,.55);
            text(ui.browserDemo?"TAB OR ESC MENU":"TAB OR ESC MENU      CTRL C QUIT",30,316,2);
            return;
        }
        text(ui.unknown?"UNKNOWN COMMAND":"READY",30,83,2,.9);
        text("> "+ui.input,30,121,2);
        int x=30;
        for(int i=0;i<4;i++){
            int width=string(commands[i]).size()*12+24;
            band(x,164,width,commands[i],ui.pick==i);
            x+=width+61;
        }
        box(0,303,640,57,.88,lake::bg);
        text("ENTER OPEN    TAB CLOCK KEYS    ESC CLOCK",320,323,2,.95,true);
    }
    void skyIcon(int code,bool daylight,int left=199,int topY=79,bool small=false){
        // Keep the familiar cloud silhouette and vary the precipitation.
        auto icon=meteo::condition(code);
        if(icon=="--")return;
        int cell=small?3:5;
        auto dot=[&](int x,int y){box(left+x*cell,topY+y*cell,cell,cell);};
        // Four-pixel cells leave a dark gap between foreground and sky.
        if(icon=="MIXED"||icon=="ICE"||icon=="STORM"){
            auto sprite=[&](int top,std::initializer_list<const char*> rows){
                for(auto row:rows){
                    for(int x=0;row[x];x++)
                        if(row[x]=='#'){
                            int size=small?2:4;
                            box(left+(small?3:0)+x*size,topY+(small?2:0)+top*size,size,size);
                        }
                    ++top;
                }
            };
            if(icon=="MIXED"){
                if(daylight)sprite(0,{
                    ".....#..........",
                    ".#...#...#......",
                    "..#.....#.......",
                    "....###.........",
                    "...#####........",
                    "##.#####.##.....",
                    "...####.........",
                    "....##..........",
                    "..#............."});
                else sprite(0,{
                    "....#...........",
                    "....#......#....",
                    "..#####...###...",
                    "....#......#....",
                    "....#...........",
                    ".#............#.",
                    "###.............",
                    ".#.............."});
                sprite(7,{
                    "........###.....",
                    ".......#####....",
                    "....#########...",
                    "...###########..",
                    "..#############.",
                    ".###############",
                    ".###############",
                    "..#############."});
            }else{
                sprite(0,{
                    "......####......",
                    ".....######.....",
                    "..##########....",
                    ".##############.",
                    "################",
                    ".##############."});
                if(icon=="STORM")sprite(7,{
                    ".......####.....",
                    "......####......",
                    ".....####.......",
                    "....########....",
                    ".......####.....",
                    "......###.......",
                    ".....##.........",
                    "....#..........."});
                else sprite(6,{
                    "..###.####.###..",
                    "..###.####.###..",
                    "...#...##..###..",
                    "...#...##...#...",
                    ".......##...#...",
                    ".......#....#...",
                    ".......#........",
                    ".......#........"});
            }
            return;
        }
        if(icon=="CLEAR"||icon=="FAIR"){
            if(daylight){
                for(int y=-3;y<=3;y++)for(int x=-3;x<=3;x++)
                    if(x*x+y*y<=10)dot(x+6,y+5);
                for(int i:{-1,1}){
                    dot(6+i*5,5);dot(6,5+i*5);
                    for(int j:{-1,1})dot(6+i*4,5+j*4);
                }
            }else{
                for(auto x:{2,6,10}){
                    int y=x==6?1:5;
                    dot(x,y);dot(x-1,y);dot(x+1,y);dot(x,y-1);dot(x,y+1);
                }
            }
            return;
        }
        if(icon=="FOG"){
            for(int i=0;i<4;i++)box(left+(i%2)*2*cell,topY+(i+1)*2*cell,11*cell,cell-1);
            return;
        }
        const int widths[]={4,7,11,13,13};
        for(int i=0;i<5;i++)for(int j=0;j<widths[i];j++)
            dot((13-widths[i])/2+j,i+1);
        if(icon=="RAIN"||icon=="DRIZZLE"){
            for(int x:{3,7,11}){
                dot(x,7);dot(x-1,8);
                if(icon!="DRIZZLE")dot(x-2,9);
            }
        }else if(icon=="SNOW"){
            for(int x:{1,5,9}){dot(x,7);dot(x+2,9);}
        }
    }
    void meeting(const UI& ui,const Appointment& event,int minutes){
        auto start=*std::localtime(&event.start);
        string title=ui.prefs[NextEvent]?ui.appointmentTitle(event):"MEETING";
        string time=format(start,ui.prefs[Clock]?"%H:%M":"%I:%M %p");
        protect=true;
        box(92,198,456,124);
        box(94,200,452,120,1,lake::bg);
        text(title,320,214,2,1,true);
        text("IN "+to_string(minutes)+(minutes==1?" MINUTE":" MINUTES"),320,241,4,1,true);
        box(112,281,416,2,.45);
        text(time,112,294,2,.9);
        text("ESC DISMISS",398,294,2,.9);
        protect=false;
    }
    void clockAgenda(const UI& ui,std::time_t now){
        const auto& a=ui.agenda;
        if(!ui.prefs[NextEvent]||!a.fresh(now))return;
        auto event=a.upcoming(now);
        if(!event)return;
        auto actual=*std::localtime(&now);
        auto start=*std::localtime(&event->start);
        string date=format(start,"%Y%m%d")==format(actual,"%Y%m%d")?"":format(start,"%b %d ");
        string label="NEXT  "+date+format(start,ui.prefs[Clock]?"%H:%M":"%I:%M %p");
        auto title=ui.appointmentTitle(*event);
        int width=12*int(std::max(label.size(),title.size()));
        box(68+shift.x,302+shift.y,width+14,45,.82,lake::bg);
        text(label,75+shift.x,308+shift.y,2,.78);
        text(title,75+shift.x,327+shift.y,2);
        for(int y=302;y<347;++y)std::fill_n(foreground.begin()+(y+shift.y)*lake::W+68+shift.x,width+14,1);
    }
    void clockWeather(const UI& ui,std::time_t now){
        const auto& r=ui.report;
        if(r.stale(now))return;
        const bool metric=ui.prefs[Units];
        const auto label=reading(r.celsius,metric)+(metric?"~C":"~F");
        const int x=612+shift.x-int(label.size())*24+4;
        // Keep live conditions independent of the scene and weather preview keys.
        const auto actual=*std::localtime(&now);
        const auto solar=r.daylight(actual);
        const int minutes=actual.tm_hour*60+actual.tm_min;
        skyIcon(r.code,minutes>=solar.rise&&minutes<solar.set,x-51,309+shift.y,true);
        text(label,x,312+shift.y,4);
        for(int y=305+shift.y;y<346+shift.y;y++)
            std::fill(foreground.begin()+y*lake::W+x-55,foreground.begin()+y*lake::W+617+shift.x,1);
    }
    void weather(std::tm local,const UI& ui){
        auto& r=ui.report;
        auto now=std::time(nullptr);
        bool metric=ui.prefs[Units],military=ui.prefs[Clock];
        auto temp=[&](double c){return reading(c,metric);};
        if(r.city.empty()){
            text("SET LOCATION IN SETTINGS",320,161,3,1,true);
            return;
        }
        text(r.city,336,30,2,.9,true);
        auto sun=r.daylight(local);
        auto at=[&](int m){
            auto t=local;t.tm_hour=m/60;t.tm_min=m%60;
            return format(t,military?"%H:%M":"%I:%M %p");
        };
        text("RISE "+at(sun.rise),32,257,2);
        text("SET  "+at(sun.set),325,257,2);
        text(ui.browserDemo?"SAMPLE FORECAST":"OPEN-METEO",30,316,2,.78);
        if(!r.hasData(now)){
            text(ui.fetching?"UPDATING":"WEATHER UNAVAILABLE",320,150,3,1,true);
            text("NO CACHED DATA",440,316,2,.85);
            return;
        }
        int age=int(std::max(0.,std::difftime(now,r.stamp))/60);
        string ageText=age<60?to_string(age)+" MIN":age<1440?to_string(age/60)+" HR":to_string(age/1440)+" DAYS";
        string status=(ui.failed||r.stale(now)?"CACHED  ":"UPDATED  ")+ageText+" AGO";
        if(!ui.browserDemo)text(status,610-int(status.size())*12,316,2,.85);
        string current=temp(r.celsius)+(metric?"~C":"~F");
        text(current,32,80,current.size()>4?5:7);
        int minute=local.tm_hour*60+local.tm_min;
        skyIcon(r.code,minute>=sun.rise&&minute<sun.set);
        text(meteo::condition(r.code),34,144,3);
        if(auto day=r.find(local))
            text("HI "+temp(day->high)+"   LO "+temp(day->low),34,182,2,.95);
        const char* compass[]={"N","NE","E","SE","S","SW","W","NW"};
        string wind=compass[int(std::round(r.direction/45))%8];
        wind+=" "+to_string(int(std::round(metric?r.wind:r.wind/1.609344)))+(metric?" KM/H":" MPH");
        text("WIND "+wind,34,211,2,.86);
        box(279,82,2,146,.4);
        text("NEXT THREE DAYS",300,86,2,.8);
        for(int i=0;i<3;i++){
            int y=126+i*40;
            auto t=dayAt(local,i+1);
            text(format(t,"%a"),300,y,2);
            if(auto day=r.find(t)){
                text(meteo::condition(day->code),356,y,2);
                auto range=temp(day->high)+" / "+temp(day->low);
                text(range,610-int(range.size())*12,y,2);
            }else text("--",356,y,2,.7);
        }
    }
    void today(std::tm local,UI& ui,std::time_t now){
        int offset=ui.offset;
        auto day=dayAt(local,offset);
        text(format(day,"%A"),132,88,3,1,true);
        text(format(day,"%d"),132,132,13,1,true);
        text(format(day,"%b %Y"),132,248,2,.88,true,lake::ink,2);
        box(244,84,2,186,.45);
        const auto& agenda=ui.agenda;
        auto date=format(day,"%Y%m%d");
        auto it=agenda.days.find(date);
        int count=it==agenda.days.end()?0:int(it->second.size());
        ui.scroll=std::min(ui.scroll,std::max(0,count-3));
        if(!agenda.connected)text("CONNECT CALENDAR",430,167,3,.8,true);
        else if(!agenda.stamp)text(agenda.failed?"UNAVAILABLE":"UPDATING",430,167,3,.8,true);
        else if(date<agenda.first||date>=agenda.limit)text("OUTSIDE SYNC RANGE",430,167,3,.8,true);
        else if(!count)text("NO EVENTS",430,167,3,.8,true);
        const auto* next=agenda.upcoming(now);
        for(int i=ui.scroll;i<std::min(ui.scroll+3,count);++i){
            const auto& ev=it->second[i];
            int y=80+65*(i-ui.scroll);
            bool done=offset<0||ev.finished(now);
            bool upcoming=&ev==next;
            if(upcoming){
                box(260,y,4,44);
                text("NEXT",555,y,2);
            }
            day.tm_hour=std::max(0,ev.minute)/60;day.tm_min=std::max(0,ev.minute)%60;
            text(ev.minute==-2?"CONTINUED":ev.minute==-1?"ALL DAY":
                 format(day,ui.prefs[Clock]?"%H:%M":"%I:%M %p"),276,y,2,done?.58:upcoming?1:.78);
            auto title=ui.appointmentTitle(ev);
            text(title,276,y+23,title.size()>18?2:3,done?.58:1);
        }
        if(count>3)text("UP/DOWN "+to_string(ui.scroll+1)+"-"+to_string(ui.scroll+3)+"/"+to_string(count),276,270,2,.85);
        auto age=std::max<long long>(0,(now-agenda.stamp)/60);
        string status="NOT CONNECTED";
        if(agenda.updating||ui.refreshAgenda)status="SYNCING";
        else if(agenda.stamp){
            string elapsed=age<60?to_string(age)+"M":age<1440?to_string(age/60)+"H":to_string(age/1440)+"D";
            if(agenda.failed||age>=20)status="CACHED "+elapsed;
            else status=age?"SYNC "+elapsed+" AGO":"JUST SYNCED";
        }else if(agenda.connected)status="SYNC FAILED";
        text(ui.browserDemo?"SAMPLE EVENTS":status,30,316,2,.85);
        text(ui.browserDemo?"R RESET  T TODAY   LEFT/RIGHT DAY":"R SYNC   T TODAY   LEFT/RIGHT DAY",216,316,2,.92);
    }
    void settings(const UI& ui){
        if(ui.confirmReset){
            text("RESTORE DEFAULTS",320,95,3,1,true);
            text("RESET ALL PREFERENCES EXCEPT PRIVACY",320,151,2,1,true);
            text("KEEP LOCATION  CALENDAR  PHOTOS",320,193,2,.87,true);
            text("TITLE PRIVACY STAYS AS SET",320,219,2,.87,true);
            text("Y RESTORE       N OR ESC CANCEL",320,316,2,1,true);
            return;
        }
        int page=ui.settingsPage();
        int rows=pageStarts[page+1]-pageStarts[page];
        int spacing=rows==8?23:26;
        for(int i=0;i<3;i++)band(30+i*196,69,188,tabs[i],i==page);
        for(int n=0;n<rows;n++){
            int i=settingOrder[pageStarts[page]+n];
            int y=105+n*spacing;
            if(i==ui.row)box(30,y,580,spacing-2);
            auto color=i==ui.row?lake::bg:lake::ink;
            text(names[i],44,y+5,2,1,false,color);
            string value;
            if(i==Location){
                value=ui.report.city.empty()?"NOT SET":ui.report.city;
                if(ui.editing)value="ZIP  "+ui.zip+string(5-ui.zip.size(),'-');
            }else if(i==Restore)value="ENTER...";
            else value=ui.prefs.label(i);
            text(value,328,y+5,2,1,false,color);
        }
        string hint="TAB PAGE   UP/DOWN SELECT   LEFT/RIGHT CHANGE";
        if(ui.row==Backdrop&&ui.prefs[Backdrop]==lake::Photos)
            hint=ui.browserDemo?"ENTER CHOOSE PHOTO   LEFT/RIGHT CHANGE":ui.photoMissing?"NO PHOTOS / CHECK ALBUM":"ALBUM   PICTURES/PHOSPHOR";
        if(ui.row==NightLevel||ui.row==NightStart||ui.row==NightEnd)
            hint=ui.prefs[NightStart]==ui.prefs[NightEnd]?"SAME HOURS DISABLE NIGHT LIMIT":"LIMIT CLOCK BRIGHTNESS AT NIGHT";
        if(ui.row==Location)hint=ui.editing?"ENTER SAVE   ESC CANCEL":ui.notice.empty()?"ENTER TO SET US ZIP":ui.notice;
        if(ui.row==Restore)hint="ENTER TO REVIEW RESET";
        if(ui.row==Reminder)hint="SHOW COUNTDOWN BEFORE TIMED EVENTS";
        if(ui.row==HideTitles)hint="ON SHOWS BUSY ON TODAY AND THE CLOCK";
        if(ui.row==PixelShift)hint="SHIFT CLOCK TEXT EVERY 5 MINUTES";
        if(ui.resetDone)hint="DEFAULTS RESTORED";
        text(ui.saveFailed?"SAVE FAILED":hint,30,316,2,.95);
    }
    void render(std::tm local,UI& ui,bool scan=true,bool glow=true,bool preview=false,double cover=0,std::time_t now=std::time(nullptr),bool weatherPreview=false,
                const Appointment* event=nullptr,int minutes=0){
        auto& p=ui.prefs;
        double hour=local.tm_hour+local.tm_min/60.;
        if(!preview&&!ui.report.city.empty())hour=ui.report.daylight(local).scene(local.tm_hour*60+local.tm_min);
        if(ui.page==Rescue)rescue::draw(*this,ui.game,ui.scores);
        else if(ui.page==Lake){
            int scene=ui.scene(now);
            auto photo=scene==lake::Photos&&!ui.photo.empty()&&!preview&&!weatherPreview?&ui.photo:nullptr;
            double phase=(bool(p[Moon])!=ui.moonPreview)?lake::lunarAngle(now):0;
            draw(local,false,false,p[Clock],hour,cover,scene,phase,photo,
                 p[PixelShift]?lake::clockShift(now):lake::Shift{});
            if(!event)clockWeather(ui,now);
            if(event)meeting(ui,*event,minutes);
            else if(!ui.input.empty()){
                protect=true;
                box(40+shift.x,324+shift.y,12*int(ui.input.size())+20,22,.9,lake::bg);
                text(ui.input,44+shift.x+ui.shake,328+shift.y,2);
                protect=false;
            }else if(!preview&&!weatherPreview)clockAgenda(ui,now);
        }
        else{
            std::fill(pixels.begin(),pixels.end(),lake::bg);
            string title=ui.page==Menu?"PHOSPHOR":commands[ui.page-Weather];
            if(ui.page==Menu){
                landscape(hour);
                menu(ui);
            }else{
                box(30,293,580,2,.55);
                if(ui.page==Weather)weather(local,ui);
                if(ui.page==Today){
                    title=ui.offset==0?"TODAY":ui.offset==-1?"YESTERDAY":ui.offset==1?"TOMORROW":"AGENDA";
                    today(local,ui,now);
                }
                if(ui.page==Preferences)settings(ui);
                if(ui.page==About){
                    text("PHOSPHOR",320,102,5,1,true);
                    text("VER. 1.0 RC2",320,152,2,.85,true);
                    text("(C) 1986 - 2026 IROKNEE",320,210,2,.9,true);
                    text("ALL RIGHTS RESERVED",320,235,2,.85,true);
                }
            }
            text(title,30,24,3,1,false,lake::ink,2);
            auto now=format(local,p[Clock]?"%H:%M":"%I:%M %p");
            text(now,610-int(now.size())*12,30,2);
            box(30,60,580,2,.55);
        }
        if(p[Tone])for(auto& pixel:pixels){
            double strength=((pixel>>8)&255)/255.;
            pixel=lake::mix(0,phosphor(p[Tone]),strength);
        }
        if(glow&&p[Glow])bloom();
        if(scan&&p[Scan])for(int y=1;y<lake::H;y+=2)box(0,y,lake::W,1,.14,p[Tone]?0:lake::bg);
    }
};
}
