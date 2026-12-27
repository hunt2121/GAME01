#pragma once
// Гра цілком: кроки часу, дотики, екран гри, пауза й налаштування.
#include "../engine/ui.h"
#include "settings.h"
#include "world.h"

class Game {
public:
    bool init(void* sdlRenderer);
    void frame(double now);                       // один кадр; показ на екран робить платформа
    enum class Phase { Begin, Move, End };
    void touch(long long id, Phase ph, float xpx, float ypx);
    void keys(Vec2 move, bool use, bool dash, bool hand); // клавіатура або геймпад
    void background(bool on);
    void togglePause() { setPause(!paused_); }
    void select(int i) { world_.sel = i; }
    // для перевірок
    World& world() { return world_; }
    Settings& settings() { return set_; }
    int tab = 0;
    bool paused() const { return paused_; }
    float lastWorkMs() const { return work_[(head_ + 119) % 120]; }
    int sprites() const { return world_.drawn; }
    Gfx& gfx() { return g_; }

private:
    struct Finger { long long id; Vec2 p, start; bool pressed, released; int owner; };
    enum Owner { None, Stick, Main, DashB, HandB, BagB, MapB, PauseB, BeltB, Slider0 = 100 };
    struct Layout { float W, H, L, R, T, B, uiK; Vec2 stick, main, dash, hand, bag, map, pause; float stickR, rTop; Rf belt; float cell; };

    void layout();
    void setPause(bool on);
    void drawHud();
    void drawStats();
    void drawPause();
    void handleHud();
    bool tap(Rf r);
    float slider(int id, Rf r, float v);
    void toggle(Vec2 c, bool on);
    int segments(float right, float cy, const std::vector<std::pair<const char*, float>>& it, int on);
    void toast(const std::string& s) { note_ = s; noteT_ = 1.8f; }
    void buzz(int h);

    Gfx g_; Ui ui_; World world_; Settings set_;
    Tex scene_, q1_, blur_;
    int W_ = 0, H_ = 0;
    Layout l_{};
    std::vector<Finger> f_;
    bool useNow_ = false, dashNow_ = false, handNow_ = false, held_ = false;
    Vec2 stick_, keyMove_; bool keyHeld_ = false;
    float press_[8] = {};
    bool paused_ = false, sceneReady_ = false;
    double last_ = 0; float acc_ = 0, uiDt_ = 0;
    std::string note_; float noteT_ = 0;
    // статистика
    float work_[120] = {}, gap_[120] = {}; int head_ = 0, frames_ = 0; float statT_ = 0; int shownFps_ = 0; float shownMs_ = 0, shownMb_ = 0;
};
