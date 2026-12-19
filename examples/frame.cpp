#include "rnet.hpp"
#include <iostream>

int main() {
    amber8::Canvas canvas;
    Radio{}.draw(canvas);
    std::cout << "P6\n640 360\n255\n";
    for (int i = 0; i < canvas.width()*canvas.height(); ++i)
        for (int shift : {16, 8, 0}) std::cout.put(char(canvas.data()[i] >> shift));
    return !std::cout;
}
