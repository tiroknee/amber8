#pragma once
#include "widgets.hpp"
#include <array>

namespace amber8 {
enum class Key { left, right, up, down, tab, backTab, home, end, enter, space, escape };
enum class Action { none, moved, activate, back };
struct Item {
    std::string_view title;
    bool enabled = true;
};

template<std::size_t N>
class Menu {
    std::array<Item, N> items_;
    std::size_t focus_ = N;

    Action seek(std::size_t i, bool reverse) {
        for (std::size_t j = 0; j < N; ++j) {
            if (items_[i].enabled) {
                if (i == focus_) break;
                focus_ = i;
                return Action::moved;
            }
            i = next(i, reverse);
        }
        return Action::none;
    }

    static std::size_t next(std::size_t i, bool reverse) {
        if (reverse) return i == 0 ? N-1 : i-1;
        return i+1 == N ? 0 : i+1;
    }
public:
    explicit Menu(std::array<Item, N> items) : items_(items) { seek(0, false); }
    std::size_t selected() const { return focus_; }

    Action press(Key k) {
        if (k == Key::escape) return Action::back;
        if (focus_ == N) return Action::none;
        switch (k) {
        case Key::enter: case Key::space: return Action::activate;
        case Key::home: return seek(0, false);
        case Key::end: return seek(N-1, true);
        case Key::left: case Key::up: case Key::backTab: return seek(next(focus_, true), true);
        case Key::right: case Key::down: case Key::tab: return seek(next(focus_, false), false);
        default: return Action::none;
        }
    }

    void row(Widgets ui, int x, int y, int gap = 12) const {
        for (std::size_t i = 0; i < N; ++i) {
            int width = int(font::width(items_[i].title))*2 + 26;
            ui.button(x, y, width, items_[i].title, i == focus_, items_[i].enabled);
            x += width + gap;
        }
    }

    void list(Widgets ui, int x, int y, int width, std::size_t rows = N) const {
        auto start = focus_ < N && focus_ >= rows ? focus_ - rows + 1 : 0;
        for (auto i = start; i < N && i-start < rows; ++i, y += 34)
            ui.button(x, y, width, items_[i].title, i == focus_, items_[i].enabled);
    }
};
}
