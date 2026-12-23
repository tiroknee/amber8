#include "../../examples/radio/styles.hpp"
// Compile each actual browser download with -DEXPORT_BITS=1, 2 or 3.
#include "../../examples/pixelart/art.hpp"
#if EXPORT_BITS == 1
#include "art1.hpp"
constexpr auto& expected = artwork::star1;
#elif EXPORT_BITS == 2
#include "art2.hpp"
constexpr auto& expected = artwork::star2;
#else
#include "art3.hpp"
constexpr auto& expected = artwork::star3;
#endif
int main() { return mySprite.data != expected.expand(amber8::ramp(demo::amber.accent)).data; }
