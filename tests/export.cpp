// Compile each actual browser download with -DEXPORT_BITS=1 or 3.
#include "../examples/art.hpp"
#if EXPORT_BITS == 1
#include "art1.hpp"
constexpr auto& expected = artwork::star1;
#else
#include "art3.hpp"
constexpr auto& expected = artwork::star3;
#endif
int main() { return mySprite.data != expected.data; }
