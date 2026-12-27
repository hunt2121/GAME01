#pragma once
// Аркуш спрайтів: одна текстура й текстовий список «назва x y ширина висота ніг_x ніг_y».
#include "gfx.h"
#include <unordered_map>

struct Spr { short x = 0, y = 0, w = 0, h = 0, fx = 0, fy = 0; };
class Sheet {
public:
    bool load(Gfx& g, const std::string& base);
    int id(const std::string& name) const;       // -1, якщо нема
    const Spr& at(int i) const { return s_[size_t(i)]; }
    Tex tex;
private:
    std::vector<Spr> s_;
    std::unordered_map<std::string, int> n_;
};
