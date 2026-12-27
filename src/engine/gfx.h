#pragma once
// Малювання. Усередині SDL_Renderer (на iOS це Metal), але назовні SDL не видно.
#include "types.h"

struct Tex { void* p = nullptr; int w = 0, h = 0; explicit operator bool() const { return p; } };
enum class Blend { Alpha, Add, Mul, None };

class Gfx {
public:
    void init(void* sdlRenderer) { r_ = sdlRenderer; }
    Tex load(const std::string& asset, bool smooth = false);           // PNG з ресурсів
    Tex dynamic(int w, int h);                                         // порожня, для upload; згладжена
    void upload(Tex t, int x, int y, int w, int h, const uint8_t* rgba); // rgba вже помножене на прозорість
    Tex target(int w, int h, bool smooth);
    void free(Tex& t);
    void to(Tex t);                                                    // малювати в текстуру; {} — на екран
    void clear(Col c);
    void draw(Tex t, Rf src, Rf dst, Col c = {}, Blend b = Blend::Alpha);
    void fill(Rf r, Col c, Blend b = Blend::Alpha);
    void boost(Rf r, Col k);                                           // помножити намальоване на 1 + k
    // круг або прямокутник із круглими кутами, залитий частиною текстури (для розмитого фону під кнопками)
    void blob(Tex t, Rf shape, float radius, Vec2 uvScale, Col c = {});
    void size(int& w, int& h);
    bool readPixels(std::vector<uint8_t>& rgba, int& w, int& h);
    int drawCalls = 0;
private:
    void* r_ = nullptr;
};
