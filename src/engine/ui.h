#pragma once
// Векторний інтерфейс: SVG-іконки, шрифт і форми малюються під час запуску в точному розмірі екрана
// і складаються в одну текстуру. Усі координати й розміри тут у пунктах.
#include "gfx.h"
#include <unordered_map>

enum class Al { Left, Center, Right };

class Ui {
public:
    bool init(Gfx& g);
    void setScale(float pxPerPt);            // нова густина: усі форми перемальовуються
    float scale() const { return s_; }

    void disc(Vec2 c, float r, float darkness, float press = 0);  // темна прозора кнопка зі світлим краєм
    void panel(Rf r, float rad, float darkness, bool goldLine = true);
    void round(Rf r, float rad, Col c);                       // залитий прямокутник із круглими кутами
    void frame(Rf r, float rad, float width, Col c);          // лише контур
    void circle(Vec2 c, float r, Col col);
    void ring(Vec2 c, float r, float width, Col col);
    void rect(Rf r, Col c);
    void icon(const std::string& name, Vec2 c, float k = 1, Col tint = {}, bool shadow = false, int turn = 0); // turn: чверті оберту
    void text(const std::string& t, Vec2 base, float size, Col c, Al al = Al::Left, bool bold = false, bool shadow = false, float outline = 0, Col edge = pal::ink);
    void picture(const std::string& svg, Rf r);      // великий малюнок: мапа, портрет; живе, доки не dropPictures
    void dropPictures();
    float width(const std::string& t, float size, bool bold = false);
private:
    struct Slot { short x = 0, y = 0, w = 0, h = 0; float ox = 0, oy = 0; };
    struct Face { std::vector<uint8_t> data; void* info = nullptr; };
    const Slot& strip();
    const Slot& shape(int kind, float rpx, float wpx);
    const Slot& svg(const std::string& name, float k, bool blurred, int turn);
    const Slot& glyph(int face, int cp, int px10, int outline);
    Slot add(int w, int h, const std::vector<uint8_t>& rgba, float ox, float oy);
    void put(const Slot& s, float x, float y, Col c);
    void nine(const Slot& s, Rf r, float rad, Col c);
    Gfx* g_ = nullptr;
    float s_ = 3;
    Tex atlas_;
    int px_ = 1, py_ = 1, row_ = 0;
    bool full_ = false;
    Face faces_[4];
    std::unordered_map<std::string, Slot> cache_;
    std::unordered_map<std::string, Tex> pics_;
    std::unordered_map<uint64_t, Slot> glyphs_;
};
