#include <amber8/geometry.hpp>
#include <amber8/result.hpp>

amber8::Result<amber8::Point> centerOf(amber8::Rect bounds) {
    if (bounds.empty()) return amber8::Error::InvalidDimensions;
    return bounds.center();
}
