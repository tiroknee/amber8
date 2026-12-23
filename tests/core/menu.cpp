#include "../../examples/radio/receiver.hpp"
#include "lakeside.hpp"
#include <iostream>

#define CHECK(expr) do { if (!(expr)) { std::cerr << #expr << " failed\n"; return 1; } } while (0)

int main() {
    using namespace amber8;
    using demo::ice;
    using demo::amber;
    using demo::phosphor;
    Menu<0> empty{{}};
    CHECK(empty.press(Key::enter) == Action::none);
    Menu<2> off{std::array<Item,2>{{{"A",false},{"B",false}}}};
    CHECK(off.selected() == 2 && off.press(Key::right) == Action::none);
    CHECK(off.press(Key::space) == Action::none && off.press(Key::escape) == Action::back);
    Menu<3> list{std::array<Item,3>{{{"A"},{"B",false},{"C"}}}};
    CHECK(list.press(Key::home) == Action::none);
    for (auto key : {Key::left, Key::up, Key::backTab, Key::end}) {
        CHECK(list.press(key) == Action::moved && list.selected() == 2);
        CHECK(list.press(Key::enter) == Action::activate);
        CHECK(list.press(Key::home) == Action::moved);
    }
    Canvas c;
    for (auto key : {Key::right, Key::down, Key::tab}) {
        CHECK(list.press(key) == Action::moved && list.selected() == 2);
        list.list({c, ice}, {0,0,48,26});
        CHECK(c.data()[0] == ice.accent);
        CHECK(list.press(key) == Action::moved && list.selected() == 0);
    }
    Widgets w{c, amber};
    w.meter({0,0,8,10}, -1);
    CHECK(c.data()[0] == amber.track);
    w.meter({0,0,8,10}, 111);
    CHECK(c.data()[7] == amber.accent);

    // Compare the command strip on identical underlays, without lake effects.
    lakeside::Screen oracle;
    lakeside::UI ui;
    Menu<4> strip{std::array<Item,4>{{{"WEATHER"},{"TODAY"},{"SETTINGS"},{"ABOUT"}}}};
    for (int i = 0; i < 4; ++i) {
        c.clear(phosphor.background);
        std::fill(oracle.pixels.begin(), oracle.pixels.end(), lake::bg);
        ui.pick = i;
        oracle.menu(ui);
        strip.row({c,phosphor},{30,164},61);
        CHECK(std::equal(c.data()+164*640, c.data()+190*640, oracle.pixels.begin()+164*640));
        strip.press(Key::right);
    }
    demo::Receiver r;
    CHECK(r.paint(c));
    for (int i = 0; i < 1000; ++i) CHECK(!r.paint(c));
    r.press(Key::enter);
    r.press(Key::tab);
    r.press(Key::space);
    CHECK(!r.monitor && r.channel == 1 && r.paint(c) && !r.paint(c));
    r.press(Key::right);
    for (auto t : {amber, ice, demo::eink, phosphor}) {
        r.press(Key::enter);
        CHECK(r.paint(c) && c.data()[0] == t.background && !r.paint(c));
    }
    r.press(Key::end);
    r.press(Key::enter);
    CHECK(r.monitor && !r.channel && r.paint(c));
    r.press(Key::enter);
    CHECK(!r.paint(c) && r.press(Key::escape) == Action::back);
    std::cout << "Menu strip parity, navigation, themes and idle passed\n";
}
