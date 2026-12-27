#include "settings.h"
#include "../platform/platform.h"
#include <algorithm>
#include <sstream>

static std::string file() { return plat::saveDir() + "nalashtuvannia.txt"; }
void Settings::load() {
    std::istringstream f(plat::readText(file()));
    std::string k; float v;
    while (f >> k >> v) {
        if (k == "fps") fps = v > 90 ? 120 : 60;
        else if (k == "stats") stats = v > 0;
        else if (k == "music") music = std::clamp(v, 0.f, 1.f);
        else if (k == "sounds") sounds = std::clamp(v, 0.f, 1.f);
        else if (k == "haptics") haptics = v > 0;
        else if (k == "size") buttonSize = std::clamp(int(v), 0, 2);
        else if (k == "opacity") opacity = std::clamp(v, 0.f, 1.f);
        else if (k == "left") leftHanded = v > 0;
    }
}
void Settings::save() const {
    std::ostringstream o;
    o << "fps " << fps << "\nstats " << stats << "\nmusic " << music << "\nsounds " << sounds << "\nhaptics " << haptics
      << "\nsize " << buttonSize << "\nopacity " << opacity << "\nleft " << leftHanded << "\n";
    plat::writeText(file(), o.str());
}
