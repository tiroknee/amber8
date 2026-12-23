#pragma once
#include "styles.hpp"
#include <amber8/menu.hpp>
#include <amber8/invalidation.hpp>

namespace demo {
using namespace amber8;
struct Receiver {
    Menu<4> menu{std::array<Item,4>{{{"TUNE"}, {"MONITOR"}, {"THEME"}, {"RESET"}}}};
    Invalidation dirty;
    int channel = 0, palette = 0;
    bool monitor = true;
    inline static constexpr WidgetStyle themes[] = {phosphor, amber, ice, eink};
    static_assert(std::size(themes)==themeCount);

    Action press(Key key) {
        auto action = menu.press(key);
        if (action == Action::activate) {
            switch (menu.selected()) {
            case 0: channel = (channel+1)%3; break;
            case 1: monitor = !monitor; break;
            case 2: palette = (palette+1)%themeCount; break;
            case 3:
                if (!channel && !palette && monitor) return action;
                channel = palette = 0;
                monitor = true;
            }
        }
        if (action == Action::activate || action == Action::moved) dirty.invalidate();
        return action;
    }

    bool paint(Canvas& c) {
        if (!dirty.consume()) return false;
        constexpr const char* freq[] = {"145.500", "146.520", "147.240"};
        constexpr const char* names[] = {"PHOSPHOR", "AMBER", "ICE", "E-INK"};
        constexpr int signal[] = {82, 55, 34};
        auto t = themes[palette];
        Widgets w{c, t};
        c.clear(t.background);
        c.text("RNET", Point{28, 22}, TextStyle{Scale{3}, t.accent});
        c.text("RECEIVER / 01", Point{114, 28}, TextStyle{Scale{2}, t.muted});
        c.text(names[palette], Point{500, 28}, TextStyle{Scale{2}, t.accent});
        c.rect({28,60,584,2}, t.track);
        c.text(freq[channel], Point{28, 89}, TextStyle{Scale{10}, t.foreground});
        c.text("MHZ", Point{460, 131}, TextStyle{Scale{4}, t.accent});
        w.label({28,192}, "SIGNAL");
        w.meter({116,194,254,10}, signal[channel]);
        w.label({468,192}, "MONITOR");
        w.toggle({572,190}, monitor);
        c.rect({28,239,584,2}, t.track);
        menu.row(w, {28,265}, 76);
        c.text("ARROWS MOVE    ENTER SELECT    ESC EXIT", Point{28, 322}, TextStyle{Scale{2}, t.muted});
        return true;
    }
};
}
