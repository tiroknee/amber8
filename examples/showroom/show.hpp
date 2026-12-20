#pragma once
#include <cstdint>

// Shared single-instance showroom. Pixels remain valid until the next step.
extern "C" {
const std::uint32_t* step(int scene,int key,int theme);
int palette();
void setSample(const char*);
void setSprite(const unsigned char*);
const unsigned char* initialSprite();
}

extern "C" {
void playScan(double nowMs,int rate);
int scanWait(double nowMs);
int advanceScan(double nowMs);
void stopScan();
}

void startAdaptiveScan(std::uint64_t now, int fps);
void retimeScan(std::uint64_t now, int fps);

// Regions are valid until the next step. A zero count requests a full upload.
struct ScanRegion { int x,y,w,h; };
struct ScanDamage {
    ScanRegion regions[14]; // 12 plot strips, progress and rate
    int count=0;
};
void partialScans(bool enabled);
const ScanDamage& scanDamage();

namespace amber8 { class PixelEditor; }
const std::uint32_t* drawEditor(const amber8::PixelEditor&,int theme,const char* status);
