// SPDX-License-Identifier: AGPL-3.0-or-later
// GDI-style drawing into a memory image, with antialiased shapes and text.
#include "windows.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <memory>
#include <tuple>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../vendor/stb_truetype.h"
#pragma GCC diagnostic pop

// The fonts are part of the program, so a missing file cannot hide the text.
#define EMBED(name, file)                                                                                    \
    __asm__(".section .rodata\n.balign 16\n.global " #name "\n" #name ":\n.incbin \"" file                   \
            "\"\n.byte 0\n.previous\n");                                                                     \
    extern "C" const unsigned char name[]
EMBED(kick_font_regular, LABS_FONTS "/OpenSans-Regular.ttf");
EMBED(kick_font_semibold, LABS_FONTS "/OpenSans-Semibold.ttf");

namespace compat {
enum class Kind {
    Brush,
    Pen,
    Font
};
struct GdiObject {
    Kind kind;
    COLORREF color = 0;
    int width = 1;
    float size = 12;
    int weight = FW_NORMAL;
};
struct State {
    GdiObject *brush = nullptr, *pen = nullptr, *font = nullptr;
    COLORREF text = 0;
    int mode = MM_TEXT;
    int orgX = 0, orgY = 0, extX = 1, extY = 1, viewX = 0, viewY = 0, viewW = 1, viewH = 1;
    float penX = 0, penY = 0;
};
struct Dc {
    Image* image;
    State now;
    std::vector<State> saved;
    float minimumText = 0;
    float sx() const { return now.mode == MM_TEXT ? 1.f : float(now.viewW) / now.extX; }
    float sy() const { return now.mode == MM_TEXT ? 1.f : float(now.viewH) / now.extY; }
    float x(float v) const { return (v - now.orgX) * sx() + now.viewX; }
    float y(float v) const { return (v - now.orgY) * sy() + now.viewY; }
};
namespace {
uint32_t pixel(COLORREF c) {
    return 0xff000000u | uint32_t(GetRValue(c)) << 16 | uint32_t(GetGValue(c)) << 8 | GetBValue(c);
}
void blend(uint32_t& to, uint32_t color, float coverage) {
    if (coverage <= 0)
        return;
    if (coverage >= 1) {
        to = color;
        return;
    }
    const uint32_t a = uint32_t(coverage * 256), b = 256 - a;
    to = 0xff000000u | (((to & 0xff00ff) * b + (color & 0xff00ff) * a) >> 8 & 0xff00ff) |
         (((to & 0xff00) * b + (color & 0xff00) * a) >> 8 & 0xff00);
}
// Fills a shape given by its signed distance, then strokes its inner edge.
template <class Distance>
void shape(Dc& dc, float l, float t, float r, float b, const GdiObject* brush, const GdiObject* pen,
           Distance distance) {
    auto& image = *dc.image;
    const int x0 = std::max(0, int(std::floor(l)) - 1), x1 = std::min(image.width, int(std::ceil(r)) + 1);
    const int y0 = std::max(0, int(std::floor(t)) - 1), y1 = std::min(image.height, int(std::ceil(b)) + 1);
    const uint32_t fill = brush ? pixel(brush->color) : 0, edge = pen ? pixel(pen->color) : 0;
    const float stroke = pen ? std::max(1.f, pen->width * std::min(dc.sx(), dc.sy())) : 0;
    for (int y = y0; y < y1; ++y) {
        auto* row = image.pixels.data() + size_t(y) * image.width;
        for (int x = x0; x < x1; ++x) {
            const float d = distance(x + .5f, y + .5f);
            const float inside = std::clamp(.5f - d, 0.f, 1.f);
            if (inside <= 0)
                continue;
            if (brush)
                blend(row[x], fill, inside);
            if (pen)
                blend(row[x], edge, inside * std::clamp(d + stroke + .5f, 0.f, 1.f));
        }
    }
}
struct Glyph {
    int x = 0, y = 0, w = 0, h = 0;
    float advance = 0;
    std::vector<unsigned char> alpha;
};
struct Face {
    stbtt_fontinfo info{};
    int ascent = 0, descent = 0, gap = 0;
    explicit Face(const unsigned char* data) {
        stbtt_InitFont(&info, data, 0);
        stbtt_GetFontVMetrics(&info, &ascent, &descent, &gap);
    }
    float scale(float size) const { return stbtt_ScaleForMappingEmToPixels(&info, size); }
};
Face& face(bool bold) {
    static Face regular(kick_font_regular), semibold(kick_font_semibold);
    return bold ? semibold : regular;
}
wchar_t drawable(const Face& f, wchar_t c) {
    if (c == '\r' || c == '\t')
        return ' ';
    if (stbtt_FindGlyphIndex(&f.info, c))
        return c;
    switch (c) {
        case L'→':
            return L'>';
        case L'＋':
            return L'+';
        case L'♭':
            return L'b';
        case L'●':
            return L'•';
        case L'−':
            return L'-';
        default:
            return c;
    }
}
// Drawing happens on one thread only.
const Glyph& glyph(bool bold, wchar_t c, int halfSize) {
    static std::map<std::tuple<bool, wchar_t, int>, Glyph> cache;
    auto [it, added] = cache.try_emplace({bold, c, halfSize});
    if (added) {
        const auto& f = face(bold);
        const float s = f.scale(halfSize * .5f);
        const int cp = drawable(f, c);
        int advance = 0, bearing = 0;
        stbtt_GetCodepointHMetrics(&f.info, cp, &advance, &bearing);
        auto& g = it->second;
        g.advance = advance * s;
        if (auto* bitmap = stbtt_GetCodepointBitmap(&f.info, s, s, cp, &g.w, &g.h, &g.x, &g.y)) {
            g.alpha.assign(bitmap, bitmap + g.w * g.h);
            stbtt_FreeBitmap(bitmap, nullptr);
        }
    }
    return it->second;
}
float textWidth(bool bold, const std::wstring& s, int half) {
    float w = 0;
    for (auto c : s)
        w += glyph(bold, c, half).advance;
    return w;
}
std::vector<std::wstring> wrap(bool bold, const std::wstring& s, int half, float width) {
    std::vector<std::wstring> lines;
    std::wstring line, word;
    const auto flush = [&] {
        if (!line.empty() && textWidth(bold, line + L" " + word, half) > width) {
            lines.push_back(line);
            line = word;
        } else if (!word.empty())
            line += (line.empty() ? L"" : L" ") + word;
        word.clear();
    };
    for (auto c : s) {
        if (c == '\n') {
            flush();
            lines.push_back(line);
            line.clear();
        } else if (c == ' ')
            flush();
        else
            word += c;
    }
    flush();
    if (!line.empty())
        lines.push_back(line);
    return lines;
}
float lineHeight(bool bold, int half) {
    const auto& f = face(bold);
    return (f.ascent - f.descent) * f.scale(half * .5f);
}
} // namespace

HDC createDc(Image& image) {
    auto* dc = new Dc;
    dc->image = &image;
    return dc;
}
void destroyDc(HDC dc) {
    delete dc;
}
void setMinimumTextSize(HDC dc, float pixels) {
    dc->minimumText = pixels;
}
} // namespace compat
using namespace compat;

HBRUSH CreateSolidBrush(COLORREF c) {
    return new GdiObject{Kind::Brush, c};
}
HPEN CreatePen(int, int width, COLORREF c) {
    return new GdiObject{Kind::Pen, c, std::max(1, width)};
}
HFONT CreateFontW(int height, int, int, int, int weight, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD,
                  DWORD, const wchar_t*) {
    return new GdiObject{Kind::Font, 0, 1, float(std::abs(height)), weight};
}
HGDIOBJ SelectObject(HDC dc, HGDIOBJ object) {
    if (!object)
        return nullptr;
    auto& slot = object->kind == Kind::Brush ? dc->now.brush
                 : object->kind == Kind::Pen ? dc->now.pen
                                             : dc->now.font;
    // GDI starts with stock objects, so restoring one must also work here.
    static GdiObject brush{Kind::Brush, RGB(255, 255, 255)}, pen{Kind::Pen, 0}, font{Kind::Font};
    auto* old = slot ? slot : object->kind == Kind::Brush ? &brush : object->kind == Kind::Pen ? &pen : &font;
    slot = object;
    return old;
}
BOOL DeleteObject(HGDIOBJ object) {
    delete object;
    return TRUE;
}
BOOL FillRect(HDC dc, const RECT* r, HBRUSH brush) {
    auto& image = *dc->image;
    const int x0 = std::max(0, int(std::lround(dc->x(r->left)))),
              y0 = std::max(0, int(std::lround(dc->y(r->top))));
    int x1 = int(std::lround(dc->x(r->right))), y1 = int(std::lround(dc->y(r->bottom)));
    // A one-unit rule must survive scaling down.
    if (r->right > r->left)
        x1 = std::max(x1, x0 + 1);
    if (r->bottom > r->top)
        y1 = std::max(y1, y0 + 1);
    x1 = std::min(x1, image.width);
    y1 = std::min(y1, image.height);
    for (int y = y0; y < y1; ++y)
        if (x1 > x0)
            std::fill_n(image.pixels.begin() + size_t(y) * image.width + x0, x1 - x0, pixel(brush->color));
    return TRUE;
}
BOOL RoundRect(HDC dc, int left, int top, int right, int bottom, int width, int height) {
    const float l = dc->x(left), t = dc->y(top), r = dc->x(right), b = dc->y(bottom);
    const float radius =
        std::min({width * .5f * dc->sx(), height * .5f * dc->sy(), (r - l) / 2, (b - t) / 2});
    const float cx = (l + r) / 2, cy = (t + b) / 2, hx = (r - l) / 2 - radius, hy = (b - t) / 2 - radius;
    shape(*dc, l, t, r, b, dc->now.brush, dc->now.pen, [=](float x, float y) {
        const float dx = std::abs(x - cx) - hx, dy = std::abs(y - cy) - hy;
        return (dx > 0 && dy > 0 ? std::sqrt(dx * dx + dy * dy) : std::max(dx, dy)) - radius;
    });
    return TRUE;
}
BOOL Ellipse(HDC dc, int left, int top, int right, int bottom) {
    const float l = dc->x(left), t = dc->y(top), r = dc->x(right), b = dc->y(bottom), cx = (l + r) / 2,
                cy = (t + b) / 2, rx = std::max(.5f, (r - l) / 2), ry = std::max(.5f, (b - t) / 2);
    shape(*dc, l, t, r, b, dc->now.brush, dc->now.pen, [=](float x, float y) {
        const float dx = (x - cx) / rx, dy = (y - cy) / ry;
        return (std::sqrt(dx * dx + dy * dy) - 1) * std::min(rx, ry);
    });
    return TRUE;
}
static void stroke(HDC dc, float x0, float y0, float x1, float y1) {
    if (!dc->now.pen)
        return;
    const float half = std::max(.5f, dc->now.pen->width * std::min(dc->sx(), dc->sy()) / 2), dx = x1 - x0,
                dy = y1 - y0, length = dx * dx + dy * dy;
    shape(*dc, std::min(x0, x1) - half, std::min(y0, y1) - half, std::max(x0, x1) + half,
          std::max(y0, y1) + half, nullptr, dc->now.pen, [=](float x, float y) {
              const float at =
                  length > 0 ? std::clamp(((x - x0) * dx + (y - y0) * dy) / length, 0.f, 1.f) : 0;
              return std::hypot(x - x0 - at * dx, y - y0 - at * dy) - half;
          });
}
BOOL MoveToEx(HDC dc, int x, int y, POINT*) {
    dc->now.penX = dc->x(x);
    dc->now.penY = dc->y(y);
    return TRUE;
}
BOOL LineTo(HDC dc, int x, int y) {
    const float nx = dc->x(x), ny = dc->y(y);
    stroke(dc, dc->now.penX + .5f, dc->now.penY + .5f, nx + .5f, ny + .5f);
    dc->now.penX = nx;
    dc->now.penY = ny;
    return TRUE;
}
BOOL Polyline(HDC dc, const POINT* points, int count) {
    for (int i = 1; i < count; ++i)
        stroke(dc, dc->x(points[i - 1].x) + .5f, dc->y(points[i - 1].y) + .5f, dc->x(points[i].x) + .5f,
               dc->y(points[i].y) + .5f);
    return TRUE;
}
BOOL Polygon(HDC dc, const POINT* points, int count) {
    if (count < 3)
        return FALSE;
    std::vector<std::array<float, 2>> p;
    float l = 1e9f, t = 1e9f, r = -1e9f, b = -1e9f;
    for (int i = 0; i < count; ++i) {
        p.push_back({dc->x(points[i].x), dc->y(points[i].y)});
        l = std::min(l, p.back()[0]);
        r = std::max(r, p.back()[0]);
        t = std::min(t, p.back()[1]);
        b = std::max(b, p.back()[1]);
    }
    shape(*dc, l, t, r, b, dc->now.brush, nullptr, [p](float x, float y) {
        float nearest = 1e9f;
        bool inside = false;
        for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) {
            const float ax = p[j][0], ay = p[j][1], dx = p[i][0] - ax, dy = p[i][1] - ay;
            const float length = dx * dx + dy * dy;
            const float at = length > 0 ? std::clamp(((x - ax) * dx + (y - ay) * dy) / length, 0.f, 1.f) : 0;
            nearest = std::min(nearest, std::hypot(x - ax - at * dx, y - ay - at * dy));
            if ((p[i][1] > y) != (p[j][1] > y) && x < (p[j][0] - p[i][0]) * (y - p[i][1]) / (p[j][1] - p[i][1]) + p[i][0])
                inside = !inside;
        }
        return inside ? -nearest : nearest;
    });
    return TRUE;
}
BOOL Arc(HDC dc, int left, int top, int right, int bottom, int startX, int startY, int endX, int endY) {
    const float cx = (left + right) / 2.f, cy = (top + bottom) / 2.f, rx = (right - left) / 2.f,
                ry = (bottom - top) / 2.f;
    if (rx <= 0 || ry <= 0)
        return FALSE;
    const float start = std::atan2((cy - startY) / ry, (startX - cx) / rx);
    float end = std::atan2((cy - endY) / ry, (endX - cx) / rx);
    if (end <= start)
        end += 6.2831853f;
    const int count = std::max(8, int((end - start) * 12));
    for (int i = 0; i < count; ++i) {
        const float a = start + (end - start) * i / count, b = start + (end - start) * (i + 1) / count;
        stroke(dc, dc->x(cx + rx * std::cos(a)), dc->y(cy - ry * std::sin(a)), dc->x(cx + rx * std::cos(b)),
               dc->y(cy - ry * std::sin(b)));
    }
    return TRUE;
}
COLORREF SetTextColor(HDC dc, COLORREF c) {
    return std::exchange(dc->now.text, c);
}
int SetBkMode(HDC, int mode) {
    return mode;
}
int DrawTextW(HDC dc, const wchar_t* data, int count, RECT* rect, UINT format) {
    std::wstring s = count < 0 ? std::wstring(data) : std::wstring(data, size_t(count));
    const auto* font = dc->now.font;
    if (!font || s.empty())
        return 0;
    const bool bold = font->weight >= FW_SEMIBOLD, wrapped = format & DT_WORDBREAK;
    const float l = dc->x(rect->left), t = dc->y(rect->top), w = dc->x(rect->right) - l,
                h = dc->y(rect->bottom) - t;
    const int base = std::max(8, int(std::lround(font->size * std::min(dc->sx(), dc->sy()) * 2)));
    std::vector<std::wstring> lines{s};
    int half = std::max(base, int(dc->minimumText * 2));
    // Use the most readable size that fits. The designed size is the floor.
    for (;; --half) {
        if (wrapped) {
            lines = wrap(bold, s, half, w);
            if (half <= base || lineHeight(bold, half) * lines.size() <= h)
                break;
        } else if (half <= base || (textWidth(bold, s, half) <= w && half * .5f <= h * .92f))
            break;
    }
    const float height = lineHeight(bold, half);
    if (!wrapped && (format & DT_END_ELLIPSIS) && textWidth(bold, s, half) > w) {
        while (!s.empty() && textWidth(bold, s + L"…", half) > w)
            s.pop_back();
        lines = {s + L"…"};
    }
    const auto& f = face(bold);
    const float ascent = f.ascent * f.scale(half * .5f);
    float y = (format & DT_VCENTER) && !wrapped ? t + (h - height) / 2 : t;
    auto& image = *dc->image;
    const uint32_t color = pixel(dc->now.text);
    // Text never leaves its box sideways, nor runs below a wrapped box.
    const int clipLeft = std::max(0, int(std::floor(l))),
              clipRight = std::min(image.width, int(std::ceil(l + w)) + 1);
    for (const auto& line : lines) {
        if (wrapped && y + height > t + h + height * .35f)
            break;
        const float lineWidth = textWidth(bold, line, half);
        float x = format & DT_CENTER ? l + (w - lineWidth) / 2 : format & DT_RIGHT ? l + w - lineWidth : l;
        const int baseline = int(std::lround(y + ascent));
        for (auto c : line) {
            const auto& g = glyph(bold, c, half);
            const int gx = int(std::lround(x)) + g.x, gy = baseline + g.y;
            for (int row = std::max(0, -gy); row < g.h && gy + row < image.height; ++row)
                for (int col = std::max(0, clipLeft - gx); col < g.w && gx + col < clipRight; ++col)
                    if (const auto a = g.alpha[size_t(row) * g.w + col])
                        blend(image.pixels[size_t(gy + row) * image.width + gx + col], color, a / 255.f);
            x += g.advance;
        }
        y += height;
    }
    return int(height * lines.size());
}
int SaveDC(HDC dc) {
    dc->saved.push_back(dc->now);
    return int(dc->saved.size());
}
BOOL RestoreDC(HDC dc, int id) {
    if (id < 1 || size_t(id) > dc->saved.size())
        return FALSE;
    dc->now = dc->saved[size_t(id) - 1];
    dc->saved.resize(size_t(id) - 1);
    return TRUE;
}
int SetMapMode(HDC dc, int mode) {
    return std::exchange(dc->now.mode, mode);
}
BOOL SetWindowOrgEx(HDC dc, int x, int y, POINT*) {
    dc->now.orgX = x;
    dc->now.orgY = y;
    return TRUE;
}
BOOL SetWindowExtEx(HDC dc, int w, int h, void*) {
    dc->now.extX = std::max(1, w);
    dc->now.extY = std::max(1, h);
    return TRUE;
}
BOOL SetViewportExtEx(HDC dc, int w, int h, void*) {
    dc->now.viewW = w;
    dc->now.viewH = h;
    return TRUE;
}
BOOL SetViewportOrgEx(HDC dc, int x, int y, POINT*) {
    dc->now.viewX = x;
    dc->now.viewY = y;
    return TRUE;
}
