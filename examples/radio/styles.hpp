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
}
