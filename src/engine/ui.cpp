#include "ui.h"
#include "../platform/platform.h"
#include <cstring>
#define NANOSVG_IMPLEMENTATION
#include "../../third_party/nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "../../third_party/nanosvgrast.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "../../third_party/stb_truetype.h"

static constexpr int SIZE = 2048;
static int next(const char*& p) {  // UTF-8
    unsigned char c = *p++;
    int n = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3, v = n == 0 ? c : c & (0x3F >> n);
    while (n-- && *p) v = (v << 6) | (*p++ & 0x3F);
    return v;
}
bool Ui::init(Gfx& g) {
    g_ = &g;
    const char* fn[4] = {"fonts/ui-latin-500.ttf", "fonts/ui-cyrillic-500.ttf", "fonts/ui-latin-700.ttf", "fonts/ui-cyrillic-700.ttf"};
    for (int i = 0; i < 4; ++i) {
        std::string d = plat::readText(plat::assetPath(fn[i]));
        if (d.empty()) { plat::log(std::string("нема шрифту ") + fn[i]); return false; }
        faces_[i].data.assign(d.begin(), d.end());
        auto* f = new stbtt_fontinfo;
        if (!stbtt_InitFont(f, faces_[i].data.data(), 0)) return false;
        faces_[i].info = f;
    }
    return true;
}
void Ui::setScale(float s) {
    if (atlas_ && !full_ && std::abs(s - s_) < 1e-4f) return;
    full_ = false;
    s_ = s;
    g_->free(atlas_);
    atlas_ = g_->dynamic(SIZE, SIZE);
    cache_.clear(); glyphs_.clear();
    px_ = py_ = 1; row_ = 0;
}
Ui::Slot Ui::add(int w, int h, const std::vector<uint8_t>& p, float ox, float oy) {
    if (px_ + w + 1 > SIZE) { px_ = 1; py_ += row_ + 1; row_ = 0; }
    if (py_ + h + 1 > SIZE) { full_ = true; return {}; }
    g_->upload(atlas_, px_, py_, w, h, p.data());
    Slot s{short(px_), short(py_), short(w), short(h), ox, oy};
    px_ += w + 1; row_ = std::max(row_, h);
    return s;
}
void Ui::put(const Slot& s, float x, float y, Col c) {
    if (s.w) g_->draw(atlas_, {float(s.x), float(s.y), float(s.w), float(s.h)}, {std::round(x + s.ox), std::round(y + s.oy), float(s.w), float(s.h)}, c);
}
// ---- форми. 0 круг, 1 кільце, 2 світлий край диска (яскравий угорі), 3 заливка для панелей, 4 контур для панелей
const Ui::Slot& Ui::shape(int kind, float r, float w) {
    std::string key = "#" + std::to_string(kind) + "_" + std::to_string(int(std::lround(r * 8))) + "_" + std::to_string(int(std::lround(w * 8)));
    auto it = cache_.find(key);
    if (it != cache_.end()) return it->second;
    bool nineS = kind >= 3;
    int n = nineS ? 2 * int(std::ceil(r)) + 4 : 2 * int(std::ceil(r)) + 4;
    std::vector<uint8_t> p(size_t(n) * n * 4);
    float c = n / 2.f, half = nineS ? n / 2.f : 0;
    for (int y = 0; y < n; ++y)
        for (int x = 0; x < n; ++x) {
            float dx = x + .5f - c, dy = y + .5f - c, d;
            if (nineS) {
                float qx = std::abs(dx) - (half - r), qy = std::abs(dy) - (half - r);
                d = std::hypot(std::max(qx, 0.f), std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f) - r;
            } else d = std::hypot(dx, dy) - r;
            float a = clamp01(.5f - d);
            if (kind == 1 || kind == 2 || kind == 4) a *= clamp01(d + w + .5f);
            if (kind == 2) { float t = clamp01((dy + r) / (2 * r)); a *= t < .5f ? mix(.34f, .08f, t * 2) : mix(.08f, .02f, t * 2 - 1); }
            std::memset(&p[(size_t(y) * n + x) * 4], int(std::lround(a * 255)), 4);
        }
    return cache_[key] = add(n, n, p, -c, -c);
}
void Ui::nine(const Slot& s, Rf r, float rad, Col c) {
    float k = s_, x = std::round(r.x * k), y = std::round(r.y * k), X = std::round((r.x + r.w) * k), Y = std::round((r.y + r.h) * k);
    float e = std::ceil(rad) + 1;
    if (X - x < 2 * e) e = std::floor((X - x) / 2);
    if (Y - y < 2 * e) e = std::min(e, std::floor((Y - y) / 2));
    float sx[4] = {float(s.x), s.x + e, s.x + s.w - e, float(s.x + s.w)}, sy[4] = {float(s.y), s.y + e, s.y + s.h - e, float(s.y + s.h)};
    float dx[4] = {x, x + e, X - e, X}, dy[4] = {y, y + e, Y - e, Y};
    for (int j = 0; j < 3; ++j)
        for (int i = 0; i < 3; ++i) {
            Rf a{sx[i], sy[j], sx[i + 1] - sx[i], sy[j + 1] - sy[j]}, b{dx[i], dy[j], dx[i + 1] - dx[i], dy[j + 1] - dy[j]};
            if (b.w <= 0 || b.h <= 0) continue;
            if (i == 1) a = {s.x + s.w / 2.f, a.y, .01f, a.h};       // середина розтягується з одного стовпчика
            if (j == 1) { a.y = s.y + s.h / 2.f; a.h = .01f; }
            g_->draw(atlas_, a, b, c);
        }
}
void Ui::round(Rf r, float rad, Col c) { rad = std::min({rad, r.w / 2, r.h / 2}); nine(shape(3, rad * s_, 0), r, rad * s_, c); }
void Ui::frame(Rf r, float rad, float w, Col c) { nine(shape(4, rad * s_, w * s_), r, rad * s_, c); }
void Ui::circle(Vec2 c, float r, Col col) { put(shape(0, r * s_, 0), c.x * s_, c.y * s_, col); }
void Ui::ring(Vec2 c, float r, float w, Col col) { put(shape(1, r * s_, w * s_), c.x * s_, c.y * s_, col); }
void Ui::rect(Rf r, Col c) {
    float x = std::round(r.x * s_), y = std::round(r.y * s_);
    g_->fill({x, y, std::max(1.f, std::round((r.x + r.w) * s_) - x), std::max(1.f, std::round((r.y + r.h) * s_) - y)}, c);
}
void Ui::disc(Vec2 c, float r, float dark, float press) {
    circle(c, r, pal::ink.alpha(std::min(1.f, dark + .2f * press)));
    put(shape(2, r * s_, 1.1f * s_), c.x * s_, c.y * s_, pal::bone);
    if (press > 0) circle(c, r, pal::bone.alpha(.10f * press));
}
void Ui::panel(Rf r, float rad, float dark, bool gold) {
    round(r, rad, pal::ink.alpha(dark));
    if (!gold) return;
    // золотава лінія згори: одна смужка з рівним переходом, розтягнута на ширину панелі
    float x0 = std::round((r.x + rad * .6f) * s_), x1 = std::round((r.x + r.w - rad * .6f) * s_), y = std::round(r.y * s_), h = std::max(1.f, std::round(1.1f * s_));
    const Slot& g = strip();
    g_->draw(atlas_, {g.x + .5f, g.y + g.h / 2.f, g.w - 1.f, .01f}, {x0, y, x1 - x0, h}, pal::gold.alpha(.62f));
}
const Ui::Slot& Ui::strip() {
    auto it = cache_.find("#strip");
    if (it != cache_.end()) return it->second;
    const int n = 512, h = 3; std::vector<uint8_t> p(size_t(n) * h * 4);
    for (int x = 0; x < n; ++x) {
        float t = clamp01(std::min(x + .5f, n - x - .5f) / (n * .32f)), a = t * t * (3 - 2 * t);
        for (int y = 0; y < h; ++y) std::memset(&p[(size_t(y) * n + x) * 4], int(std::lround(a * 255)), 4);
    }
    return cache_["#strip"] = add(n, h, p, 0, 0);
}
// ---- SVG
const Ui::Slot& Ui::svg(const std::string& name, float k, bool blurred, int turn) {
    std::string key = name + "@" + std::to_string(int(std::lround(k * s_ * 200))) + (blurred ? "b" : "") + char('0' + turn);
    auto it = cache_.find(key);
    if (it != cache_.end()) return it->second;
    std::string d = plat::readText(plat::assetPath("icons/" + name + ".svg"));
    NSVGimage* im = d.empty() ? nullptr : nsvgParse(d.data(), "px", 96);
    if (!im) { plat::log("нема іконки " + name); return cache_[key] = {}; }
    int pad = blurred ? int(std::ceil(3 * s_)) : 1, n = int(std::ceil(im->width * k * s_)) + 2 * pad;
    std::vector<uint8_t> p(size_t(n) * n * 4);
    NSVGrasterizer* r = nsvgCreateRasterizer();
    nsvgRasterize(r, im, float(pad), float(pad), k * s_, p.data(), n, n, n * 4);
    nsvgDeleteRasterizer(r);
    for (size_t i = 0; i < p.size(); i += 4) for (int c = 0; c < 3; ++c) p[i + c] = uint8_t(p[i + c] * p[i + 3] / 255);
    for (int q = 0; q < turn; ++q) {
        std::vector<uint8_t> o(p.size());
        for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) std::memcpy(&o[(size_t(x) * n + (n - 1 - y)) * 4], &p[(size_t(y) * n + x) * 4], 4);
        p.swap(o);
    }
    if (blurred) {  // м'яка тінь: прозорість, розмита тричі
        std::vector<float> a(size_t(n) * n), b(a.size());
        for (size_t i = 0; i < a.size(); ++i) a[i] = p[i * 4 + 3] / 255.f;
        int rad = std::max(1, int(std::lround(.9f * s_)));
        for (int pass = 0; pass < 4; ++pass) {
            bool hor = pass % 2 == 0;
            for (int y = 0; y < n; ++y) {
                float sum = 0;
                auto at = [&](int i) -> float { return i < 0 || i >= n ? 0.f : hor ? a[size_t(y) * n + i] : a[size_t(i) * n + y]; };
                for (int i = -rad; i <= rad; ++i) sum += at(i);
                for (int i = 0; i < n; ++i) { (hor ? b[size_t(y) * n + i] : b[size_t(i) * n + y]) = sum / (2 * rad + 1); sum += at(i + rad + 1) - at(i - rad); }
            }
            a.swap(b);
        }
        for (size_t i = 0; i < a.size(); ++i) std::memset(&p[i * 4], int(std::lround(clamp01(a[i]) * 255)), 4);
    }
    nsvgDelete(im);
    return cache_[key] = add(n, n, p, -n / 2.f, -n / 2.f);
}
void Ui::icon(const std::string& name, Vec2 c, float k, Col tint, bool shadow, int turn) {
    if (shadow) put(svg(name, k, true, turn), c.x * s_, (c.y + 2) * s_, hex(0x07060b, .7f));
    put(svg(name, k, false, turn), c.x * s_, c.y * s_, tint);
}
void Ui::picture(const std::string& name, Rf r) {
    int w = int(std::lround(r.w * s_)), h = int(std::lround(r.h * s_)); if (w < 1 || h < 1) return;
    Tex& t = pics_[name];
    if (!t || t.w != w || t.h != h) {
        g_->free(t);
        std::string d = plat::readText(plat::assetPath("pictures/" + name + ".svg"));
        NSVGimage* im = d.empty() ? nullptr : nsvgParse(d.data(), "px", 96);
        if (!im) { plat::log("нема малюнка " + name); return; }
        std::vector<uint8_t> p(size_t(w) * h * 4); NSVGrasterizer* q = nsvgCreateRasterizer();
        nsvgRasterize(q, im, 0, 0, float(w) / im->width, p.data(), w, h, w * 4);
        nsvgDeleteRasterizer(q); nsvgDelete(im);
        for (size_t i = 0; i < p.size(); i += 4) for (int c = 0; c < 3; ++c) p[i + c] = uint8_t(p[i + c] * p[i + 3] / 255);
        t = g_->dynamic(w, h); g_->upload(t, 0, 0, w, h, p.data());
    }
    g_->draw(t, {0, 0, float(w), float(h)}, {std::round(r.x * s_), std::round(r.y * s_), float(w), float(h)});
}
void Ui::dropPictures() { for (auto& p : pics_) g_->free(p.second); pics_.clear(); }
// ---- шрифт
const Ui::Slot& Ui::glyph(int face, int cp, int px10, int ol) {
    uint64_t key = uint64_t(cp) | uint64_t(face) << 24 | uint64_t(px10) << 28 | uint64_t(ol) << 48;
    auto it = glyphs_.find(key);
    if (it != glyphs_.end()) return it->second;
    auto* f = static_cast<stbtt_fontinfo*>(faces_[face].info);
    float sc = stbtt_ScaleForMappingEmToPixels(f, px10 / 10.f);
    int x0, y0, x1, y1;
    stbtt_GetCodepointBitmapBox(f, cp, sc, sc, &x0, &y0, &x1, &y1);
    int w = x1 - x0, h = y1 - y0;
    if (w <= 0 || h <= 0) return glyphs_[key] = {};
    std::vector<uint8_t> m(size_t(w) * h);
    stbtt_MakeCodepointBitmap(f, m.data(), w, h, w, sc, sc, cp);
    float rad = ol / 10.f;
    int e = int(std::ceil(rad)), W = w + 2 * e, H = h + 2 * e;
    std::vector<uint8_t> p(size_t(W) * H * 4);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            float a = 0;
            for (int j = -e; j <= e; ++j)
                for (int i = -e; i <= e; ++i) {
                    int gx = x - e + i, gy = y - e + j;
                    if (gx < 0 || gy < 0 || gx >= w || gy >= h) continue;
                    float k = e ? clamp01(rad + .5f - std::hypot(float(i), float(j))) : 1.f;
                    a = std::max(a, k * m[size_t(gy) * w + gx]);
                }
            std::memset(&p[(size_t(y) * W + x) * 4], int(std::lround(a)), 4);
        }
    return glyphs_[key] = add(W, H, p, float(x0 - e), float(y0 - e));
}
static int faceOf(int cp, bool bold) { return (cp >= 0x400 && cp < 0x500 ? 1 : 0) + (bold ? 2 : 0); }
float Ui::width(const std::string& t, float size, bool bold) {
    float x = 0; int prev = 0, pf = -1;
    for (const char* p = t.c_str(); *p;) {
        int cp = next(p), fi = faceOf(cp, bold), adv, l;
        auto* f = static_cast<stbtt_fontinfo*>(faces_[fi].info);
        float sc = stbtt_ScaleForMappingEmToPixels(f, size);
        if (prev && pf == fi) x += stbtt_GetCodepointKernAdvance(f, prev, cp) * sc;
        stbtt_GetCodepointHMetrics(f, cp, &adv, &l);
        x += adv * sc; prev = cp; pf = fi;
    }
    return x;
}
void Ui::text(const std::string& t, Vec2 b, float size, Col c, Al al, bool bold, bool shadow, float outline, Col edge) {
    float x0 = b.x - (al == Al::Left ? 0 : width(t, size, bold) * (al == Al::Center ? .5f : 1.f));
    int px10 = int(std::lround(size * s_ * 10));
    auto run = [&](Vec2 off, Col col, int ol) {
        float x = (x0 + off.x) * s_, y = (b.y + off.y) * s_; int prev = 0, pf = -1;
        for (const char* p = t.c_str(); *p;) {
            int cp = next(p), fi = faceOf(cp, bold), adv, l;
            auto* f = static_cast<stbtt_fontinfo*>(faces_[fi].info);
            float sc = stbtt_ScaleForMappingEmToPixels(f, px10 / 10.f);
            if (prev && pf == fi) x += stbtt_GetCodepointKernAdvance(f, prev, cp) * sc;
            put(glyph(fi, cp, px10, ol), x, y, col);
            stbtt_GetCodepointHMetrics(f, cp, &adv, &l);
            x += adv * sc; prev = cp; pf = fi;
        }
    };
    if (shadow) { run({0, 1.6f}, hex(0x07060b, .45f * c.a), int(std::lround(.8f * s_ * 10))); }
    if (outline > 0) run({0, 0}, edge.alpha(c.a), int(std::lround(outline * s_ * 10)));
    run({0, 0}, c, 0);
}
