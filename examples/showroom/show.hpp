#pragma once
#include <cstdint>
#include <amber8/color.hpp>

// Shared single-instance showroom. Pixels remain valid until the next step.
extern "C" {
const std::uint32_t* step(int scene,int key,int theme);
int palette();
unsigned swatch(int i);
int selected();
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

void partialScans(bool enabled);
amber8::Ramp artworkColors();

namespace amber8 { class Canvas; class PixelEditor; }
amber8::Canvas& showroomCanvas();
const std::uint32_t* drawEditor(const amber8::PixelEditor&,int theme,const char* status);

#include "directory.hpp"
demo::Directory& directoryDemo();
bool directoryEvent(const amber8::Event& event);
