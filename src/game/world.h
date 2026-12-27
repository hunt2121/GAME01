#pragma once
// Світ: логіка (60 кроків на секунду) і малювання. Відстані в пікселях гри.
#include "../engine/sheet.h"
#include "daynight.h"
#include <array>

enum Item { Can, Hoe, Axe, Scythe, Seeds, Pumpkin, Bread, ITEM_KINDS };
enum Dir { Down, Left, Right, Up };

struct Actions {             // що хоче гравець; звідки прийшло (дотик, клавіші), світ не знає
    Vec2 move;               // довжина 0..1
    bool use = false, dash = false, hand = false;  // натиснуто щойно
    bool useHeld = false;
};
struct View { int k = 6; float w = 426, h = 197; Vec2 camPx; int W = 0, H = 0; };  // k: пікселів екрана в одному пікселі гри

class World {
public:
    bool load(Gfx& g);
    void step(const Actions& a, float dt);
    void draw(Gfx& g, int W, int H, float alpha);
    bool save() const;
    void restore();
    bool handReady() const { return near_ >= 0; }

    int hearts = 5; float stamina = 1;
    int sel = Can;
    std::array<int, ITEM_KINDS> count{1, 1, 1, 1, 12, 4, 2};
    DayNight day;
    int hapticQueue = 0;     // 1 легко, 2 середньо, 3 сильно; забирає гра
    int drawn = 0;           // скільки спрайтів світу в кадрі
    std::string note; float noteT = 0;
    Vec2 heroPos() const { return p_; }
    void setHero(Vec2 p) { p_ = pp_ = p; }
    void hurtHero(Vec2 from);

private:
    enum class Mode { Move, Attack, Dash, Use, Down };
    struct Obj { int spr, glow, shadow; Vec2 p; bool tall = false; float shade = 1; };
    struct Block { Vec2 p; float rx, ry; bool box; };
    struct Plot { Vec2 p; int state; bool wet; float t; };    // 0 бур'ян, 1 скопано, 2-3 паросток, 4 малий, 5 стиглий
    struct Enemy { bool bat; Vec2 home, p, pp, v; float hp, maxHp, flash, show, stun, dead, t; };
    struct Clip { int first[4]; int n; };
    struct Weapon { const char* name; Clip clip; const float* t; int n; float reach, arc, dmg, push, cost; int hitFrom, hitTo; };

    void loadMap();
    void moveBy(Vec2& p, Vec2 d, float r);
    void startUse(const Actions& a);
    void useItem();
    void hitEnemies();
    int attackFrame() const;
    int weaponLayer(char layer, bool glow) const;
    int plotNear(int minState, int maxState) const;
    int heroSprite(bool glow) const;
    void sprite(Gfx& g, const Sheet& s, int id, float x, float y, Col c = {}, float lift = 0);
    void say(const std::string& s) { note = s; noteT = 1.8f; }

    Sheet spr_, heroSh_;
    Tex ground_, lamp_, heroL_, vig_, light_;
    int lw_ = 0, lh_ = 0;
    std::vector<Obj> objs_;
    std::vector<Block> blocks_;
    std::vector<Plot> plots_;
    std::vector<Enemy> foes_;
    std::vector<Vec2> lights_, beds_;
    struct Item3 { float y; int kind, i; };
    std::vector<Item3> order_;
    Rf walk_;
    Vec2 start_, p_, pp_, face_{0, 1}, dashV_, knock_;
    Dir dir_ = Down;
    Mode mode_ = Mode::Move;
    float modeT_ = 0, animT_ = 0, clock_ = 0, inv_ = 0, speed_ = 0;
    bool running_ = false; Vec2 aim_{0, 1}; float queued_ = 0;   // aim_: куди б'є; queued_: натиск, що чекає своєї черги
    unsigned hitMask_ = 0; int near_ = -1;
    Clip idle_, walkC_, run_;
    Weapon axe_, scythe_;
    int plotSpr_[6], wet_, bed_, ghost_, ghostW_, ghostE_, bat_[2], batW_[2], batE_[2], sh_[16];
    View v_;
};
