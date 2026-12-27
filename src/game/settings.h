#pragma once
#include <string>
struct Settings {
    int fps = 60;            // 60 або 120
    bool stats = false;
    float music = .6f, sounds = .8f;
    bool haptics = true;
    int buttonSize = 1;      // 0 малі, 1 звичайні, 2 великі
    float opacity = .55f;
    bool leftHanded = false;
    void load();
    void save() const;
};
