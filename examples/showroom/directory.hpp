#pragma once
#include <amber8/scroll.hpp>
#include <amber8/text_input.hpp>
#include <cstdio>

namespace demo {
class Directory {
    static constexpr amber8::Rect search{24,55,592,32}, rows{24,122,220,162}, log{276,166,328,120};
    struct Stations final : amber8::ListProvider {
        static constexpr std::string_view names[]={
            "ALDER RIDGE","BEACON BAY","CEDAR POINT","DELTA PIER","EAST LAKE","FOX HILL",
            "GRANITE PASS","HARBOR EAST","ISLAND LIGHT","JUNIPER","KINGSTON","LAKE VIEW",
            "MAPLE GROVE","NORTH RIDGE","ORCHARD","PINE HILL","QUARTZ BAY","RIVER BEND",
            "SOUTH LAKE","TWIN PEAKS","UPPER PASS","VALLEY WEST","WEST RIDGE","YARROW"
        };
        std::array<unsigned,std::size(names)> ids{};
        std::size_t count=0;
        std::size_t size() const override { return count; }
        std::string_view title(std::size_t i) const override { return names[ids[i]]; }
        void filter(std::string_view query) {
            count=0;
            for (unsigned i=0;i<std::size(names);++i) {
                auto pos=std::search(names[i].begin(),names[i].end(),query.begin(),query.end(),
                    [](char a,char b){return a==(b>='a' && b<='z' ? b-'a'+'A' : b);});
                if (pos!=names[i].end()) ids[count++]=i;
            }
        }
    } stations;
    char query[65]{};
    amber8::TextInput field{query,sizeof query,{64,32,nullptr,false,0}};
    amber8::ListView list{stations,rows};
    amber8::ScrollView history{log,{log.width,24*24}};
    static bool inside(amber8::Rect box, amber8::Point p) {
        return p.x>=box.x && p.y>=box.y && p.x<box.x+box.width && p.y<box.y+box.height;
    }
    bool editing=false;
public:
    Directory() { stations.filter({}); }
    bool searching() const { return editing; }
    bool focus(bool on) { return std::exchange(editing,on)!=on; }
    std::size_t count() const { return stations.size(); }
    std::size_t selected() { return list.selected(); }
    int offset() const { return history.offset().y; }

    bool handle(const amber8::Event& event) {
        using namespace amber8;
        bool changed=false;
        if (auto k=std::get_if<KeyEvent>(&event)) {
            if (k->action!=KeyAction::Down) return false;
            if (k->key==Key::enter && !k->repeat) return focus(!editing);
            if (k->key==Key::escape) return focus(false);
            if (k->key==Key::pageUp || k->key==Key::pageDown)
                return count() && history.scrollBy({0,k->key==Key::pageUp ? -log.height : log.height});
        }
        if (auto p=std::get_if<PointerEvent>(&event)) {
            if (p->action!=PointerAction::Down || p->button!=Button::Primary) return false;
            if (inside(search,p->position)) return focus(true);
            changed=focus(false);
            if (inside(log,p->position))
                return (count() && history.scrollBy({0,p->position.y<log.y+log.height/2 ? -log.height : log.height})) || changed;
        }
        auto wheel=std::get_if<WheelEvent>(&event);
        if (wheel && inside(log,wheel->position))
            return count() && wheel->dy && history.scrollBy({0,wheel->dy>0 ? 24 : -24});
        if (editing && !wheel) {
            if (!field.handle(event)) return false;
            if (std::holds_alternative<TextEvent>(event) || std::get<KeyEvent>(event).key==Key::backspace ||
                std::get<KeyEvent>(event).key==Key::deleteKey) {
                stations.filter(field.text());
                list.press(Key::home);
                history.scrollTo({});
            }
            return true;
        }
        if (list.handle(event)==Action::moved) {
            history.scrollTo({});
            return true;
        }
        return changed;
    }

    void draw(amber8::Canvas& c, amber8::WidgetStyle t) {
        using namespace amber8;
        Widgets ui{c,t};
        c.clear(t.background);
        auto label=[&](int x,int y,std::string_view s,Color color,int z=2){
            c.text(s,Point{x,y},TextStyle{Scale{z},color});
        };
        label(24,18,"STATION DIRECTORY",t.foreground,3);
        label(470,24,"SIMULATED",t.muted);
        c.outline(search,editing?t.accent:t.track,StrokeWidth{2});
        field.draw(ui,search.inset(8),0,editing);
        if (!editing && field.text().empty()) label(32,63,"Search stations",t.muted);
        char line[48];
        std::snprintf(line,sizeof line,"MATCHES  %02u",unsigned(count()));
        label(24,99,line,t.muted);
        list.draw(ui);
        list.scrollbar().draw(ui,{250,122,4,162});
        if (!count()) {
            label(24,130,"No matches",t.foreground);
            label(276,130,"Try a shorter name",t.muted);
        } else {
            auto i=selected();
            unsigned id=stations.ids[i];
            label(276,99,stations.title(i),t.accent);
            std::snprintf(line,sizeof line,"CH %02u",id+1);
            label(552,99,line,t.foreground);
            label(276,128,"LINK",t.muted);
            ui.meter({340,130,276,10},55+int(id*17%46));
            c.rect({276,153,340,2},t.track);
            auto content=history.content(c);
            constexpr const char* messages[]={"BEACON RX","LINK CHECK","SYNC OK","REPORT RX","ACK SENT"};
            for (int n=offset()/24;n<offset()/24+5;++n) {
                std::snprintf(line,sizeof line,"14:%02d  %-10s -%02u dB",59-n,messages[(n+id)%5],60+(id+3*n)%32);
                content.text(line,Point{0,n*24},TextStyle{Scale{2},t.foreground});
            }
            Scrollbar{std::size_t(history.contentSize().height),log.height,std::size_t(offset())}.draw(ui,{612,log.y,4,log.height});
        }
        c.rect({24,304,592,2},t.track);
        label(24,322,editing?"ENTER Finish    ESC Leave field    CTRL+A All":"ENTER Search    UP/DOWN Select    PGUP/DN Log",t.muted);
    }
};
}
