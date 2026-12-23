#include <amber8/amber8.hpp>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace amber8;
#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::fprintf(stderr,"widgets.cpp:%d: %s\n",__LINE__,#__VA_ARGS__); std::abort(); \
} } while (false)

struct TestClipboard final : Clipboard {
    std::string data;
    bool writable=true;
    std::string_view read() override { return data; }
    bool write(std::string_view s) override {
        if (!writable) return false;
        data=s;
        return true;
    }
};

constexpr Modifiers shift{true}, ctrl{false,true}, selectWord{true,true};
static KeyEvent key(Key k, Modifiers m={}) { return {k,KeyAction::Down,m}; }

static void editing() {
    char buf[32]="Café ☀ one";
    TextInput input{buf,sizeof buf};
    TestClipboard clip;
    CHECK(input.characters()==10 && input.cursor()==13);
    CHECK(!input.handle(KeyEvent{Key::left,KeyAction::Up}));
    CHECK(!input.handle(key(Key::a)));
    CHECK(input.handle(key(Key::left,ctrl)) && input.cursor()==10);
    CHECK(input.handle(key(Key::left,selectWord)) && input.selection()=="☀ ");
    CHECK(!input.handle(key(Key::c,ctrl),&clip) && clip.data=="☀ ");
    clip.writable=false;
    CHECK(!input.handle(key(Key::x,ctrl),&clip) && input.selection()=="☀ ");
    clip.writable=true;
    CHECK(input.handle(key(Key::x,ctrl),&clip) && input.text()=="Café one");
    CHECK(input.handle(key(Key::v,ctrl),&clip) && input.text()=="Café ☀ one");
    CHECK(input.handle(key(Key::backspace,ctrl)) && input.text()=="Café one");
    CHECK(input.handle(key(Key::home)));
    CHECK(input.handle(key(Key::deleteKey,ctrl)) && input.text()=="one");
    CHECK(input.handle(key(Key::right)));
    CHECK(input.handle(TextEvent{"🙂é"}) && input.text()=="o🙂éne");
    CHECK(input.handle(key(Key::left,shift)) && input.selection()=="é");
    CHECK(input.handle(TextEvent{"ø"}) && input.text()=="o🙂øne");
    CHECK(input.handle(key(Key::left)) && input.cursor()==5);
    CHECK(input.handle(key(Key::backspace)) && input.text()=="oøne");
    CHECK(input.handle(key(Key::deleteKey)) && input.text()=="one");
    CHECK(input.handle(key(Key::end,shift)) && input.selection()=="ne");
    CHECK(input.handle(key(Key::left)) && input.cursor()==1 && input.selection().empty());
    CHECK(input.handle(key(Key::a,ctrl)) && input.selection()=="one");
    CHECK(input.handle(key(Key::deleteKey)) && input.text().empty() && buf[0]==0);
    CHECK(!input.handle(key(Key::backspace)));
    CHECK(!input.handle(key(Key::v)));
    CHECK(input.handle(TextEvent{"a\n\rb\x7f\xed\xa0\x80\xc0\x80\xe2\x82"}));
    CHECK(input.text()=="ab");
    CHECK(input.handle(TextEvent{"�"}) && input.characters()==3);
    CHECK(std::string_view(buf)==input.text());
}

static void limits() {
    TestClipboard clip;
    clip.data="é1🙂2";
    for (bool paste:{false,true}) {
        for (auto options:{TextInputOptions{5,3},TextInputOptions{8,2},TextInputOptions{3,0}}) {
            char storage[10]="";
            TextInput field{storage,sizeof storage,options};
            CHECK(field.handle(paste ? Event{key(Key::v,ctrl)} : Event{TextEvent{clip.data}},&clip));
            CHECK(field.text()=="é1" && field.characters()==2);
            field.selectAll();
            CHECK(!field.handle(TextEvent{"\n\r"}) && field.selection()=="é1");
            CHECK(field.handle(TextEvent{"ABCD"}));
            CHECK(field.text()==(options.maxCharacters==2 ? "AB" : "ABC"));
        }
    }
    char tiny[6]={'A','B',0,0,0,'!'};
    TextInput field{tiny,5};
    field.handle(key(Key::left));
    CHECK(field.handle(TextEvent{"éX"}) && field.text()=="AéB" && tiny[4]==0 && tiny[5]=='!');
    field.handle(key(Key::left,shift));
    CHECK(!field.handle(TextEvent{"🙂"}) && field.selection()=="é");
    CHECK(field.handle(TextEvent{"ab"}) && field.text()=="AabB");
    char partial[4]={'x',char(0xf0),char(0x9f),'!'};
    TextInput safe{partial,sizeof partial};
    CHECK(safe.text()=="x" && partial[1]==0);
    char empty[1]={'!'};
    TextInput zero{nullptr,0}, one{empty,1};
    CHECK(!zero.handle(TextEvent{"a"}) && !one.handle(TextEvent{"a"}) && empty[0]==0);
    char filtered[12]="abc12x";
    TextInput digits{filtered,sizeof filtered,{0,4,[](char32_t c){return c>='0' && c<='9';}}};
    CHECK(digits.text()=="12");
    CHECK(digits.handle(key(Key::v,ctrl),&clip) && digits.text()=="1212");
}

static void report(Canvas& c) {
    for (int i=0;i<c.width()*c.height();++i) std::printf("%06x",unsigned(c.data()[i]));
    std::puts("");
}

static void fieldPixels() {
    Canvas a{80,24}, b{80,24};
    char secret[32]="ABé🙂", stars[8]="****";
    TextInput masked{secret,sizeof secret,{0,0,nullptr,true,100}}, plain{stars,sizeof stars};
    CHECK(masked.cursorVisible(99) && !masked.cursorVisible(100) && masked.cursorVisible(200));
    masked.selectAll();
    TestClipboard clip;
    CHECK(!masked.handle(key(Key::x,ctrl),&clip) && clip.data.empty() && masked.text()=="ABé🙂");
    plain.selectAll();
    masked.draw({a},{2,3,65,18},0);
    plain.draw({b},{2,3,65,18},0);
    CHECK(std::equal(a.data(),a.data()+80*24,b.data()));
    report(a);
    masked.handle(key(Key::end));
    a.clear(Color{0x123456});
    masked.draw({a},{2,3,20,18},0);
    CHECK(masked.scrollX()==29 && a.data()[3*80+21]==WidgetStyle{}.accent);
    CHECK(a.data()[3*80+22]==0x123456 && a.data()[3*80+1]==0x123456);
    masked.draw({a},{2,3,65,18},100);
    CHECK(masked.scrollX()==0 && a.data()[3*80+50]==WidgetStyle{}.background);
    masked.handle(key(Key::home));
    masked.draw({a},{2,3,20,18},0);
    CHECK(masked.scrollX()==0 && a.data()[3*80+2]==WidgetStyle{}.accent);
    report(a);
}

struct Provider final : ListProvider {
    std::size_t n=0;
    mutable std::size_t calls=0, last=0;
    std::size_t size() const override { return n; }
    std::string_view title(std::size_t i) const override {
        CHECK(i<n);
        ++calls;
        last=i;
        return i%2 ? "ODD" : "EVEN";
    }
};

static void scrolling() {
    Canvas c{96,110};
    ScrollView scroll{{3,4,10,12},{100,80}};
    CHECK(scroll.scrollTo({INT_MAX,INT_MAX}));
    CHECK(scroll.offset().x==90 && scroll.offset().y==68);
    CHECK(!scroll.scrollBy({INT_MAX,INT_MAX}));
    c.clear(Color{1});
    scroll.content(c).rect({89,67,12,14},Color{2});
    for (int y=0;y<110;++y) for (int x=0;x<96;++x)
        CHECK(c.data()[y*96+x]==(x>=3 && x<13 && y>=4 && y<16 ? 2u : 1u));
    scroll.resize({0,0,50,50},{70,10});
    CHECK(scroll.offset().x==20 && scroll.offset().y==0);
    scroll.resize({0,0,50,50},{});
    CHECK(scroll.offset().x==0 && scroll.content(c).bounds().empty());
    Rect track{90,2,4,100};
    CHECK(Scrollbar{0,10,0}.thumb(track).empty());
    CHECK(Scrollbar{10,0,0}.thumb(track).empty());
    CHECK(Scrollbar{10,20,10}.thumb(track).height==100);
    CHECK(Scrollbar{100,10,45}.thumb(track).y==47);
    CHECK(Scrollbar{100,10,999}.thumb(track).y==92);
    Provider data;
    ListView list{data,{0,0,86,94}};
    CHECK(list.selected()==ListView::npos && list.press(Key::end)==Action::none);
    list.draw({c});
    CHECK(!data.calls);
    data.n=1000000;
    CHECK(list.selected()==0 && list.press(Key::end)==Action::moved);
    CHECK(list.firstVisible()==999997 && list.selected()==999999);
    list.draw({c});
    CHECK(data.calls==3 && data.last==999999);
    auto bar=list.scrollbar();
    CHECK(bar.thumb(track).height==1 && bar.thumb(track).y==101);
    bar.draw({c},track);
    report(c);
    CHECK(list.handle(key(Key::pageUp))==Action::moved && list.selected()==999996);
    data.n=2;
    CHECK(list.selected()==1 && list.firstVisible()==0);
    CHECK(list.handle(WheelEvent{{1,1},0,-1})==Action::moved && list.selected()==0);
    CHECK(list.handle(PointerEvent{{1,30},PointerAction::Down,PointerSource::Mouse,Button::Primary})==Action::none);
    CHECK(list.handle(PointerEvent{{1,35},PointerAction::Down,PointerSource::Touch,Button::Primary})==Action::moved);
    CHECK(list.selected()==1 && list.handle(key(Key::enter))==Action::activate);
    data.calls=0;
    list.setBounds({0,-34,86,94});
    list.draw({c});
    CHECK(data.calls==1 && data.last==1);
    data.n=0;
    list.draw({c});
    CHECK(list.selected()==ListView::npos && data.calls==1);
    data.n=SIZE_MAX;
    list.setBounds({0,0,86,INT_MAX});
    list.press(Key::end);
    list.draw({c});
    CHECK(data.calls==5 && list.selected()==SIZE_MAX-1);
    list.setBounds({0,0,0,0});
    list.draw({c});
    CHECK(data.calls==5);
}
static void navigation() {
    auto checkStationary = [](auto& menu, std::size_t index) {
        CHECK(menu.next()==Action::none && menu.previous()==Action::none);
        CHECK(menu.first()==Action::none && menu.last()==Action::none);
        CHECK(menu.selected()==index);
    };
    Menu<0> empty{{}};
    Menu<2> disabled{std::array<Item,2>{{{"A",false},{"B",false}}}};
    Menu<2> single{std::array<Item,2>{{{"A",false},{"B"}}}};
    checkStationary(empty,0);
    checkStationary(disabled,2);
    checkStationary(single,1);

    Menu<5> direct{std::array<Item,5>{{{"A",false},{"B"},{"C",false},{"D"},{"E",false}}}};
    auto keyboard = direct;
    auto compare = [&](Action result, Key key, std::size_t index) {
        CHECK(result==keyboard.handle(KeyEvent{key,KeyAction::Down}));
        CHECK(direct.selected()==index && keyboard.selected()==index);
    };
    compare(direct.first(),Key::home,1);
    compare(direct.previous(),Key::up,3);
    compare(direct.next(),Key::down,1);
    compare(direct.next(),Key::tab,3);
    compare(direct.previous(),Key::backTab,1);
    compare(direct.last(),Key::end,3);
    compare(direct.last(),Key::end,3);
    compare(direct.first(),Key::home,1);
}

static void sizing() {
    Canvas c{96,80};
    Widgets ui{c};
    CHECK(ui.rowHeight()==34 && ui.buttonSize("A").height==26);
    CHECK(ui.buttonSize("A").width==font::width("A",TextStyle{Scale{2}})+26);
    CHECK(ui.toggleSize().width==40 && ui.toggleSize().height==18);
    ui.toggle({0,0},true);
    CHECK(c.data()[2*96+24]==ui.style.background && c.data()[2*96+23]==ui.style.accent);

    ui.metrics={Scale{1},14,6,2,24,12,1};
    ui.style.weight=font::Weight::Bold;
    ui.style.buttonAlignment=HorizontalAlign::Right;
    ui.style.normalOpacity=Opacity{0.5};
    ui.style.disabledOpacity=Opacity{0.25};
    CHECK(ui.rowHeight()==16 && ui.toggleSize().width==24 && ui.toggleSize().height==12);
    TextStyle text{Scale{1},ui.style.foreground,font::Weight::Bold};
    CHECK(ui.buttonSize("AB").width==font::width("AB",text)+12);
    Canvas expected{96,80};
    c.clear();
    ui.label({1,1},"AB");
    expected.text("AB",Point{1,1},text);
    ui.label({1,12},"AB",Scale{2});
    text.scale=Scale{2};
    expected.text("AB",Point{1,12},text);
    text.scale=Scale{1};
    text.vertical=VerticalAlign::Middle;
    text.horizontal=HorizontalAlign::Right;
    text.opacity=Opacity{0.5};
    ui.button({2,30,70,14},"AB",false);
    expected.text("AB",Rect{2,30,70,14},text);
    ui.button({2,46,70,14},"AB",true,false);
    text.color=ui.style.muted;
    text.opacity=Opacity{0.25};
    expected.text("AB",Rect{2,46,70,14},text);
    CHECK(std::equal(c.data(),c.data()+96*80,expected.data()));
    ui.toggle(Point{0,64},true);
    ui.toggle(Rect{26,64,32,10},false);
    CHECK(c.data()[65*96+13]==ui.style.background && c.data()[65*96+12]==ui.style.accent);
    CHECK(c.data()[65*96+27]==ui.style.muted && c.data()[65*96+35]==ui.style.track);
    ui.toggle(Rect{60,64,1,1},false);
    CHECK(c.data()[64*96+60]==ui.style.muted);
    report(c);

    c.clear();
    Menu<2> menu{std::array<Item,2>{{{"AB"},{"C"}}}};
    menu.row(ui,{0,0});
    CHECK(c.data()[ui.buttonSize("AB").width-1]==ui.style.accent);
    CHECK(c.data()[ui.buttonSize("AB").width]==0);
    menu.press(Key::down);
    menu.list(ui,{0,20,60,30});
    CHECK(c.data()[35*96]==0 && c.data()[36*96]==ui.style.accent);
    Provider provider;
    provider.n=20;
    ListView list{provider,{0,0,60,46}};
    list.setMetrics(ui.metrics);
    CHECK(list.scrollbar().visible==3);
    CHECK(list.press(Key::pageDown)==Action::moved && list.selected()==3);
    CHECK(list.firstVisible()==1);
    c.clear();
    list.draw(ui);
    CHECK(c.data()[32*96]==ui.style.accent && c.data()[31*96]==0);
    auto click=[&](int y) {
        return list.handle(PointerEvent{{2,y},PointerAction::Down,PointerSource::Mouse,Button::Primary});
    };
    CHECK(click(15)==Action::none && click(16)==Action::moved && list.selected()==2);
    ui.metrics.rowGap=0;
    ui.metrics.buttonHeight=10;
    list.draw(ui);
    CHECK(list.scrollbar().visible==4 && click(20)==Action::moved && list.selected()==3);
    report(c);
    ui.metrics.buttonPadding=INT_MAX;
    ui.metrics.rowGap=INT_MAX;
    CHECK(ui.buttonSize("AB").width==INT_MAX && ui.rowHeight()==INT_MAX);
}

int main() { editing(); limits(); fieldPixels(); scrolling(); navigation(); sizing(); }
