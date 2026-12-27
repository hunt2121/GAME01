#include "gfx.h"
#include "../platform/platform.h"
#include <SDL3/SDL.h>

#define R static_cast<SDL_Renderer*>(r_)
#define T(t) static_cast<SDL_Texture*>((t).p)

static SDL_BlendMode mode(Blend b) {
    switch (b) {
        case Blend::Add: return SDL_BLENDMODE_ADD_PREMULTIPLIED;
        case Blend::Mul: return SDL_BLENDMODE_MOD;
        case Blend::None: return SDL_BLENDMODE_NONE;
        default: return SDL_BLENDMODE_BLEND_PREMULTIPLIED;
    }
}
static Tex wrap(SDL_Texture* t, bool smooth) {
    if (!t) { plat::log(std::string("текстура: ") + SDL_GetError()); return {}; }
    SDL_SetTextureScaleMode(t, smooth ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
    return {t, t->w, t->h};
}
Tex Gfx::load(const std::string& asset, bool smooth) {
    SDL_Surface* s = SDL_LoadPNG(plat::assetPath(asset).c_str());
    if (!s) { plat::log("нема ресурсу " + asset + ": " + SDL_GetError()); return {}; }
    SDL_Surface* c = SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(s);
    SDL_PremultiplySurfaceAlpha(c, false);
    SDL_Texture* t = SDL_CreateTextureFromSurface(R, c);
    SDL_DestroySurface(c);
    return wrap(t, smooth);
}
Tex Gfx::dynamic(int w, int h) {
    Tex t = wrap(SDL_CreateTexture(R, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h), true);
    std::vector<uint8_t> z(size_t(w) * h * 4, 0);
    upload(t, 0, 0, w, h, z.data());
    return t;
}
void Gfx::upload(Tex t, int x, int y, int w, int h, const uint8_t* p) { SDL_Rect r{x, y, w, h}; SDL_UpdateTexture(T(t), &r, p, w * 4); }
Tex Gfx::target(int w, int h, bool smooth) { return wrap(SDL_CreateTexture(R, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, w, h), smooth); }
void Gfx::free(Tex& t) { if (t.p) SDL_DestroyTexture(T(t)); t = {}; }
void Gfx::to(Tex t) { SDL_SetRenderTarget(R, T(t)); }
void Gfx::clear(Col c) { SDL_SetRenderDrawColorFloat(R, c.r, c.g, c.b, c.a); SDL_RenderClear(R); }
void Gfx::draw(Tex t, Rf s, Rf d, Col c, Blend b) {
    if (!t.p) return;
    ++drawCalls;
    SDL_SetTextureBlendMode(T(t), mode(b));
    SDL_SetTextureColorModFloat(T(t), c.r * c.a, c.g * c.a, c.b * c.a);
    SDL_SetTextureAlphaModFloat(T(t), c.a);
    SDL_FRect sr{s.x, s.y, s.w, s.h}, dr{d.x, d.y, d.w, d.h};
    SDL_RenderTexture(R, T(t), &sr, &dr);
}
void Gfx::fill(Rf r, Col c, Blend b) {
    ++drawCalls;
    SDL_SetRenderDrawBlendMode(R, mode(b));
    SDL_SetRenderDrawColorFloat(R, c.r * c.a, c.g * c.a, c.b * c.a, c.a);
    SDL_FRect f{r.x, r.y, r.w, r.h};
    SDL_RenderFillRect(R, &f);
}
void Gfx::boost(Rf r, Col k) {
    ++drawCalls;
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_MUL);   // результат = колір * k + колір * (1 - 0)
    SDL_SetRenderDrawColorFloat(R, k.r, k.g, k.b, 0);
    SDL_FRect f{r.x, r.y, r.w, r.h};
    SDL_RenderFillRect(R, &f);
}
void Gfx::blob(Tex t, Rf s, float rad, Vec2 uv, Col c) {
    if (!t.p) return;
    ++drawCalls;
    constexpr int N = 12;  // точок на кут
    SDL_Vertex v[4 * (N + 1) + 1];
    int idx[4 * (N + 1) * 3], n = 0, k = 0;
    SDL_FColor col{c.r * c.a, c.g * c.a, c.b * c.a, c.a};
    auto put = [&](float x, float y) { v[n++] = {{x, y}, col, {x * uv.x, y * uv.y}}; };
    put(s.x + s.w / 2, s.y + s.h / 2);
    const Vec2 cn[4] = {{s.x + s.w - rad, s.y + s.h - rad}, {s.x + rad, s.y + s.h - rad}, {s.x + rad, s.y + rad}, {s.x + s.w - rad, s.y + rad}};
    for (int q = 0; q < 4; ++q)
        for (int i = 0; i <= N; ++i) { float a = (q + float(i) / N) * 1.5707963f; put(cn[q].x + std::cos(a) * rad, cn[q].y + std::sin(a) * rad); }
    for (int i = 1; i < n; ++i) { idx[k++] = 0; idx[k++] = i; idx[k++] = i + 1 < n ? i + 1 : 1; }
    SDL_SetTextureBlendMode(T(t), SDL_BLENDMODE_BLEND_PREMULTIPLIED);
    SDL_SetTextureColorModFloat(T(t), 1, 1, 1);
    SDL_SetTextureAlphaModFloat(T(t), 1);
    SDL_RenderGeometry(R, T(t), v, n, idx, k);
}
void Gfx::size(int& w, int& h) { SDL_GetCurrentRenderOutputSize(R, &w, &h); }
bool Gfx::readPixels(std::vector<uint8_t>& o, int& w, int& h) {
    SDL_Surface* s = SDL_RenderReadPixels(R, nullptr);
    if (!s) return false;
    SDL_Surface* c = SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGBA32);
    w = c->w; h = c->h; o.resize(size_t(w) * h * 4);
    for (int y = 0; y < h; ++y) SDL_memcpy(&o[size_t(y) * w * 4], static_cast<uint8_t*>(c->pixels) + size_t(y) * c->pitch, size_t(w) * 4);
    SDL_DestroySurface(c); SDL_DestroySurface(s);
    return true;
}
