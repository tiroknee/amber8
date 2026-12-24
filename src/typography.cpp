// SDL types never enter Amber8 public headers.
#include <amber8/canvas.hpp>
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <array>
#include <string>
#include <vector>

namespace amber8 {
namespace font::detail {
#include "faces.inc"

using Native = std::unique_ptr<TTF_Font, decltype(&TTF_CloseFont)>;
using Image = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
using Text = std::unique_ptr<TTF_Text, decltype(&TTF_DestroyText)>;
constexpr SDL_Color white{255,255,255,255};

struct Runtime {
    bool ready = TTF_Init();
    ~Runtime() { if (ready) TTF_Quit(); }
};
struct FaceData {
    Runtime runtime;
    std::vector<unsigned char> bytes;
    std::shared_ptr<FaceData> fallback;
    Native face{nullptr,TTF_CloseFont};
};

static Native openMemory(const void* bytes, std::size_t length, int pixels, bool grid) {
    auto io=SDL_IOFromConstMem(bytes,length);
    Native f{io ? TTF_OpenFontIO(io,true,float(pixels)) : nullptr,TTF_CloseFont};
    if (f) {
        TTF_SetFontHinting(f.get(),grid ? TTF_HINTING_NONE : TTF_HINTING_LIGHT);
        TTF_SetFontKerning(f.get(),!grid);
    }
    return f;
}

// Pixel's compatibility grid is fixed. Materialize native coverage once,
// then magnify by integer runs so the old 1..255 scale range stays bounded.
struct Grid {
    std::array<Cell,95> latin{};
    std::array<Cell,std::size(symbols)> extra{};
    static bool read(Cell& cell, TTF_Font* f, char32_t code, int width, int height) {
        Image im{TTF_RenderGlyph_Blended(f,code,white),SDL_DestroySurface};
        if (!im || im->w<width || im->h<height) return false;
        for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
            Uint8 r,g,b,a;
            if (!SDL_ReadSurfacePixel(im.get(),x,y,&r,&g,&b,&a)) return false;
            if (a) cell.rows[y]|=1u<<(width-x-1);
        }
        return true;
    }
    bool initialize() {
        Runtime runtime;
        if (!runtime.ready) return false;
        auto pixel=openMemory(AmberPixel,sizeof AmberPixel,8,true);
        auto icons=openMemory(AmberSymbols,sizeof AmberSymbols,12,true);
        if (!pixel || !icons) return false;
        for (unsigned i=0;i<latin.size();++i)
            if (!read(latin[i],pixel.get(),32+i,5,8)) return false;
        for (unsigned i=0;i<extra.size();++i) {
            auto s=symbols[i];
            if (!read(extra[i],icons.get(),s.code,s.width,s.height)) return false;
        }
        return true;
    }
    bool ready=initialize();
};

static const Grid& grid() {
    static const Grid instance;
    return instance;
}
const Cell& cell(char32_t code) {
    const auto& g=grid();
    if (code>=32 && code<=126) return g.latin[code-32];
    auto symbol=lookup(code);
    return symbol ? g.extra[symbol-symbols] : g.latin['?'-32];
}

struct Span { int x,y,width; Color ink; Uint8 alpha; };
struct Cluster { std::size_t first,last; Rect rect; };
struct LayoutData {
    Size size{};
    int baseline=0;
    Point end{};
    std::vector<Span> spans;
    std::vector<Cluster> clusters;
};

// SDL treats an embedded zero as end-of-string. Normalize it and unsupported
// scalars while retaining source byte boundaries for carets and truncation.
struct Source {
    std::string text;
    std::vector<std::size_t> offsets;
    Source(TTF_Font* f,std::string_view src) {
        auto rest=src;
        while (!rest.empty()) {
            auto before=rest;
            auto c=decode(rest);
            auto first=src.size()-before.size();
            if (selector(c)) continue;
            if (c=='\r') {
                if (!rest.empty() && rest.front()=='\n') rest.remove_prefix(1);
                text+='\n';
            } else if (c=='\n') text+='\n';
            else if (!c || c==0xfffd || !TTF_FontHasGlyph(f,c)) text+='?';
            else text.append(before.data(),before.size()-rest.size());
            offsets.resize(text.size(),first);
        }
        offsets.push_back(src.size());
    }
};

static std::size_t fitLine(TTF_Font* f,std::string_view s,int width) {
    if (s.empty() || width<=0) return 0;
    std::size_t count=0;
    if (!TTF_MeasureString(f,s.data(),s.size(),width,nullptr,&count)) return 0;
    count=std::min(count,s.size());
    while (count && count<s.size() && (s[count]&0xc0)==0x80) --count;
    return count;
}
} // namespace font::detail

namespace font {
bool warmup() { return detail::grid().ready; }

Result<Font> Font::load(const void* src, std::size_t n,int pixels,bool grid,bool copy,const Font* fallback) {
    if (!src || n<12 || n>INT32_MAX) return Error::InvalidFormat;
    if (pixels<=0 || pixels>1024) return Error::InvalidDimensions;
    auto data=std::make_shared<detail::FaceData>();
    if (!data->runtime.ready) return Error::FontUnavailable;
    if (copy) {
        auto begin=static_cast<const unsigned char*>(src);
        data->bytes.assign(begin,begin+n);
        src=data->bytes.data();
    }
    data->face=detail::openMemory(src,n,pixels,grid);
    if (!data->face) return Error::InvalidFormat;
    if (fallback) {
        data->fallback=fallback->data_;
        if (!data->fallback || !TTF_AddFallbackFont(data->face.get(),data->fallback->face.get()))
            return Error::FontUnavailable;
    }
    return Font{std::move(data)};
}
Result<Font> Font::open(Face name,int pixels,const Font* fallback) {
    using namespace detail;
    if (!fallback && name!=Face::Symbols) {
        auto icons=open(Face::Symbols,pixels);
        if (!icons) return icons.error();
        return open(name,pixels,&icons.value());
    }
    auto from=[&](const auto& bytes,bool grid=false) {
        return load(bytes,sizeof bytes,pixels,grid,false,fallback);
    };
    switch (name) {
        case Face::Pixel: return from(AmberPixel,true);
        case Face::Symbols: return from(AmberSymbols,true);
        case Face::Terminal: return from(AmberTerminal,true);
        case Face::Next400: return from(Next400);
        case Face::Next450: return from(Next450);
        case Face::Next650: return from(Next650);
        case Face::Mono520: return from(Mono520);
        case Face::Mono700: return from(Mono700);
    }
    return Error::FontUnavailable;
}
Result<Font> Font::fromBytes(const void* p,std::size_t n,int pixels,const Font* fallback) {
    if (fallback) return load(p,n,pixels,false,true,fallback);
    auto symbols=open(Face::Symbols,pixels);
    if (!symbols) return symbols.error();
    return load(p,n,pixels,false,true,&symbols.value());
}
Metrics Font::metrics() const {
    auto f=data_->face.get();
    return {TTF_GetFontAscent(f),TTF_GetFontDescent(f),TTF_GetFontHeight(f),
            TTF_GetFontLineSkip(f),TTF_FontIsFixedWidth(f)};
}
bool Font::contains(char32_t c) const { return TTF_FontHasGlyph(data_->face.get(),c); }
std::string_view Font::fit(std::string_view text,int width) const {
    auto line=text.substr(0,text.find_first_of("\r\n"));
    if (line.empty() || width<=0 || line.size()>INT32_MAX) return {};
    auto f=data_->face.get();
    detail::Source src(f,line);
    return line.substr(0,src.offsets[detail::fitLine(f,src.text,width)]);
}
} // namespace font

namespace {
using namespace font::detail;
struct Row {
    std::size_t start,length;
    bool dots=false;
    int width=0;
};
bool lineBreaks(TTF_Font* f,const std::string& text,TextWrap wrap,int width,std::vector<Row>& rows) {
    if (text.empty()) return true;
    if (wrap==TextWrap::Word && width!=INT32_MAX) {
        Text t{TTF_CreateText(nullptr,f,text.data(),text.size()),TTF_DestroyText};
        if (!t || !TTF_SetTextWrapWidth(t.get(),width) || !TTF_UpdateText(t.get())) return false;
        for (int i=0;i<t->num_lines;++i) {
            TTF_SubString line{};
            if (!TTF_GetTextSubStringForLine(t.get(),i,&line) || line.offset<0 ||
                line.length<0 || std::size_t(line.offset)+line.length>text.size()) return false;
            Row r{std::size_t(line.offset),std::size_t(line.length)};
            while (r.length && (text[r.start+r.length-1]=='\n' || text[r.start+r.length-1]==' ')) --r.length;
            rows.push_back(r);
        }
        return true;
    }
    std::size_t pos=0;
    for (;;) {
        auto end=text.find('\n',pos);
        auto part=std::string_view(text).substr(pos,end-pos);
        do {
            std::size_t n=part.size();
            if (wrap==TextWrap::Character && width!=INT32_MAX && n) {
                n=fitLine(f,part,width);
                if (!n) {
                    auto rest=part;
                    font::decode(rest);
                    n=part.size()-rest.size();
                }
            }
            rows.push_back({pos,n});
            pos+=n;
            part.remove_prefix(n);
        } while (!part.empty());
        if (end==std::string::npos) return true;
        pos=end+1;
    }
}
bool addLine(LayoutData& out, TTF_Font* f, const Source& source, Row row,
             int x,int y,Color ink,bool quantize) {
    auto text=source.text.substr(row.start,row.length);
    if (row.dots) text+="...";
    out.end={x,y};
    if (text.empty()) return true;
    Text t{TTF_CreateText(nullptr,f,text.data(),text.size()),TTF_DestroyText};
    int width,height;
    if (!t || !TTF_GetTextSize(t.get(),&width,&height)) return false;
    if (width<=0) return true;
    if (height<=0 || std::int64_t(width)*height>16777216) return false;
    Image image{TTF_RenderText_Blended(f,text.data(),text.size(),white),SDL_DestroySurface};
    if (!image) return false;
    for (int i=0;i<int(row.length);) {
        TTF_SubString sub{};
        if (!TTF_GetTextSubString(t.get(),i,&sub) || sub.offset<0 || sub.length<=0 ||
            sub.offset>int(text.size())-sub.length || sub.offset+sub.length<=i) return false;
        // An ink bearing is not a leading space. The run starts at its pen.
        if (!i) { sub.rect.w+=sub.rect.x; sub.rect.x=0; }
        i=sub.offset+sub.length;
        out.clusters.push_back({source.offsets[row.start+sub.offset],
            source.offsets[row.start+std::min(row.length,std::size_t(i))],
            {x+sub.rect.x,y+sub.rect.y,sub.rect.w,sub.rect.h}});
    }
    out.end={x+width,y};
    // Store same-alpha spans once, independent of palette and destination.
    for (int r=0;r<image->h;++r) {
        int start=0,previous=0;
        for (int col=0;col<=image->w;++col) {
            Uint8 red,green,blue,alpha=0;
            if (col<image->w && !SDL_ReadSurfacePixel(image.get(),col,r,&red,&green,&blue,&alpha)) return false;
            if (quantize) alpha=Uint8(((alpha+8)/17)*17);
            if (alpha!=previous) {
                if (previous) out.spans.push_back({x+start,y+r,col-start,ink,Uint8(previous)});
                previous=alpha;
                start=col;
            }
        }
    }
    return true;
}
} // namespace

Result<TextLayout> TextLayout::prepare(std::string_view text,const TextStyle& style,Size box) {
    return build(text,style,box,true);
}
Size TextLayout::measure(std::string_view text,const TextStyle& style,Size box) {
    auto result=build(text,style,box,false);
    return result ? result.value().size() : Size{};
}
Result<TextLayout> TextLayout::build(std::string_view text,const TextStyle& style,Size box,bool raster) {
    if (!style.font || !style.font->data_) return Error::FontUnavailable;
    if (box.width<0 || box.height<0 || text.size()>INT32_MAX) return Error::InvalidDimensions;
    auto data=std::make_shared<font::detail::LayoutData>();
    auto metrics=style.font->metrics();
    data->baseline=metrics.ascent;
    if (text.empty() || box.empty()) return TextLayout{data};
    auto f=style.font->data_->face.get();
    font::detail::Source source(f,text);
    std::vector<Row> rows;
    if (!lineBreaks(f,source.text,style.wrap,box.width,rows)) return Error::LayoutFailed;
    const int pitch=std::max(1,metrics.lineSkip+style.lineSpacing.value());
    std::size_t count=std::min(rows.size(),std::size_t(1+(box.height-1)/pitch));
    if (style.overflow==TextOverflow::Ellipsis && count>1 &&
        std::int64_t(count-1)*pitch+metrics.height>box.height) --count;
    for (std::size_t i=0;i<count;++i) {
        auto& r=rows[i];
        auto body=std::string_view(source.text).substr(r.start,r.length);
        if (!body.empty() && !TTF_GetStringSize(f,body.data(),body.size(),&r.width,nullptr))
            return Error::LayoutFailed;
        if (style.overflow==TextOverflow::Ellipsis &&
            (r.width>box.width || (i+1==count && count<rows.size()))) {
            int dots=0;
            if (!TTF_GetStringSize(f,"...",3,&dots,nullptr)) return Error::LayoutFailed;
            r.dots=dots<=box.width;
            r.length=font::detail::fitLine(f,body,box.width-dots);
            auto clipped=std::string(body.substr(0,r.length))+"...";
            if (!TTF_GetStringSize(f,clipped.c_str(),clipped.size(),&r.width,nullptr)) return Error::LayoutFailed;
            if (!r.dots) r.width=0;
        }
        data->size.width=std::min(box.width,std::max(data->size.width,r.width));
    }
    if (count) data->size.height=int(std::min<std::int64_t>(box.height,
        std::int64_t(count-1)*pitch+metrics.height));
    if (!raster) return TextLayout{std::move(data)};
    for (std::size_t i=0;i<count;++i) {
        int spare=data->size.width-rows[i].width;
        int x=style.horizontal==HorizontalAlign::Left ? 0 :
              style.horizontal==HorizontalAlign::Right ? spare : int(detail::halfFloor(spare));
        if (!addLine(*data,f,source,rows[i],x,int(i*pitch),style.color,style.sixteenTones))
            return Error::LayoutFailed;
    }
    return TextLayout{std::move(data)};
}

Result<TextLayout> TextLayout::compose(const TextRun* runs,std::size_t count) {
    if (!runs && count) return Error::IncompleteData;
    auto d=std::make_shared<font::detail::LayoutData>();
    for (std::size_t i=0;i<count;++i) {
        if (!runs[i].font.data_) return Error::FontUnavailable;
        if (runs[i].text.find_first_of("\r\n")!=std::string_view::npos) return Error::InvalidFormat;
        d->baseline=std::max(d->baseline,runs[i].font.metrics().ascent);
    }
    std::size_t offset=0;
    for (std::size_t i=0;i<count;++i) {
        TextStyle style;
        style.font=&runs[i].font;
        style.color=runs[i].color;
        auto run=prepare(runs[i].text,style);
        if (!run) return run.error();
        auto& part=*run.value().data_;
        int x=d->size.width,y=d->baseline-part.baseline;
        if (part.size.width>INT32_MAX-x || runs[i].text.size()>SIZE_MAX-offset) return Error::InvalidDimensions;
        for (auto span:part.spans) {
            span.x+=x; span.y+=y;
            d->spans.push_back(span);
        }
        for (auto cluster:part.clusters) {
            cluster.first+=offset; cluster.last+=offset;
            cluster.rect=cluster.rect.movedBy(x,y);
            d->clusters.push_back(cluster);
        }
        d->size.width+=part.size.width;
        d->size.height=std::max(d->size.height,y+part.size.height);
        d->end={d->size.width,y};
        offset+=runs[i].text.size();
    }
    return TextLayout{std::move(d)};
}

Size TextLayout::size() const { return data_->size; }
int TextLayout::baseline() const { return data_->baseline; }
Point TextLayout::caret(std::size_t offset) const {
    for (const auto& c:data_->clusters) if (offset<c.last) return c.rect.origin();
    return data_->end;
}
std::size_t TextLayout::hitTest(Point p) const {
    // Mixed faces share one baseline, even where the tops differ.
    std::size_t result=0;
    for (const auto& c:data_->clusters) {
        if ((p.y<c.rect.y && c.rect.x==0) ||
            (p.y<c.rect.y+c.rect.height && p.x<c.rect.x+(c.rect.width+1)/2))
            return c.first;
        result=c.last;
    }
    return result;
}
void TextLayout::paint(Surface& surface,Point at,const Color* ink,Opacity opacity) const {
    auto view=surface.region({at.x,at.y,size().width,size().height});
    Rect batch{};
    for (auto& span:data_->spans)
        view.fill(span.x,span.y,span.width,1,ink ? *ink : span.ink,opacity.value()*span.alpha/255.,&batch);
    view.record(batch);
}
void TextLayout::draw(Surface& surface,Point at,Opacity opacity) const { paint(surface,at,nullptr,opacity); }
void TextLayout::draw(Surface& surface,Point at,Color ink,Opacity opacity) const { paint(surface,at,&ink,opacity); }
} // namespace amber8
