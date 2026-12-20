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
