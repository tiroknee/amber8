#include <cstdio>
#include "scene.hpp"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <thread>
#include <sys/resource.h>
#ifdef __APPLE__
#include <mach/mach.h>
#else
#include <unistd.h>
#endif

using Clock=std::chrono::steady_clock;
using namespace std::chrono;
static size_t calls;
void* operator new(size_t n) {
    ++calls;
    if (auto p=std::malloc(n?n:1)) return p;
    throw std::bad_alloc();
}
void* operator new[](size_t n) { return ::operator new(n); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p,size_t) noexcept { std::free(p); }
void operator delete[](void* p,size_t) noexcept { std::free(p); }

long resident() {
#ifdef __APPLE__
    mach_task_basic_info_data_t info{};
    mach_msg_type_number_t n=MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(),MACH_TASK_BASIC_INFO,(task_info_t)&info,&n)==KERN_SUCCESS)
        return info.resident_size/1024;
#else
    long total,pages;
    if (std::ifstream("/proc/self/statm")>>total>>pages) return pages*sysconf(_SC_PAGESIZE)/1024;
#endif
    return -1;
}
double cpu() {
    rusage r{};
    getrusage(RUSAGE_SELF,&r);
    return r.ru_utime.tv_sec+r.ru_stime.tv_sec+(r.ru_utime.tv_usec+r.ru_stime.tv_usec)*1e-6;
}
int main(int argc,char** argv) {
    if (argc!=3) return 2;
    std::string_view mode=argv[1];
    Renderer out;
    Scene scene;
    scene.paint(out,false);
    puts("ready");
    fflush(stdout);
    bool partial=mode=="partial";
    bool paced=mode=="active" || mode=="idle";
    for (int i=0;i<30;++i) {
        scene.event(i,mode);
        scene.paint(out,partial);
    }
    int count=paced?30*std::max(1,atoi(argv[2])):300;
    std::vector<double> draw(count),input(count);
    int frames=0;
    size_t allocations=0;
    double peak=0,renderCPU=0;
    double c0=cpu(),prev=c0;
    auto start=Clock::now(),last=start;
    for (int i=0;i<count;++i) {
        auto event=Clock::now();
        scene.event(i,mode);
        double beforeCPU=cpu();
        auto before=Clock::now();
        size_t base=calls;
        bool changed=scene.paint(out,partial);
        // Preserve each framebuffer write even when no presentation follows.
        asm volatile("" : : "r"(out.data()) : "memory");
        allocations+=calls-base;
        auto end=Clock::now();
        renderCPU+=cpu()-beforeCPU;
        if (changed) {
            draw[frames]=duration<double,std::micro>(end-before).count();
            input[frames++]=duration<double,std::micro>(end-event).count();
        }
        if (paced) std::this_thread::sleep_until(start+nanoseconds(1000000000LL*(i+1)/30));
        auto now=Clock::now();
        if (now-last>=milliseconds(100) || (!paced && i==count-1)) {
            double current=cpu();
            peak=std::max(peak,100*(current-prev)/duration<double>(now-last).count());
            last=now;
            prev=current;
        }
    }
    double seconds=duration<double>(Clock::now()-start).count();
    prev=cpu();
    long rss=resident();
    rusage usage{};
    getrusage(RUSAGE_SELF,&usage);
#ifdef __APPLE__
    usage.ru_maxrss/=1024;
#endif
    printf("{\"frames\":%d,\"seconds\":%.6f,\"cpu_pct\":%.4f,\"peak_pct\":%.4f,"
           "\"draw_cpu_pct\":%.4f,\"rss_kib\":%ld,\"peak_kib\":%ld,\"new_calls\":%zu,"
           "\"fps\":%.3f",frames,seconds,100*(prev-c0)/seconds,peak,100*renderCPU/seconds,
           rss,usage.ru_maxrss,allocations,frames/seconds);
    if (frames) {
        std::sort(draw.begin(),draw.begin()+frames);
        std::sort(input.begin(),input.begin()+frames);
        printf(",\"median_us\":%.3f,\"p95_us\":%.3f,\"p99_us\":%.3f,\"input95_us\":%.3f",
            (draw[(frames-1)/2]+draw[frames/2])/2,draw[(95*frames-1)/100],
            draw[(99*frames-1)/100],input[(95*frames-1)/100]);
    }
    puts("}");
    for (int i=0;i<640*360;++i) {
        auto p=out.data()[i];
        putchar(p>>16&255); putchar(p>>8&255); putchar(p&255);
    }
    return (mode=="idle"?frames!=0:frames!=count);
}
