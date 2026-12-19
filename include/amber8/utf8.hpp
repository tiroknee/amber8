#pragma once
#include "symbols.hpp"
#include <algorithm>
#include <iterator>
#include <string_view>

namespace amber8::font {
inline char32_t decode(std::string_view& s) {
    if (s.empty()) return 0;
    unsigned char first = s.front();
    s.remove_prefix(1);
    if (first < 128) return first;
    if (first < 0xc2 || first > 0xf4) return 0xfffd;
    int n = first < 0xe0 ? 1 : first < 0xf0 ? 2 : 3;
    char32_t code = first & (63 >> n);
    for (int i=0; i<n; ++i) {
        if (s.empty() || (s.front() & 0xc0) != 0x80) return 0xfffd;
        code = (code << 6) | (s.front() & 63);
        s.remove_prefix(1);
    }
    if ((n==2 && code<0x800) || (n==3 && code<0x10000) ||
        (code>=0xd800 && code<=0xdfff) || code>0x10ffff) return 0xfffd;
    return code;
}
inline const Symbol* lookup(char32_t code) {
    auto it = std::lower_bound(std::begin(symbols),std::end(symbols),code,
        [](const Symbol& s,char32_t value){ return s.code<value; });
    return it!=std::end(symbols) && it->code==code ? it : nullptr;
}
inline bool selector(char32_t c) { return c==0xfe0e || c==0xfe0f; }
inline int advance(const Symbol* s, int spacing) {
    return s && s->width==6 ? 6 : (s ? s->width : 5)+spacing;
}
inline int height(std::string_view label) {
    int h=7;
    while (!label.empty()) {
        auto c=decode(label);
        if (c<128) {
            if (std::string_view("gjpqy,;").find(char(c))!=std::string_view::npos) h=std::max(h,8);
        } else if (auto s=lookup(c)) h=std::max(h,int(s->height));
    }
    return h;
}
inline int units(char32_t c, int spacing) {
    if (selector(c)) return 0;
    return advance(c<128 ? nullptr : lookup(c),spacing);
}
inline std::int64_t width(std::string_view label,int spacing=1) {
    std::int64_t total=0;
    int tail=0;
    while (!label.empty()) {
        auto code=decode(label);
        if (selector(code)) continue;
        auto s=code<128 ? nullptr : lookup(code);
        total+=advance(s,spacing);
        tail=s && s->width==6 ? 0 : spacing;
    }
    return total-tail;
}
inline std::string_view fit(std::string_view label,int available) {
    auto rest=label;
    while (!rest.empty()) {
        auto before=rest;
        available-=units(decode(rest),1);
        if (available<0) return label.substr(0,label.size()-before.size());
    }
    return label;
}
}
