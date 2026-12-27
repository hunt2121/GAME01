#include "sheet.h"
#include "../platform/platform.h"
#include <sstream>

bool Sheet::load(Gfx& g, const std::string& base) {
    tex = g.load(base + ".png");
    std::istringstream f(plat::readText(plat::assetPath(base + ".txt")));
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream l(line); std::string n; Spr s;
        l >> n >> s.x >> s.y >> s.w >> s.h >> s.fx >> s.fy;
        n_[n] = int(s_.size()); s_.push_back(s);
    }
    return bool(tex) && !s_.empty();
}
int Sheet::id(const std::string& n) const { auto i = n_.find(n); return i == n_.end() ? -1 : i->second; }
