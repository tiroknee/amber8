#pragma once
#include <SDL3/SDL.h>
#ifdef __linux__
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <poll.h>
#include <unistd.h>
#include <vector>
#endif

namespace amber8::sdl {
// Linux KMSDRM experiment. Borrow readiness only. SDL owns the descriptors,
// reads input and handles device changes on the main thread.
class InputWait {
#ifdef __linux__
    std::vector<pollfd> devices;
    Uint64 nextScan = 0;
    bool active = false;

    void scan() {
        devices.clear();
        DIR* dir = opendir("/proc/self/fd");
        if (!dir) return;
        while (auto entry = readdir(dir)) {
            char path[128];
            auto n = readlinkat(dirfd(dir),entry->d_name,path,sizeof(path)-1);
            if (n <= 0) continue;
            path[n] = 0;
            if (!std::strncmp(path,"/dev/input/",11))
                devices.push_back({std::atoi(entry->d_name),POLLIN,0});
        }
        closedir(dir);
    }
#endif
public:
    explicit InputWait(bool enabled) {
#ifdef __linux__
        active = enabled && !std::strcmp(SDL_GetCurrentVideoDriver(),"kmsdrm");
#else
        (void)enabled;
#endif
    }

    bool next(SDL_Event& event, int timeout = -1) {
#ifdef __linux__
        if (active) {
            auto start = SDL_GetTicks();
            for (;;) {
                if (SDL_PollEvent(&event)) return true;
                auto now = SDL_GetTicks();
                if (timeout >= 0 && now-start >= Uint64(timeout)) return false;
                if (now >= nextScan) {
                    scan();
                    nextScan = now + 1000;
                }
                // Pump SDL periodically for hotplug, signals and queued events.
                int delay = devices.empty() ? 16 : 50;
                if (timeout >= 0) delay = std::min(delay,timeout-int(now-start));
                int ready = poll(devices.data(),devices.size(),delay);
                if (ready < 0) {
                    active = false;
                    break;
                }
                if (ready) {
                    if (SDL_PollEvent(&event)) return true;
                    // An unplugged or unread descriptor must never spin.
                    nextScan = 0;
                    SDL_Delay(2);
                }
            }
        }
#endif
        return timeout < 0 ? SDL_WaitEvent(&event) : SDL_WaitEventTimeout(&event,timeout);
    }
};
}
