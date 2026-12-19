#pragma once
#include <utility>

namespace amber8 {
class Invalidation {
    bool dirty_ = true;
public:
    void invalidate() { dirty_ = true; }
    bool consume() { return std::exchange(dirty_, false); }
};
}
