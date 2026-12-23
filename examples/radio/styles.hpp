#pragma once
#include <amber8/widgets.hpp>

// Display choices shared by the example receiver and showroom.
namespace demo {
inline constexpr amber8::WidgetStyle phosphor{
    amber8::Color{0x020c09}, amber8::Color{0x89ffad}, amber8::Color{0x89ffad}, amber8::Color{0x70ba91}, amber8::Color{0x15372b}};
inline constexpr amber8::WidgetStyle amber{
    amber8::Color{0x130e09}, amber8::Color{0xffe4b3}, amber8::Color{0xffb43e}, amber8::Color{0xd7a76c}, amber8::Color{0x44301d}};
inline constexpr amber8::WidgetStyle ice{
    amber8::Color{0x081323}, amber8::Color{0xe1f3ff}, amber8::Color{0x68dcff}, amber8::Color{0x92b8d2}, amber8::Color{0x193451}};
// The paper theme uses opaque, high-contrast widget colors chosen from
// a 16-tone white-to-black ramp; no blend is required to read buttons.
inline constexpr amber8::WidgetStyle eink{
    amber8::Color{0xffffff}, amber8::Color{0x000000}, amber8::Color{0x000000},
    amber8::Color{0x555555}, amber8::Color{0xbbbbbb}, amber8::Opacity{1}, amber8::Opacity{1}};
inline constexpr auto themeCount=4;
inline constexpr bool isPaper(amber8::WidgetStyle t) {
    return t.background==eink.background && t.accent==eink.accent;
}
inline constexpr amber8::ToneRamp themeTones(amber8::WidgetStyle t) {
    return amber8::toneRamp(isPaper(t)?t.background:amber8::Color{},t.accent);
}
// RC1-compatible 1/2/3-bit artwork remains an explicit legacy exception.
// Map its eight entries onto the paper's 16 tones; preserve its existing
// RGB values in the other themes for legacy assets and parity.
inline constexpr amber8::Ramp artworkRamp(amber8::WidgetStyle t) {
    if (!isPaper(t)) return amber8::ramp(t.accent);
    amber8::Ramp colors{};
    auto tones=themeTones(t);
    for (unsigned i=0;i<8;++i) colors[i]=tones[(i*15+3)/7];
    return colors;
}
}
