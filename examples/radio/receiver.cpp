#include "receiver.hpp"
#include <iostream>

int main(int argc, char** argv) {
    using namespace amber8;
    demo::Receiver receiver;
    Canvas c;
    auto emit = [&] {
        std::cout << "P6\n640 360\n255\n";
        for (int i = 0; i < 640*360; ++i)
            for (int shift : {16,8,0}) std::cout.put(char(c.data()[i] >> shift));
        std::cout.flush();
    };
    auto send = [&](std::string_view name) {
        static constexpr std::string_view keys[] = {"Left","Right","Up","Down","Tab",
            "ISO_Left_Tab","Home","End","Return","space","Escape"};
        for (int i = 0; i < 11; ++i)
            if (keys[i] == name) return receiver.press(Key(i)) != Action::back;
        return true;
    };
    if (argc == 2 && std::string_view(argv[1]) == "--stream") {
        receiver.paint(c);
        emit();
        std::string key;
        while (std::getline(std::cin, key) && send(key)) {
            if (receiver.paint(c)) emit();
            else std::cout << "idle\n" << std::flush;
        }
    } else {
        for (int i = 1; i < argc; ++i) if (!send(argv[i])) return 0;
        receiver.paint(c);
        emit();
    }
}
