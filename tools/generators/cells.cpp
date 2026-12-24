// Convert the source masters only. Phosphor a2bdb4f (MIT), ANAKRON (OFL).
#include <amber8/font.hpp>
#include <amber8/symbols.hpp>
#include "../../examples/showroom/reading/terminal_glyphs.hpp"
#include <cstdio>
int main() {
    using namespace amber8::font;
    for (int c=32;c<127;++c) {
        auto bits=glyph[chars.find(char(c))];
        std::printf("0 %d 5 6",c);
        if (std::string_view("gjpqy,;").find(char(c))!=std::string_view::npos) std::printf(" 0");
        for (int y=6;y>=0;--y) std::printf(" %u",unsigned((bits>>(8*y))&31));
        std::printf("\n2 %d 8 8",c);
        for (auto r:demo::reading::terminalGlyphs[c-32]) std::printf(" %u",unsigned(r));
        std::puts("");
    }
    for (auto s:symbols) {
        std::printf("1 %u %d %d",unsigned(s.code),s.width,s.width+(s.width!=6));
        for (int y=0;y<s.height;++y) std::printf(" %u",unsigned(rows[s.offset+y]));
        std::puts("");
    }
}
