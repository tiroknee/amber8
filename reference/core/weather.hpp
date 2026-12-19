#pragma once
#include <array>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace meteo {
struct Solar {
    int rise=360, set=1080;
    // Map local daylight to the original six-to-six landscape coordinates.
    double scene(double minutes)const{
        if(minutes<rise)return 6+(minutes-rise)/60.;
        if(minutes>set)return 18+(minutes-set)/60.;
        return 6+12*(minutes-rise)/(set-rise);
    }
};

// NOAA General Solar Position Calculations, zenith 90.833 degrees.
inline Solar solar(std::tm day,double lat,double lon,int offsetMinutes){
    constexpr double rad=3.141592653589793/180;
    int y=day.tm_year+1900;
    bool leap=y%4==0&&(y%100!=0||y%400==0);
    double g=360*rad*day.tm_yday/(leap?366:365);
    double eq=229.18*(.000075+.001868*cos(g)-.032077*sin(g)-.014615*cos(2*g)-.040849*sin(2*g));
    double dec=.006918-.399912*cos(g)+.070257*sin(g)-.006758*cos(2*g)
        +.000907*sin(2*g)-.002697*cos(3*g)+.00148*sin(3*g);
    double q=(cos(90.833*rad)-sin(lat*rad)*sin(dec))/(cos(lat*rad)*cos(dec));
    if(!(q>-1&&q<1))return {};
    double noon=720-4*lon-eq+offsetMinutes, span=4*acos(q)/rad;
    Solar result{int(std::round(noon-span)),int(std::round(noon+span))};
    if(result.rise<0||result.set>=1440||result.rise>=result.set)return {};
    return result;
}

struct Day {int date=0,code=0;double high=0,low=0;};
struct Report {
    std::string city,zone,location;
    double lat=0,lon=0,celsius=0,wind=0,direction=0;
    int code=0;
    std::time_t stamp=0;
    std::array<Day,4> days{};
    Solar daylight(std::tm day)const{
        if(city.empty())return {};
        day.tm_hour=12;day.tm_isdst=-1;
        std::mktime(&day);
        return solar(day,lat,lon,day.tm_gmtoff/60);
    }
    bool hasData(std::time_t now)const{return stamp>0&&stamp<=now+900;}
    bool stale(std::time_t now)const{return !hasData(now)||now-stamp>7200;}
    const Day* find(std::tm d)const{
        int date=(d.tm_year+1900)*10000+(d.tm_mon+1)*100+d.tm_mday;
        for(const auto& day:days)if(day.date==date)return &day;
        return nullptr;
    }
};

inline Report load(const std::filesystem::path& dir){
    Report r;
    std::ifstream loc(dir/"location");
    std::getline(loc,r.location);
    std::istringstream fields(r.location);
    if(!(fields>>r.lat>>r.lon>>r.zone)||!std::getline(fields>>std::ws,r.city)
       ||r.city.empty()||r.city.size()>18||std::abs(r.lat)>90||std::abs(r.lon)>180
       ||r.zone.find("..")!=std::string::npos||r.zone.front()=='/'
       ||r.zone.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_/-0123456789")!=std::string::npos)return {};
    std::ifstream cache(dir/"forecast");
    std::string key;
    if(!std::getline(cache,key)||key!=r.location)return r;
    Report valid=r;
    if(!(cache>>valid.stamp>>valid.celsius>>valid.code>>valid.wind>>valid.direction)
       ||std::abs(valid.celsius)>120||valid.wind<0||valid.wind>500||valid.direction<0||valid.direction>360)return r;
    for(auto& d:valid.days){
        if(!(cache>>d.date>>d.code>>d.high>>d.low)||d.high<d.low||d.high>80||d.low<-120)return r;
    }
    return valid;
}
inline std::string condition(int code){
    if(code==0)return "CLEAR";
    if(code==1)return "FAIR";
    if(code==2)return "MIXED";
    if(code==3)return "CLOUDY";
    if(code==45||code==48)return "FOG";
    if(code==56||code==57||code==66||code==67)return "ICE";
    if(code>=51&&code<=55)return "DRIZZLE";
    if((code>=71&&code<=77)||code==85||code==86)return "SNOW";
    if((code>=61&&code<=65)||(code>=80&&code<=82))return "RAIN";
    if(code>=95)return "STORM";
    return "--";
}
}
