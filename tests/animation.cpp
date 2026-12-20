#include <amber8/animation.hpp>
#include <cassert>
int main() {
    amber8::Animation a;
    unsigned pos=99;
    assert(a.waitMs(0)==-1 && !a.tick(0,pos));
    constexpr std::uint64_t base=1ULL<<34;
    a.start(base,30,15000);
    assert(a.tick(base,pos) && pos==0 && a.waitMs(base)==34);
    assert(!a.tick(base+33,pos) && pos==0);
    assert(a.tick(base+34,pos) && pos==34 && a.waitMs(base+34)==33);
    assert(a.tick(base+509,pos) && pos==500 && a.waitMs(base+509)==25);
    assert(!a.tick(base+509,pos));
    assert(a.tick(base+16000,pos) && pos==15000 && !a.running());
    for (unsigned fps:{5,15,30,60}) {
        a.start(0,fps,15000);
        unsigned count=0;
        for (unsigned t=0;t<=15000;++t)
            if (a.tick(t,pos)) { ++count; assert(pos==t); }
        assert(count==15*fps+1 && !a.running());
    }
    a.start(5,30,100);
    a.stop();
    assert(!a.tick(12,pos));
    a.start(10,0,0);
    assert(a.tick(10,pos) && pos==0 && !a.running());
}
