#pragma once
// Світ: логіка (60 кроків на секунду) і малювання. Відстані в пікселях гри.
#include "../engine/sheet.h"
#include "../engine/audio.h"
#include "daynight.h"
#include "items.h"
#include <array>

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
    bool restore();
    enum class Near { None, Pumpkin, Mushroom, Crow };
    bool handReady() const { return nearKind_ != Near::None; }
    bool talkWanted = false;             // рука натиснута біля ворона

    int hearts = 5; float stamina = 1;
    // речі: пояс (перші 7) і сумка (24)
    static constexpr int BELT = 7, BAG = 24, SLOTS = BELT + BAG;
    std::array<Stack, SLOTS> slots;
    int sel = 0;                         // вибрана комірка пояса
    int cur() const { return slots[size_t(sel)].empty() ? int(Nothing) : slots[size_t(sel)].item; }
    int count(int item) const { int n = 0; for (const Stack& s : slots) if (s.item == item) n += s.n; return n; }
    bool add(int item, int n = 1);
    bool take(int item, int n = 1);
    bool consume(int slot);              // з'їсти або випити
    int coins = 0;
    std::string name;                    // ім'я героя
    bool lantern = false;                // ліхтар у руці світить
    Vec2 mark; bool marked = false;      // мітка на мапі
    int crowTalks = 0;
    void newGame(const std::string& heroName);
    static bool hasSave();
    static std::string saveTitle();      // «Осінь, 13» зі збереження
    void drawHero(Gfx& g, float x, float y, int k, int dir, float t);   // герой окремо: сумка, вибір героя
    std::vector<std::pair<Snd, float>> sounds;                          // що прозвучало за крок; забирає гра
    float viewY = .46f;                  // де герой по висоті екрана
    DayNight day;
    int hapticQueue = 0;     // 1 легко, 2 середньо, 3 сильно; забирає гра
    int drawn = 0;           // скільки спрайтів світу в кадрі
    std::string note; float noteT = 0;
    Vec2 heroPos() const { return p_; }
    void setHero(Vec2 p) { p_ = pp_ = p; }
    void hurtHero(Vec2 from);
    bool calm = false;                                     // вороги не чіпають героя (перевірки)
    Vec2 foe(int i) const { return foes_[size_t(i)].p; }   // для перевірок

private:
    enum class Mode { Move, Attack, Dash, Use, Down };
    struct Obj { int spr, glow, shadow; Vec2 p; bool tall = false; float shade = 1; int kind = 0, left = 0; float shake = 0; };   // kind: 1 дерево, 2 камінь, 3 гриб
    struct Arrow { Vec2 p, pp, v; Dir d; float t; };
    struct Block { Vec2 p; float rx, ry; bool box; };
    struct Plot { Vec2 p; int state; bool wet; float t; };    // 0 бур'ян, 1 скопано, 2-3 паросток, 4 малий, 5 стиглий
    struct Enemy { bool bat; Vec2 home, p, pp, v; float hp, maxHp, flash, show, stun, dead, t; };
    struct Clip { int first[4]; int n; };
    struct Weapon { const char* name; std::vector<float> t; float reach, arc, dmg, push, cost; int hitFrom, hitTo; Clip clip{}; };

    void loadMap();
    void moveBy(Vec2& p, Vec2 d, float r);
    void startUse();
    void useItem();
    void hitWorld();
    void findNear();
    void snd(Snd s, float v = 1) { sounds.push_back({s, v}); }
    void hitEnemies();
    void strike(Enemy& e, Vec2 dir, const Weapon& w);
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
    std::vector<Plot> plots_, plots0_;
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
    std::vector<Weapon> arms_; int atk_ = 0;      // atk_: чим б'є зараз, навіть якщо на поясі вже вибрано інше
    std::vector<Arrow> arrows_; int arrowSpr_[4] = {}, crowSpr_ = -1; Vec2 crow_; bool shot_ = false;
    Near nearKind_ = Near::None; float stepT_ = 0; int dayDone_ = 13;
    int plotSpr_[6], wet_, bed_, ghost_, ghostW_, ghostE_, bat_[2], batW_[2], batE_[2], sh_[16];
    View v_;
};
