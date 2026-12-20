// Linux-only diagnostic. No Amber8 code or drawing loop.
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

static void check(bool ok) {
    if (!ok) {
        fprintf(stderr, "%s\n", SDL_GetError());
        exit(1);
    }
}

static void memory(const char *stage) {
    FILE *f = fopen("/proc/self/smaps", "r");
    if (!f) { perror("smaps"); exit(1); }
    char line[1024];
    long total = 0, llvm = 0, gallium = 0, anon = 0, n;
    bool l = false, g = false;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "%*x-%*x %*s %*x %*x:%*x %ld", &n) == 1) {
            l = strstr(line, "libLLVM") != NULL;
            g = strstr(line, "libgallium") != NULL;
        } else if (sscanf(line, "Rss: %ld", &n) == 1) {
            total += n;
            if (l) llvm += n;
            if (g) gallium += n;
        } else if (sscanf(line, "Anonymous: %ld", &n) == 1) anon += n;
    }
    fclose(f);
    printf("KiB %-10s rss=%ld llvm=%ld gallium=%ld anonymous=%ld\n",
           stage, total, llvm, gallium, anon);
}

static void sample(int interval) {
    SDL_Event e;
    int events = 0, calls = 0;
    struct rusage a, b;
    getrusage(RUSAGE_SELF, &a);
    Uint64 start = SDL_GetTicksNS();
    clock_t cpu = clock();
    for (;;) {
        int left = 3000 - (int)((SDL_GetTicksNS()-start)/1000000);
        if (left <= 0) break;
        ++calls;
        if (interval < 0) events += SDL_WaitEventTimeout(&e, left);
        else {
            if (interval) while (SDL_PollEvent(&e)) ++events;
            SDL_Delay(interval && interval < left ? interval : left);
        }
    }
    double elapsed = (SDL_GetTicksNS()-start)*1e-9;
    double pct = 100.0*(clock()-cpu)/CLOCKS_PER_SEC/elapsed;
    getrusage(RUSAGE_SELF, &b);
    printf("interval_ms=%d cpu_pct=%.3f switches_s=%.1f calls=%d events=%d\n",
           interval, pct, (b.ru_nvcsw-a.ru_nvcsw)/elapsed, calls, events);
}

int main(int argc, char **argv) {
    setbuf(stdout, NULL);
    memory("start");
    check(SDL_Init(SDL_INIT_VIDEO));
    memory("video");
    SDL_Window *w = SDL_CreateWindow("Idle probe",640,360,SDL_WINDOW_FULLSCREEN |
                                    SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    check(w != NULL);
    memory("window");
    SDL_Renderer *r = SDL_CreateRenderer(w,NULL);
    check(r != NULL);
    printf("driver=%s renderer=%s\n",SDL_GetCurrentVideoDriver(),SDL_GetRendererName(r));
    memory("renderer");
    SDL_Texture *t = SDL_CreateTexture(r,SDL_PIXELFORMAT_XRGB8888,
                                       SDL_TEXTUREACCESS_STREAMING,640,360);
    check(t != NULL);
    memory("texture");
    static Uint32 buffer[640*360];
    for (int i=0;i<640*360;++i) buffer[i]=0x100a02;
    check(SDL_SetTextureScaleMode(t,SDL_SCALEMODE_NEAREST));
    check(SDL_UpdateTexture(t,NULL,buffer,640*4));
    check(SDL_RenderTexture(r,t,NULL,NULL));
    check(SDL_RenderPresent(r));
    memory("present");
    if (SDL_GL_GetCurrentContext()) {
        typedef const unsigned char *(*GetString)(unsigned int);
        GetString get = (GetString)SDL_GL_GetProcAddress("glGetString");
        if (get) printf("GL_RENDERER=%s\n", get(0x1F01));
    }
    SDL_Delay(500);
    SDL_Event e;
    while (SDL_PollEvent(&e)) {}
    if (argc > 1 && !strcmp(argv[1],"wait")) sample(-1);
    else if (argc == 1) {
        int steps[] = {-1,0,16,8,4,-1};
        for (unsigned i=0;i<sizeof steps/sizeof *steps;++i) sample(steps[i]);
    }
    SDL_DestroyTexture(t);
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(w);
    SDL_Quit();
}
