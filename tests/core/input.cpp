#include <amber8/amber8.hpp>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace amber8;
#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::fprintf(stderr,"input.cpp:%d: %s\n",__LINE__,#__VA_ARGS__); std::abort(); \
} } while (false)

static void rectangles() {
    using namespace layout;
    constexpr Rect box{-3,5,11,7};
    constexpr auto padded=inset(box,{2,1,3,2});
    static_assert(padded.x==-1 && padded.y==6 && padded.width==6 && padded.height==4);
    constexpr auto center=align(box,{4,2});
    static_assert(center.x==0 && center.y==7);
    CHECK(inset(box,{INT_MAX,1,INT_MAX,0}).empty());
    CHECK(align(box,{20,20}).width==11);
    CHECK(split(box,Axis::Vertical,-4).second.height==7);
    CHECK(split(box,Axis::Horizontal,30).second.empty());
    CHECK(proportional(box,Axis::Horizontal,2,3).first.width==7);
    CHECK(proportional(box,Axis::Vertical,1,0).second.height==7);
    CHECK(proportional({0,0,INT_MAX,1},Axis::Horizontal,INT_MAX-1,INT_MAX).first.width==INT_MAX-1);
    CHECK(column(box,-1,3).empty() && row(box,3,3).empty() && row(box,0,0).empty());
    for (int n=1;n<=15;++n) {
        int x=box.x,y=box.y;
        for (int i=0;i<n;++i) {
            auto col=column(box,i,n), line=row(box,i,n);
            CHECK(col.x==x && line.y==y && col.height==7 && line.width==11);
            CHECK(col.width==11/n || col.width==11/n+1);
            CHECK(line.height==7/n || line.height==7/n+1);
            x+=col.width;
            y+=line.height;
        }
        CHECK(x==8 && y==12);
    }
    for (auto h:{HorizontalAlign::Left,HorizontalAlign::Center,HorizontalAlign::Right})
    for (auto v:{VerticalAlign::Top,VerticalAlign::Middle,VerticalAlign::Bottom}) {
        auto r=align(box,{4,2},h,v);
        CHECK(r.x==(h==HorizontalAlign::Left?-3:h==HorizontalAlign::Center?0:4));
        CHECK(r.y==(v==VerticalAlign::Top?5:v==VerticalAlign::Middle?7:10));
    }
}

static void mapping() {
    constexpr Size logical{640,360};
    constexpr auto view=Viewport::fit(logical,{1366,768});
    static_assert(view.bounds.width==1280 && view.bounds.height==720);
    static_assert(view.bounds.x==43 && view.bounds.y==24);
    CHECK(!view.map(42.99,24) && !view.map(43,23.99));
    CHECK(!view.map(1323,24) && !view.map(43,744));
    CHECK(!view.map(NAN,24) && !view.map(43,INFINITY));
    CHECK(view.map(43,24)->x==0 && view.map(43,24)->y==0);
    CHECK(view.map(1322.9,743.9)->x==639 && view.map(1322.9,743.9)->y==359);
    CHECK(!Viewport::fit(logical,{0,300}).map(0,0));
    CHECK(!Viewport::fit({0,1},{500,300}).map(0,0));
    auto small=Viewport::fit(logical,{321,201});
    CHECK(small.bounds.width==321 && small.bounds.height==180 && small.bounds.y==10);
    auto huge=Viewport::fit({INT_MAX,INT_MAX},{INT_MAX,INT_MAX-1});
    CHECK(huge.bounds.width==INT_MAX-1);
    for (Size output:{Size{1,1},Size{321,201},Size{639,900},Size{801,601},Size{1920,1080}}) {
        auto mapping=Viewport::fit(logical,output);
        auto b=mapping.bounds;
        CHECK(b.width>0 && b.height>0 && b.x>=0 && b.y>=0);
        CHECK(b.x+b.width<=output.width && b.y+b.height<=output.height);
        for (int i=0;i<b.width;++i)
            CHECK(mapping.map(b.x+i,b.y)->x==i*640/b.width);
        for (int i=0;i<b.height;++i)
            CHECK(mapping.map(b.x,b.y+i)->y==i*360/b.height);
        std::printf("%d %d %d %d\n",b.x,b.y,b.width,b.height);
    }
}

static void replay() {
    using A=PointerAction;
    constexpr auto touch=PointerSource::Touch;
    constexpr Modifiers ctrl{false,true};
    const Event events[]={
        KeyEvent{Key::right,KeyAction::Down,ctrl,true},
        KeyEvent{Key::right,KeyAction::Up,ctrl},TextEvent{"Café"},
        PointerEvent{{2,3},A::Move},PointerEvent{{4,5},A::Down,PointerSource::Mouse,Button::Primary},
        PointerEvent{{4,5},A::Up,PointerSource::Mouse,Button::Primary},
        PointerEvent{{5,6},A::Down,touch,Button::Primary,42},
        PointerEvent{{7,8},A::Drag,touch,Button::Primary,42},
        PointerEvent{{8,9},A::Up,touch,Button::Primary,42},
        WheelEvent{{1,2},.5,-1.25,WheelUnit::Pixels,ctrl}
    };
    int keys=0,text=0,moves=0,clicks=0,drags=0,wheels=0;
    for (auto& event:events) {
        if (auto k=std::get_if<KeyEvent>(&event)) {
            CHECK(k->key==Key::right && k->modifiers.control);
            CHECK(k->repeat==(k->action==KeyAction::Down));
            keys+=k->action==KeyAction::Down;
        } else if (auto t=std::get_if<TextEvent>(&event)) {
            CHECK(t->text=="Café");
            text+=int(t->text.size());
        } else if (auto p=std::get_if<PointerEvent>(&event)) {
            if (p->source==touch) CHECK(p->id==42);
            moves+=p->action==A::Move;
            clicks+=p->action==A::Up;
            drags+=p->action==A::Drag;
            std::printf("%d %d %d\n",int(p->action),p->position.x,p->position.y);
        } else {
            auto w=std::get<WheelEvent>(event);
            CHECK(w.dx==.5 && w.dy==-1.25 && w.unit==WheelUnit::Pixels && w.modifiers.control);
            ++wheels;
        }
    }
    CHECK(keys==1 && text==5 && moves==1 && clicks==2 && drags==1 && wheels==1);
}
int main() { rectangles(); mapping(); replay(); }
