#include <amber8/font.hpp>
#include <iostream>

// Generate the showroom mark from the same 5x7 bitmap as Canvas::text.
int main() {
    constexpr auto eight = amber8::font::glyph[amber8::font::chars.find('8')];
    for (int y=0; y<7; ++y)
        for (int x=0; x<5; ++x)
            if ((eight >> ((6-y)*8+4-x)) & 1)
                std::cout << 'M' << x << ' ' << y << "h1v1h-1z";
}
