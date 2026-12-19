#pragma once
#include <ctime>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace lakeside {
struct Appointment {
    int minute;
    std::time_t start,end;
    std::string title;
    bool finished(std::time_t now)const{return minute!=-1&&end<=now;}
};
struct Agenda {
    using Day=std::vector<Appointment>;
    std::map<std::string,Day> days;
    std::string first,limit;
    std::time_t stamp=0;
    bool connected=false,failed=false,updating=false;
    bool fresh(std::time_t now)const{return stamp&&!failed&&now-stamp<1200;}
    const Appointment* upcoming(std::time_t now)const{
        const Appointment* result=nullptr;
        for(const auto& pair:days){
            for(const auto& event:pair.second)
                if(event.minute>=0&&event.start>now&&(!result||event.start<result->start))
                    result=&event;
            if(result)break;
        }
        return result;
    }
    bool load(std::istream& in,const std::string& zone){
        Agenda next;
        std::string signature,source,date,title;
        if(!(in>>signature>>next.stamp>>source>>next.first>>next.limit)||
           signature!="AGENDA2"||source!=(zone.empty()?"SYSTEM":zone)||
           next.stamp<=0||next.first>=next.limit)return false;
        while(in>>date){
            int minute;
            std::time_t start,end;
            if(date<next.first||date>=next.limit||!(in>>minute>>start>>end)||end<start||minute< -2||minute>=1440||
               in.get()!=' '||!std::getline(in,title)||title.empty()||title.size()>28)return false;
            next.days[date].push_back({minute,start,end,title});
        }
        if(!in.eof())return false;
        next.connected=true;
        *this=std::move(next);
        return true;
    }
};
}
