#include <amber8/amber8.hpp>
#include <csignal>
#include <cstdlib>
#include <limits>
#include <type_traits>

using namespace amber8;
static_assert(version::major == 1 && version::minor == 0 && version::patch == 0);
static_assert(version::prerelease == "rc.1" && version::string == "1.0.0-rc.1");
static_assert(sizeof(Scale) == 1 && sizeof(Shade) == 1);
static_assert(!std::is_constructible_v<Scale, bool>);
static_assert(!std::is_constructible_v<Scale, double>);
static_assert(!std::is_constructible_v<Opacity, bool>);
static_assert(!std::is_convertible_v<int, StrokeWidth>);
static_assert(!std::is_convertible_v<Scale, Spacing>);
static_assert(!std::is_convertible_v<Spacing, LineSpacing>);
static_assert(!std::is_convertible_v<HorizontalAlign, VerticalAlign>);
static_assert(Scale{255}.value() == 255 && StrokeWidth{1}.value() == 1);
static_assert(Spacing{0}.value() == 0 && LineSpacing{255}.value() == 255);
static_assert(Shade{7}.value() == 7 && Opacity{0.5}.value() == 0.5);
static_assert(CornerRadius{4}.forSize({9, 10}) == 4);

constexpr Rect bounds{-9, 5, 11, 7};
static_assert(bounds.center().x == -4 && bounds.center().y == 8);
static_assert(bounds.inset(2).width == 7 && bounds.inset(4).empty());
static_assert(bounds.movedBy(3, -7).y == -2);
static_assert(bounds.inset(INT32_MIN).width == INT32_MAX);
static_assert(Point{INT32_MAX, INT32_MIN}.movedBy(1, -1).x == INT32_MAX);
static_assert(Point{INT32_MAX, INT32_MIN}.movedBy(1, -1).y == INT32_MIN);

constexpr Result<Size> valid = Size{2, 4};
constexpr Result<Size> invalid = Error::InvalidDimensions;
static_assert(valid && valid.value().height == 4);
static_assert(!invalid && invalid.error() == Error::InvalidDimensions);

// Defined in a second translation unit using individual headers.
Result<Point> centerOf(Rect);

#define CHECK(...) do { if (!(__VA_ARGS__)) return __LINE__; } while (false)
int main(int argc, char** argv) {
    Canvas screen{16, 16};
    Rect box{1, 2, 8, 4};
    box.width += 2;
    if (argc > 1) {
        // Observe the debug assertion without generating a core file.
        std::signal(SIGABRT, [](int) { std::_Exit(90); });
        switch (argv[1][0]) {
            case 's': return Scale{256}.value();
            case 'o': return int(Opacity{-1}.value());
            case 'r': return CornerRadius{3}.forSize(box.size());
            case 'g': box.width = -1; screen.rect(box); break;
        }
        return 1;
    }

    auto center = centerOf(box);
    CHECK(center && center.value().x == 6 && center.value().y == 4);
    CHECK(centerOf({}).error() == Error::InvalidDimensions);
    screen.rect(box, ink, Opacity{0.5});
    CHECK(screen.data()[33] == blend(background, ink, 0.5));
    screen.line(Point{0, 0}, Point{5, 0}, ink, StrokeWidth{2});
    CHECK(screen.data()[16] == ink);
    screen.pixel(Point{0, 0}, background);
    screen.rect(Rect{0, 0, 0, 10});
    CHECK(screen.data()[0] == background);
    screen.text("A", Point{10, 1});
#ifdef NDEBUG
    CHECK(Scale{UINT64_MAX}.value() == 255 && Scale{0}.value() == 1);
    CHECK(StrokeWidth{-1}.value() == 1 && StrokeWidth{256}.value() == 255);
    CHECK(Spacing{-1}.value() == 0 && Spacing{256}.value() == 255);
    CHECK(LineSpacing{-1}.value() == 0 && LineSpacing{256}.value() == 255);
    CHECK(Shade{-1}.value() == 0 && Shade{256}.value() == 7);
    CHECK(Opacity{-1}.value() == 0 && Opacity{2}.value() == 1);
    CHECK(Opacity{std::numeric_limits<double>::quiet_NaN()}.value() == 0);
    CHECK(CornerRadius{-1}.forSize(box.size()) == 0);
    CHECK(CornerRadius{UINT64_MAX}.forSize(box.size()) == 2);
    screen.rect(Rect{0, 0, -1, 1});
    CHECK(screen.data()[0] == background && Size{4, -1}.empty());
#endif
}
