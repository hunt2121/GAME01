#pragma once
// Гра цілком: кроки часу, дотики, екран гри, пауза й налаштування.
#include "../engine/audio.h"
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
    enum class Screen { Menu, Choose, Play, Pause, Bag, Map, Talk };
    void open(Screen s);
    Screen screen() const { return scr_; }
    void play();                                  // продовжити збережене або почати нову гру
    void typed(const std::string& text);          // клавіатура: ім'я героя
    void backspace();
    void enter();
    void select(int item) { for (int i = 0; i < World::BELT; ++i) if (world_.slots[size_t(i)].item == item) world_.sel = i; }
    bool noDraw = false;                          // лише логіка, для швидких перевірок
    // для перевірок
    World& world() { return world_; }
    Settings& settings() { return set_; }
    int tab = 0;
    bool paused() const { return scr_ == Screen::Pause; }
    float lastWorkMs() const { return work_[(head_ + 119) % 120]; }
    int sprites() const { return world_.drawn; }
    Gfx& gfx() { return g_; }

private:
    struct Finger { long long id; Vec2 p, start; bool pressed, released; int owner; };
    enum Owner { None, Stick, Main, DashB, HandB, BagB, MapB, PauseB, BeltB, ItemDrag, Slider0 = 100 };
    struct Layout { float W, H, L, R, T, B, uiK; Vec2 stick, main, dash, hand, bag, map, pause; float stickR, rTop; Rf belt; float cell; };

    void layout();
    void backdrop(Tex& t, const char* file, float fx, float fy, int& k, Vec2& at);   // піксельний фон на весь екран
    void drawMenu(); void drawChoose(); void drawBag(); void drawMap(); void drawTalk();
    void slot(int i, Rf r, bool on);
    void talkTo(const std::string& step);
    void button(Rf r, const char* t, bool main);
    void closeX(Screen to);
    void fitText(const std::string& t, Vec2 p, float size, float maxW, Col c, Al al = Al::Left, bool bold = false);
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

    Audio snd_; Gfx g_; Ui ui_; World world_; Settings set_;
    int W_ = 0, H_ = 0;
    Layout l_{};
    std::vector<Finger> f_;
    bool useNow_ = false, dashNow_ = false, handNow_ = false, held_ = false;
    Vec2 stick_, keyMove_; bool keyHeld_ = false;
    float press_[8] = {};
    Screen scr_ = Screen::Menu, back_ = Screen::Menu;
    double last_ = 0; float acc_ = 0, uiDt_ = 0;
    std::string note_; float noteT_ = 0;
    // екрани
    Tex menuBg_, chooseBg_; bool hasSave_ = false; std::string saveTitle_, typedName_; bool typing_ = false; int heroDir_ = 0; float time_ = 0;
    int bagSel_ = 0; Vec2 dragAt_; int dragFrom_ = -1;
    struct Answer { std::string text, to, act; }; struct Step { std::string id; std::vector<std::string> lines; std::vector<Answer> ans; };
    std::vector<Step> talk_; int step_ = -1;
    // статистика
    float work_[120] = {}, gap_[120] = {}; int head_ = 0, frames_ = 0; float statT_ = 0; int shownFps_ = 0; float shownMs_ = 0, shownMb_ = 0;
};
