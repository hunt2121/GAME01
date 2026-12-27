#include "world.h"
#include "../platform/platform.h"
#include <cstring>
#include <sstream>

// Затримки кадрів, мс (з налаштувань героя)
static const float T_IDLE[] = {200, 160, 200, 880};
static constexpr float WALK = 34, RUN = 72, WALK_FRAME = .12f, RUN_FRAME = .08f, BLINK = 7, BLINK_LEN = .14f;

bool World::load(Gfx& g) {
    if (!spr_.load(g, "world/sprites") || !heroSh_.load(g, "world/hero")) return false;
    ground_ = g.load("world/ground.png"); lamp_ = g.load("world/light_lamp.png"); heroL_ = g.load("world/light_hero.png"); vig_ = g.load("world/vignette.png", true);
    auto clip = [&](const char* n, int cnt) { Clip c{}; c.n = cnt; for (int d = 0; d < 4; ++d) c.first[d] = heroSh_.id(std::string(n) + "_" + "dlru"[d] + "0"); return c; };
    idle_ = clip("idle", 5); walkC_ = clip("walk", 16); run_ = clip("run", 16);
    // назва, мс кадрів, дальність, кут (косинус), шкода, відкидання, сили, кадри влучання
    arms_ = {{"mech", {90, 50, 60, 70, 190, 80, 150}, 28, -.15f, 2, 100, .08f, 1, 3, {}},
             {"dvoruchnyi_mech", {200, 60, 70, 80, 280, 110, 150}, 34, -.30f, 3, 130, .16f, 1, 3, {}},
             {"kyndzhal", {50, 40, 50, 40, 40, 50, 100, 120}, 21, .10f, 1, 50, .05f, 1, 5, {}},
             {"sokyra", {160, 50, 60, 70, 250, 100, 150}, 25, .15f, 2, 120, .10f, 1, 3, {}},
             {"kosa", {180, 60, 80, 90, 240, 110, 150}, 34, -.35f, 2, 90, .14f, 1, 3, {}},
             {"spys", {130, 50, 60, 70, 170, 90, 150}, 42, .82f, 2, 90, .10f, 1, 3, {}},
             {"molot", {280, 50, 80, 90, 340, 130, 150}, 27, .05f, 4, 210, .20f, 1, 3, {}},
             {"luk", {140, 220, 160, 50, 60, 140, 150}, 0, 1, 2, 80, .08f, 9, 9, {}}};
    for (Weapon& w : arms_) if (std::strcmp(w.name, "luk")) w.clip = clip(w.name, int(w.t.size()));
    for (int i = 0; i < 4; ++i) arrowSpr_[i] = spr_.id(std::string("strila_") + "dlru"[i]);
    crowSpr_ = spr_.id("voron");
    const char* pn[6] = {"weeds", "", "sprout0", "sprout1", "pumpkin_s", "pumpkin"};
    for (int i = 0; i < 6; ++i) plotSpr_[i] = spr_.id(pn[i]);
    wet_ = spr_.id("wet"); bed_ = spr_.id("bed");
    ghost_ = spr_.id("ghost"); ghostW_ = spr_.id("ghost_w"); ghostE_ = spr_.id("ghost_e");
    for (int i = 0; i < 2; ++i) { std::string b = "bat" + std::to_string(i); bat_[i] = spr_.id(b); batW_[i] = spr_.id(b + "_w"); batE_[i] = spr_.id(b + "_e"); }
    for (int i = 0; i < 16; ++i) sh_[i] = spr_.id("sh" + std::to_string(i));
    loadMap();
    order_.reserve(objs_.size() + plots_.size() + foes_.size() + 1);
    return ground_ && lamp_ && heroL_ && vig_;
}
void World::loadMap() {
    std::istringstream f(plat::readText(plat::assetPath("world/map.txt")));
    std::string line, k;
    while (std::getline(f, line)) {
        std::istringstream l(line); l >> k;
        if (k == "obj") { std::string n; float x, y; int s; l >> n >> x >> y >> s; objs_.push_back({spr_.id(n), spr_.id(n + "_e"), s ? sh_[s] : -1, {x, y}}); }
        else if (k == "block") { Block b{}; l >> b.p.x >> b.p.y >> b.rx >> b.ry; b.box = b.rx > 20; blocks_.push_back(b); }
        else if (k == "light") { Vec2 p; l >> p.x >> p.y; lights_.push_back(p); }
        else if (k == "flat") { std::string n; Vec2 p; l >> n >> p.x >> p.y; beds_.push_back(p); }
        else if (k == "plot") { Plot p{}; l >> p.p.x >> p.p.y >> p.state; plots_.push_back(p); }
        else if (k == "start") l >> start_.x >> start_.y;
        else if (k == "walk") { float a, b, c, d; l >> a >> b >> c >> d; walk_ = {a, b, c - a, d - b}; }
        else if (k == "enemy") { std::string n; Enemy e{}; l >> n >> e.home.x >> e.home.y; e.bat = n == "bat"; e.p = e.pp = e.home; e.hp = e.maxHp = e.bat ? 3.f : 5.f; e.t = foes_.size() * 1.7f; foes_.push_back(e); }
    }
    for (Obj& o : objs_) {
        o.tall = o.spr >= 0 && spr_.at(o.spr).h > 60;
        float e = std::max({walk_.x - o.p.x, o.p.x - walk_.x - walk_.w, walk_.y - o.p.y, o.p.y - walk_.y - walk_.h});
        o.kind = o.tall ? 1 : o.spr == spr_.id("stone") ? 2 : o.spr == spr_.id("mushroom") ? 3 : 0; o.left = 3;
        o.shade = o.tall ? mix(1, .34f, clamp01((e - 4) / 75)) : 1;
    }
    std::sort(objs_.begin(), objs_.end(), [](const Obj& a, const Obj& b) { return a.p.y < b.p.y; });
    plots0_ = plots_; p_ = pp_ = start_;
    for (Vec2 l : lights_) if (crow_.x == 0 || (l - start_).len() < (crow_ - start_).len()) crow_ = l;   // ворон сидить на найближчому ліхтарі
    crow_ = {crow_.x - 9, crow_.y + 24};
}
// ---- рух із зіткненнями: окремо по осях, тож герой ковзає вздовж перешкод
void World::moveBy(Vec2& p, Vec2 d, float r) {
    auto bad = [&](Vec2 q) {
        if (q.x < walk_.x || q.y < walk_.y || q.x > walk_.x + walk_.w || q.y > walk_.y + walk_.h) return true;
        for (const Block& b : blocks_) {
            float dx = std::abs(q.x - b.p.x), dy = std::abs(q.y - b.p.y);
            if (dx > b.rx + r || dy > b.ry + r * .6f) continue;
            if (b.box) return true;
            float u = dx / (b.rx + r), v = dy / (b.ry + r * .6f);
            if (u * u + v * v < 1) return true;
        }
        return false;
    };
    int n = std::max(1, int(std::ceil(std::max(std::abs(d.x), std::abs(d.y)) / 1.5f)));
    Vec2 s = d * (1.f / n);
    for (int i = 0; i < n; ++i) {
        if (Vec2 q{p.x + s.x, p.y}; !bad(q)) p = q;
        else if (std::abs(s.y) < .05f) { for (float k : {.6f, -.6f}) if (Vec2 w{p.x + s.x, p.y + k * std::abs(s.x)}; !bad(w)) { p = w; break; } }
        if (Vec2 q{p.x, p.y + s.y}; !bad(q)) p = q;
        else if (std::abs(s.x) < .05f) { for (float k : {.6f, -.6f}) if (Vec2 w{p.x + k * std::abs(s.y), p.y + s.y}; !bad(w)) { p = w; break; } }
    }
}
int World::plotNear(int lo, int hi) const {
    Vec2 q = p_ + Vec2{face_.x * 9, face_.y * 7};
    int best = -1; float bd = 17;
    for (size_t i = 0; i < plots_.size(); ++i) {
        if (plots_[i].state < lo || plots_[i].state > hi) continue;
        Vec2 d = plots_[i].p - q; float l = std::hypot(d.x, d.y * 1.2f);
        if (l < bd) { bd = l; best = int(i); }
    }
    return best;
}
bool World::add(int item, int n) {
    if (info(item).stack) for (Stack& s : slots) if (s.item == item && s.n > 0 && s.n + n <= 999) { s.n += n; return true; }
    for (int i = 0; i < SLOTS; ++i) { Stack& s = slots[size_t((i + BELT) % SLOTS)]; if (s.empty()) { s = {item, n}; return true; } }   // спершу сумка, потім пояс
    say("У сумці немає місця"); snd(Snd::No);
    return false;
}
bool World::take(int item, int n) { for (Stack& s : slots) if (s.item == item && s.n >= n) { s.n -= n; if (s.n <= 0) s = {}; return true; } return false; }
bool World::consume(int slot) {
    Stack& s = slots[size_t(slot)];
    int heal = s.item == Pumpkin ? 2 : s.item == Bread || s.item == Mushroom ? 1 : s.item == Potion ? 5 : 0;
    if (s.empty() || !heal) return false;
    if (hearts >= 5) { say("Ти зараз цілий"); snd(Snd::No); return false; }
    hearts = std::min(5, hearts + heal); snd(s.item == Potion ? Snd::Drink : Snd::Eat); hapticQueue = std::max(hapticQueue, 1);
    if (--s.n <= 0) s = {};
    return true;
}
void World::useItem() {
    auto done = [&](int h, Snd s) { hapticQueue = std::max(hapticQueue, h); snd(s); };
    auto no = [&](const char* t) { say(t); snd(Snd::No); };
    switch (cur()) {
        case Can: { int best = -1; float bd = 19; Vec2 q = p_ + Vec2{face_.x * 9, face_.y * 7};
            for (size_t i = 0; i < plots_.size(); ++i) { const Plot& pl = plots_[i]; if (pl.wet || pl.state < 1 || pl.state > 4) continue; float l = (pl.p - q).len(); if (l < bd) { bd = l; best = int(i); } }
            if (best >= 0) { plots_[size_t(best)].wet = true; plots_[size_t(best)].t = 0; done(1, Snd::Water); } else no("Тут нема чого поливати"); break; }
        case Hoe: if (int i = plotNear(0, 0); i >= 0) { plots_[size_t(i)].state = 1; done(2, Snd::Dig); } else no("Мотика для грядки з бур’яном"); break;
        case Seeds: if (int i = plotNear(1, 1); i >= 0) { plots_[size_t(i)].state = 2 + i % 2; plots_[size_t(i)].t = 0; take(Seeds); done(1, Snd::Seed); } else no("Потрібна скопана грядка"); break;
        case Pumpkin: case Bread: case Mushroom: case Potion: consume(sel); break;
        case Lantern: lantern = !lantern; done(1, Snd::Tap); say(lantern ? "Ліхтар світить" : "Ліхтар погашено"); break;
        case Nothing: no("Ця комірка порожня"); break;
        default: no("Згодиться для будівництва"); break;
    }
}
void World::startUse() {
    if (int w = info(cur()).weapon; w >= 0) {
        const Weapon& a = arms_[size_t(w)];
        if (stamina < a.cost) { say("Бракує сил"); snd(Snd::No); return; }
        stamina -= a.cost; atk_ = w; mode_ = Mode::Attack; modeT_ = 0; hitMask_ = 0; shot_ = false; aim_ = face_; queued_ = 0; hapticQueue = std::max(hapticQueue, 1);
        if (w != 7) snd(w == 1 || w == 6 ? Snd::Heavy : Snd::Swing, .8f);
    } else { useItem(); mode_ = Mode::Use; modeT_ = 0; }
}
void World::hitEnemies() {
    const Weapon& w = arms_[size_t(atk_)];
    Vec2 c = p_ + Vec2{0, -8};
    for (size_t i = 0; i < foes_.size(); ++i) {
        Enemy& e = foes_[i];
        if (e.dead > 0 || (hitMask_ >> i & 1)) continue;
        Vec2 d = e.p + Vec2{0, e.bat ? -12.f : -5.f} - c; float l = d.len();
        if (l > w.reach + 6) continue;
        if (l > 9 && (d.x * aim_.x + d.y * aim_.y) / l < w.arc) continue;
        hitMask_ |= 1u << i; strike(e, d * (1 / std::max(l, 1.f)), w);
    }
}
void World::strike(Enemy& e, Vec2 dir, const Weapon& w) {
    e.hp -= w.dmg; e.flash = .12f; e.show = 4; e.stun = .28f; e.v = dir * w.push; hapticQueue = std::max(hapticQueue, 2); snd(Snd::Hit);
    if (e.hp <= 0) { e.dead = .001f; hapticQueue = 3; coins += e.bat ? 2 : 3; snd(Snd::Death); snd(Snd::Coin, .7f); }
}
// сокира рубає дерева, молот б'є камені: по три рази на день кожне
void World::hitWorld() {
    if (atk_ != 3 && atk_ != 6) return;
    if (hitMask_ >> 31 & 1) return;
    Vec2 q = p_ + Vec2{aim_.x * 14, aim_.y * 11}; Obj* best = nullptr; float bd = 17;
    for (Obj& o : objs_) if (o.kind == (atk_ == 3 ? 1 : 2) && std::abs(o.p.y - q.y) < 20) { float l = (o.p - q).len(); if (l < bd) { bd = l; best = &o; } }
    if (!best) return;
    hitMask_ |= 1u << 31; best->shake = .25f; snd(atk_ == 3 ? Snd::Wood : Snd::Stone); hapticQueue = std::max(hapticQueue, 2);
    if (best->left > 0) { if (add(atk_ == 3 ? Wood : Stone)) { --best->left; say(atk_ == 3 ? "Дрова +1" : "Камінь +1"); } } else say("Сьогодні тут уже нічого взяти");
}
void World::findNear() {
    near_ = -1; nearKind_ = Near::None;
    if (mode_ == Mode::Down) return;
    if ((crow_ - p_).len() < 26) { nearKind_ = Near::Crow; return; }
    if (near_ = plotNear(5, 5); near_ >= 0) { nearKind_ = Near::Pumpkin; return; }
    float bd = 17; Vec2 q = p_ + Vec2{face_.x * 6, face_.y * 5};
    for (size_t i = 0; i < objs_.size(); ++i) if (objs_[i].kind == 3 && objs_[i].left > 0) { float l = (objs_[i].p - q).len(); if (l < bd) { bd = l; near_ = int(i); nearKind_ = Near::Mushroom; } }
}
void World::hurtHero(Vec2 from) {
    if (calm || inv_ > 0 || mode_ == Mode::Dash || mode_ == Mode::Down) return;
    --hearts; inv_ = 1.1f; hapticQueue = 3; snd(Snd::Hurt);
    Vec2 d = p_ - from; float l = std::max(1.f, d.len()); knock_ = d * (130 / l);
    if (hearts <= 0) { mode_ = Mode::Down; modeT_ = 0; }
}
void World::step(const Actions& a, float dt) {
    day.step(dt); clock_ += dt; talkWanted = false;
    if (day.date != dayDone_) { dayDone_ = day.date; for (Obj& o : objs_) o.left = 3; }   // за ніч усе відростає
    pp_ = p_; noteT = std::max(0.f, noteT - dt); inv_ = std::max(0.f, inv_ - dt); modeT_ += dt;
    float ml = std::min(1.f, a.move.len());
    // рух не спиняється ні під час удару, ні під час роботи; удар лише трохи сповільнює
    const bool attacking = mode_ == Mode::Attack;
    bool moving = ml > .12f && mode_ != Mode::Down && mode_ != Mode::Dash;
    if (a.use) queued_ = .3f; else queued_ = std::max(0.f, queued_ - dt);   // натиск трохи завчасно не губиться
    if (mode_ == Mode::Use && modeT_ > .22f) mode_ = Mode::Move;
    if (mode_ == Mode::Move || mode_ == Mode::Attack || mode_ == Mode::Use) {
        if (a.dash && stamina >= .18f) {
            stamina -= .18f; Vec2 d = ml > .12f ? a.move * (1 / a.move.len()) : face_; dashV_ = d * 250; mode_ = Mode::Dash; modeT_ = 0; hapticQueue = std::max(hapticQueue, 1); snd(Snd::Dash);
        } else if (a.dash) { say("Бракує сил"); snd(Snd::No); }
        else if (queued_ > 0 && mode_ == Mode::Move) { queued_ = 0; startUse(); }
        else if (a.hand && mode_ != Mode::Attack) {
            if (nearKind_ == Near::Crow) talkWanted = true;
            else if (nearKind_ == Near::Pumpkin) { if (add(Pumpkin)) { plots_[size_t(near_)].state = 0; plots_[size_t(near_)].wet = false; snd(Snd::Pick); hapticQueue = std::max(hapticQueue, 2); } }
            else if (nearKind_ == Near::Mushroom) { if (add(Mushroom)) { objs_[size_t(near_)].left = 0; snd(Snd::Pick); hapticQueue = std::max(hapticQueue, 2); } }
        }
    }
    if (moving && mode_ != Mode::Dash) {
        Vec2 n = a.move * (1 / a.move.len());
        // бік міняється з невеликим запасом, щоб по діагоналі герой не смикався
        bool side = dir_ == Left || dir_ == Right; float ax = std::abs(n.x) * (side ? 1.25f : .85f);
        if (!attacking) { face_ = n; dir_ = ax > std::abs(n.y) ? (n.x < 0 ? Left : Right) : (n.y < 0 ? Up : Down); }   // удар тримає бік до кінця
        bool run = running_ ? ml > .55f : ml > .68f;
        if (run != running_) { animT_ *= run ? RUN_FRAME / WALK_FRAME : WALK_FRAME / RUN_FRAME; running_ = run; }
        speed_ = run ? mix(RUN * .85f, RUN, clamp01((ml - .6f) / .35f)) : mix(WALK * .8f, WALK, clamp01(ml / .55f));
        if (attacking) speed_ *= .8f;
        moveBy(p_, n * (speed_ * dt), 5);
        animT_ += dt;
        // крок чути, коли нога стає на землю: двічі за цикл
        stepT_ += dt; if (stepT_ > (run ? RUN_FRAME : WALK_FRAME) * 4) { stepT_ = 0; snd(Snd(int(Snd::Step1) + int(clock_ * 10) % 3), run ? .55f : .35f); }
    } else if (mode_ != Mode::Dash) { speed_ = 0; animT_ = 0; running_ = false; }
    if (mode_ == Mode::Dash) {
        moveBy(p_, dashV_ * (dt * (1 - .5f * modeT_ / .2f)), 5); animT_ += dt * 1.5f;
        if (modeT_ > .2f) mode_ = Mode::Move;
    }
    if (mode_ == Mode::Attack) {
        const Weapon& w = arms_[size_t(atk_)]; const int fn = int(w.t.size());
        int fr = attackFrame();
        if (fr >= w.hitFrom && fr <= w.hitTo) { if (atk_ == 2 && fr >= 3 && !(hitMask_ >> 30 & 1)) hitMask_ = 1u << 30; hitEnemies(); hitWorld(); }   // кинджал ріже двічі
        if (atk_ == 7 && fr >= 3 && !shot_) {
            static const Vec2 V[4] = {{0, 1}, {-1, 0}, {1, 0}, {0, -1}};
            shot_ = true; Vec2 u = V[dir_]; Vec2 q = p_ + Vec2{u.x * 14, u.y * 12 - 8}; arrows_.push_back({q, q, u * 230, dir_, 0}); snd(Snd::Bow);
        }
        float total = 0; for (int i = 0; i < fn - 1; ++i) total += w.t[size_t(i)];
        if (modeT_ * 1000 >= total) { mode_ = Mode::Move; if (a.useHeld || queued_ > 0) { if (moving) { face_ = a.move * (1 / a.move.len()); dir_ = std::abs(face_.x) > std::abs(face_.y) ? (face_.x < 0 ? Left : Right) : (face_.y < 0 ? Up : Down); } startUse(); } }
    }
    if (mode_ == Mode::Down && modeT_ > 2.2f) { hearts = 5; stamina = 1; p_ = pp_ = start_; mode_ = Mode::Move; inv_ = 2; dir_ = Down; face_ = {0, 1}; say("Ти отямився біля ліхтаря"); }
    if (knock_.len() > 4) { moveBy(p_, knock_ * dt, 5); knock_ = knock_ * std::exp(-9 * dt); } else knock_ = {};
    if (mode_ != Mode::Attack && mode_ != Mode::Dash) stamina = std::min(1.f, stamina + dt * (moving && running_ ? .10f : .22f));
    findNear();
    for (Obj& o : objs_) if (o.shake > 0) o.shake = std::max(0.f, o.shake - dt);
    for (Arrow& r : arrows_) {
        r.pp = r.p; r.p = r.p + r.v * dt; r.t += dt;
        for (Enemy& e : foes_) if (e.dead <= 0 && std::abs(e.p.x - r.p.x) < 9 && std::abs(e.p.y - (e.bat ? 12 : 5) - r.p.y) < 9) { strike(e, r.v * (1 / 230.f), arms_[7]); r.t = 9; break; }
        if (r.t < 9) for (const Obj& o : objs_) if (o.kind == 1 && std::abs(o.p.x - r.p.x) < 5 && o.p.y - r.p.y > 0 && o.p.y - r.p.y < 16) { r.t = 9; snd(Snd::Wood, .5f); break; }
    }
    arrows_.erase(std::remove_if(arrows_.begin(), arrows_.end(), [](const Arrow& r) { return r.t > 1.1f; }), arrows_.end());

    for (Plot& pl : plots_) if (pl.wet && pl.state >= 2 && pl.state <= 4) { pl.t += dt; if (pl.t > 20) { pl.t = 0; pl.wet = false; pl.state = pl.state < 4 ? 4 : 5; } }
    // вороги: далекі сплять
    for (Enemy& e : foes_) {
        e.pp = e.p; e.flash = std::max(0.f, e.flash - dt); e.show = std::max(0.f, e.show - dt); e.stun = std::max(0.f, e.stun - dt);
        if (e.dead > 0) { e.dead += dt; if (e.dead > 25 && (e.home - p_).len() > 260) { float t = e.t; Vec2 h = e.home; e.dead = 0; e.hp = e.maxHp; e.p = e.pp = h; e.v = {}; e.t = t; } continue; }
        Vec2 d = p_ - e.p; float l = d.len();
        if (l > 300) continue;
        e.t += dt;
        Vec2 want;
        bool see = l < (e.bat ? 95.f : 80.f) && mode_ != Mode::Down;
        if (see && l > 1) {
            want = d * ((e.bat ? 40.f : 23.f) / l);
            if (e.bat) { float s = std::sin(e.t * 3.1f) * 26; want = want + Vec2{-d.y / l * s, d.x / l * s}; }
        } else {
            Vec2 q = e.home + Vec2{std::cos(e.t * .5f) * 22, std::sin(e.t * .37f) * 13} - e.p; float m = q.len();
            if (m > 2) want = q * (std::min(m, e.bat ? 26.f : 12.f) / m);
        }
        if (e.stun <= 0) e.v = e.v + (want - e.v) * std::min(1.f, dt * 6); else e.v = e.v * std::exp(-7 * dt);
        if (e.bat) e.p = e.p + e.v * dt; else moveBy(e.p, e.v * dt, 5);
        for (Enemy& o : foes_) if (&o != &e && o.dead <= 0) { Vec2 q = e.p - o.p; float m = q.len(); if (m > .1f && m < 14) e.p = e.p + q * ((14 - m) / m * .5f); }
        if (e.stun <= 0 && l < 11) hurtHero(e.p);
    }
}
// ---- малювання
void World::sprite(Gfx& g, const Sheet& s, int id, float x, float y, Col c, float lift) {
    if (id < 0) return;
    const Spr& r = s.at(id); float k = float(v_.k);
    float X = std::round(x * k) - v_.camPx.x - r.fx * k, Y = std::round((y - lift) * k) - v_.camPx.y - r.fy * k, w = r.w * k, h = r.h * k;
    if (X >= v_.W || Y >= v_.H || X + w <= 0 || Y + h <= 0) return;
    ++drawn;
    g.draw(s.tex, {float(r.x), float(r.y), float(r.w), float(r.h)}, {X, Y, w, h}, c);
}
int World::attackFrame() const {
    const Weapon& w = arms_[size_t(atk_)]; float t = modeT_ * 1000; int f = 0, n = int(w.t.size());
    while (f < n - 1 && t >= w.t[size_t(f)]) t -= w.t[size_t(f++)];
    return f;
}
int World::weaponLayer(char layer, bool glow) const {
    static std::unordered_map<int, int> memo;
    int f = attackFrame(), key = atk_ << 12 | int(dir_) << 8 | f << 2 | (layer == 'B' ? 2 : 0) | (glow ? 1 : 0);
    if (auto it = memo.find(key); it != memo.end()) return it->second;
    return memo[key] = heroSh_.id(std::string(arms_[size_t(atk_)].name) + layer + "_" + "dlru"[dir_] + std::to_string(f) + (glow ? "_e" : ""));
}
int World::heroSprite(bool glow) const {
    const Clip* c = &idle_; int f = 0; bool blink = std::fmod(clock_, BLINK) > BLINK - BLINK_LEN;
    bool swing = mode_ == Mode::Attack && speed_ <= 0 && atk_ != 7;   // стоячи: повна поза з випадом
    if (swing) {
        f = attackFrame();
    } else if (mode_ == Mode::Dash || speed_ > 0) {
        bool run = running_ || mode_ == Mode::Dash; c = run ? &run_ : &walkC_; f = int(animT_ / (run ? RUN_FRAME : WALK_FRAME)) % 8 + (blink ? 8 : 0);
    } else if (blink) f = 4;
    else { float t = std::fmod(clock_ * 1000, 1440.f); while (f < 3 && t >= T_IDLE[f]) t -= T_IDLE[f++]; }
    static const char* D = "dlru";
    // у списку поряд із позою може стояти її світляна частина, тому шукаємо за назвою; знайдене запам'ятовуємо
    static std::unordered_map<int, int> memo;
    int which = swing ? 3 + atk_ : c == &idle_ ? 0 : c == &walkC_ ? 1 : 2, key = which << 12 | int(dir_) << 8 | f << 1 | (glow ? 1 : 0);
    if (auto it = memo.find(key); it != memo.end()) return it->second;
    static const char* N[] = {"idle", "walk", "run"};
    return memo[key] = heroSh_.id(std::string(which < 3 ? N[which] : arms_[size_t(which - 3)].name) + "_" + D[dir_] + std::to_string(f) + (glow ? "_e" : ""));
}
void World::draw(Gfx& g, int W, int H, float al) {
    drawn = 0;
    v_.k = std::max(2, int(std::lround(H / 197.f))); v_.W = W; v_.H = H; v_.w = float(W) / v_.k; v_.h = float(H) / v_.k;
    const float k = float(v_.k);
    Vec2 hp = mix(pp_, p_, al);
    // герой завжди посередині, на 4 % вище центра екрана; центр героя на 13 пікселів вище ніг
    v_.camPx = {std::round(hp.x * k) - std::round(W * .5f), std::round((hp.y - 13) * k) - std::round(H * viewY)};
    int cx = int(std::floor(v_.camPx.x / k)), cy = int(std::floor(v_.camPx.y / k));

    float fall = mode_ == Mode::Down ? clamp01((modeT_ - .5f) / .8f) : 0;
    // карта світла в розмірі пікселів гри; малюється до світу, щоб екран заповнювався за один прохід
    int lw = int(v_.w) + 3, lh = int(v_.h) + 3;
    if (lw != lw_ || lh != lh_) { g.free(light_); light_ = g.target(lw, lh, false); lw_ = lw; lh_ = lh; }
    g.to(light_);
    // карта світла вміє лише темніти, тому вона поділена на 1,46 / 1,05 / 1, а потім картинку підсилено на стільки ж
    const Col air = day.air(); const float dark = day.dark(), lampOn = clamp01((dark - .22f) / .45f);
    g.clear({clamp01(air.r / 1.46f), clamp01(air.g / 1.05f), clamp01(air.b), 1});
    auto spot = [&](Tex t, float x, float y, float f) { g.draw(t, {0, 0, float(t.w), float(t.h)}, {std::round(x) - cx - t.w / 2, std::round(y) - cy - t.h / 2, float(t.w), float(t.h)}, {f, f, f, 1}, Blend::Add); };
    for (size_t i = 0; i < lights_.size(); ++i) {
        Vec2 l = lights_[i];
        if (l.x < cx - 130 || l.y < cy - 130 || l.x > cx + v_.w + 130 || l.y > cy + v_.h + 130) continue;
        float fl = .95f + .05f * std::sin(clock_ * 7 + i * 2.1f) * std::sin(clock_ * 3.3f + i); if (lampOn > 0) spot(lamp_, l.x, l.y, fl * lampOn);
    }
    if (dark > 0) { if (lantern && cur() == Lantern) spot(lamp_, hp.x, hp.y - 8, .9f * (1 - fall) * dark); else spot(heroL_, hp.x, hp.y - 8, (1 - fall) * dark); }
    g.to({});
    g.clear(hex(0x0c1018));
    Rf src{float(std::max(0, cx)), float(std::max(0, cy)), v_.w + 2, v_.h + 2};
    src.w = std::min(src.w, ground_.w - src.x); src.h = std::min(src.h, ground_.h - src.y);
    g.draw(ground_, src, {src.x * k - v_.camPx.x, src.y * k - v_.camPx.y, src.w * k, src.h * k}, {}, Blend::None);
    for (Vec2 b : beds_) sprite(g, spr_, bed_, b.x, b.y);
    for (const Plot& pl : plots_) if (pl.wet) sprite(g, spr_, wet_, pl.p.x, pl.p.y - 1);

    // список видимого, впорядкований за висотою
    order_.clear();
    float x0 = v_.camPx.x / k - 80, x1 = x0 + v_.w + 160, y0 = v_.camPx.y / k - 6, y1 = y0 + v_.h + 134;
    auto lo = std::lower_bound(objs_.begin(), objs_.end(), y0, [](const Obj& o, float y) { return o.p.y < y; });
    for (auto it = lo; it != objs_.end() && it->p.y < y1; ++it) if (it->p.x > x0 && it->p.x < x1) order_.push_back({it->p.y, 0, int(it - objs_.begin())});
    for (size_t i = 0; i < plots_.size(); ++i) if (plots_[i].state != 1) order_.push_back({plots_[i].p.y, 1, int(i)});
    for (size_t i = 0; i < foes_.size(); ++i) if (foes_[i].dead < .35f) order_.push_back({mix(foes_[i].pp.y, foes_[i].p.y, al), 2, int(i)});
    order_.push_back({hp.y, 3, 0});
    order_.push_back({crow_.y + .1f, 4, 0});
    for (size_t i = 0; i < arrows_.size(); ++i) order_.push_back({arrows_[i].p.y + 8, 5, int(i)});
    std::sort(order_.begin(), order_.end(), [](const Item3& a, const Item3& b) { return a.y < b.y; });

    // тіні лежать під усіма
    for (const Item3& o : order_) {
        if (o.kind == 0) { const Obj& b = objs_[size_t(o.i)]; if (b.shadow >= 0 && !(b.kind == 3 && b.left <= 0)) sprite(g, spr_, b.shadow, b.p.x, b.p.y); }
        else if (o.kind == 1) { const Plot& p = plots_[size_t(o.i)]; if (p.state >= 2) sprite(g, spr_, sh_[p.state == 5 ? 8 : p.state == 4 ? 5 : 3], p.p.x, p.p.y); }
        else if (o.kind == 2) { const Enemy& e = foes_[size_t(o.i)]; if (e.dead <= 0) { Vec2 q = mix(e.pp, e.p, al); sprite(g, spr_, sh_[e.bat ? 5 : 6], q.x, q.y); } }
        else if (o.kind == 3) sprite(g, spr_, sh_[9], hp.x, hp.y);
        else if (o.kind == 5) { Vec2 q = mix(arrows_[size_t(o.i)].pp, arrows_[size_t(o.i)].p, al); sprite(g, spr_, sh_[3], q.x, q.y + 9); }
    }
    bool heroOn = !(inv_ > 0 && mode_ != Mode::Down && std::fmod(inv_, .16f) > .1f);
    auto enemyPose = [&](const Enemy& e, float& lift) {
        const float et = e.t - (1 - al) / 60;   // і гойдання плавне між кроками логіки
        if (e.bat) { lift = 9 + std::sin(et * 5) * 2; return int(et * 7) % 2; }
        lift = 1.5f + std::sin(et * 2.4f) * 1.5f; return 0;
    };
    for (const Item3& o : order_) {
        if (o.kind == 0) {
            const Obj& b = objs_[size_t(o.i)]; Col c{b.shade, b.shade, b.shade, 1};
            if (b.tall) { float dx = std::abs(b.p.x - hp.x), dy = b.p.y - hp.y; if (dy > 0 && dy < 112 && dx < 46) c = c.alpha(mix(.30f, 1, std::max(clamp01((dx - 30) / 16), clamp01((dy - 92) / 20)))); }
            if (b.kind == 3 && b.left <= 0) continue;   // гриб зібрано
            sprite(g, spr_, b.spr, b.p.x + (b.shake > 0 ? std::sin(b.shake * 70) * b.shake * 5 : 0), b.p.y, c);
        }
        else if (o.kind == 1) { const Plot& p = plots_[size_t(o.i)]; sprite(g, spr_, plotSpr_[p.state], p.p.x, p.p.y); }
        else if (o.kind == 2) { const Enemy& e = foes_[size_t(o.i)]; float up; int f = enemyPose(e, up); Vec2 q = mix(e.pp, e.p, al); sprite(g, spr_, e.bat ? bat_[f] : ghost_, q.x, q.y, Col{}.alpha(1 - clamp01(e.dead / .3f)), up + e.dead * 30); }
        else if (o.kind == 4) sprite(g, spr_, crowSpr_, crow_.x + 1, crow_.y, {}, 37 + (std::fmod(clock_, 5.f) < .18f ? 1.f : 0.f));
        else if (o.kind == 5) { const Arrow& r = arrows_[size_t(o.i)]; Vec2 q = mix(r.pp, r.p, al); sprite(g, spr_, arrowSpr_[r.d], q.x, q.y); }
        else if (heroOn && fall < 1) {
            if (mode_ == Mode::Dash) for (int i = 2; i > 0; --i) { Vec2 q = hp - dashV_ * (.022f * i); sprite(g, heroSh_, heroSprite(false), q.x, q.y, Col{}.alpha(.34f - .1f * i)); }
            const bool onMove = mode_ == Mode::Attack && (speed_ > 0 || atk_ == 7);
            if (onMove) sprite(g, heroSh_, weaponLayer('A', false), hp.x, hp.y);
            sprite(g, heroSh_, heroSprite(false), hp.x, hp.y, Col{}.alpha(1 - fall));
            if (onMove) sprite(g, heroSh_, weaponLayer('B', false), hp.x, hp.y);
        }
    }
    g.draw(light_, {0, 0, float(lw), float(lh)}, {cx * k - v_.camPx.x, cy * k - v_.camPx.y, lw * k, lh * k}, {}, Blend::Mul);
    g.boost({0, 0, float(W), float(H)}, {.46f, .05f, 0, 0});
    if (dark > 0) g.fill({0, 0, float(W), float(H)}, Col{.004f * dark, .010f * dark, .035f * dark, 1}, Blend::Add);

    // те, що світиться саме
    for (const Item3& o : order_) {
        if (o.kind == 0) { const Obj& b = objs_[size_t(o.i)]; if (b.glow >= 0 && lampOn > 0) sprite(g, spr_, b.glow, b.p.x, b.p.y, Col{}.alpha(lampOn)); }
        else if (o.kind == 2) {
            const Enemy& e = foes_[size_t(o.i)]; float up; int f = enemyPose(e, up); Vec2 q = mix(e.pp, e.p, al); float a = 1 - clamp01(e.dead / .3f), L = up + e.dead * 30;
            if (e.flash > 0) sprite(g, spr_, e.bat ? batW_[f] : ghostW_, q.x, q.y, Col{}.alpha(.85f * a), L);
            else sprite(g, spr_, e.bat ? batE_[f] : ghostE_, q.x, q.y, Col{}.alpha(a), L);
        } else if (o.kind == 3 && heroOn) {
            const Col w = Col{1, .95f, .84f, 1}.alpha(1 - fall); const bool onMove = mode_ == Mode::Attack && (speed_ > 0 || atk_ == 7);
            if (onMove) sprite(g, heroSh_, weaponLayer('A', true), hp.x, hp.y, w);
            sprite(g, heroSh_, heroSprite(true), hp.x, hp.y, w);
            if (onMove) sprite(g, heroSh_, weaponLayer('B', true), hp.x, hp.y, w);
        }
    }
    auto dot = [&](float x, float y, float w, float h, Col c) { g.fill({std::round(x * k) - v_.camPx.x, std::round(y * k) - v_.camPx.y, w * k, h * k}, c); };
    // здоров'я видно лише в зачепленого ворога
    for (const Enemy& e : foes_) if (e.show > 0 && e.dead <= 0) {
        // смужка кріпиться до самого спрайта: та сама точка, той самий підйом, той самий крок у пікселях екрана
        float up; enemyPose(e, up); Vec2 q = mix(e.pp, e.p, al); q.x = std::round(q.x * k) / k; q.y = std::round((q.y - up) * k) / k;
        float x = q.x - 8, y = q.y - (e.bat ? 14 : 15), w = std::round(16 * clamp01(e.hp / e.maxHp)), a = clamp01(e.show);
        dot(x - 1, y - 1, 18, 4, pal::ink.alpha(.85f * a)); dot(x, y, w, 1, hex(0xd8574c, a)); dot(x, y + 1, w, 1, hex(0x8a2c34, a));
    }
    // куточки навколо речі, яку можна взяти
    if (nearKind_ != Near::None) {
        Vec2 q = nearKind_ == Near::Crow ? Vec2{crow_.x + 1, crow_.y - 35} : nearKind_ == Near::Pumpkin ? plots_[size_t(near_)].p : objs_[size_t(near_)].p + Vec2{0, 4}; float x = q.x - 12, y = q.y - 19;
        for (int i = 0; i < 4; ++i) { bool rx = i & 1, by = i & 2; float X = rx ? x + 22 : x, Y = by ? y + 19 : y; dot(X, Y, 2, 1, pal::amber); dot(rx ? X + 1 : X, by ? Y - 1 : Y, 1, 2, pal::amber); }
    }
    g.draw(vig_, {0, 0, float(vig_.w), float(vig_.h)}, {0, 0, float(W), float(H)}, Col{}.alpha(.35f + .65f * dark));
    if (fall > 0) { float f = modeT_ > 1.9f ? 1.f : clamp01((modeT_ - 1.1f) / .7f); g.fill({0, 0, float(W), float(H)}, hex(0x07060b, f)); }
}
void World::drawHero(Gfx& g, float x, float y, int k, int dir, float t) {
    bool blink = std::fmod(t, BLINK) > BLINK - BLINK_LEN; int f = 0; float m = std::fmod(t * 1000, 1440.f); while (f < 3 && m >= T_IDLE[f]) m -= T_IDLE[f++];
    int id = heroSh_.id(std::string("idle_") + "dlru"[dir] + std::to_string(blink ? 4 : f)); if (id < 0) return;
    const Spr& r = heroSh_.at(id); g.draw(heroSh_.tex, {float(r.x), float(r.y), float(r.w), float(r.h)}, {std::round(x) - r.fx * k, std::round(y) - r.fy * k, float(r.w * k), float(r.h * k)});
}
// ---- збереження
static std::string saveFile() { return plat::saveDir() + "hra.txt"; }
bool World::hasSave() { return plat::readText(saveFile()).rfind("v 2", 0) == 0; }
std::string World::saveTitle() {
    std::istringstream f(plat::readText(saveFile())); std::string line, k, n; int date = 13; float t;
    while (std::getline(f, line)) { std::istringstream l(line); l >> k; if (k == "day") l >> t >> date; else if (k == "name") { std::getline(l, n); } }
    return (n.size() > 1 ? n.substr(1) + ". " : std::string()) + "Осінь, " + std::to_string(date);
}
void World::newGame(const std::string& n) {
    name = n; hearts = 5; stamina = 1; coins = 0; sel = 0; lantern = false; marked = false; crowTalks = 0; day = {}; dayDone_ = day.date; noteT = 0;
    slots = {}; int i = 0;
    for (Stack s : {Stack{Can, 1}, {Hoe, 1}, {Axe, 1}, {Scythe, 1}, {Seeds, 12}, {Pumpkin, 4}, {Bread, 2}, {Sword, 1}, {Greatsword, 1}, {Dagger, 1}, {Spear, 1}, {Hammer, 1}, {Bow, 1}, {Potion, 3}, {Lantern, 1}}) slots[size_t(i++)] = s;
    p_ = pp_ = start_; mode_ = Mode::Move; dir_ = Down; face_ = {0, 1}; inv_ = 0; knock_ = {}; speed_ = 0; arrows_.clear();
    for (size_t q = 0; q < plots_.size(); ++q) plots_[q] = plots0_[q];
    for (Obj& o : objs_) o.left = 3;
    for (Enemy& e : foes_) { e.p = e.pp = e.home; e.hp = e.maxHp; e.dead = e.show = e.flash = e.stun = 0; e.v = {}; }
}
bool World::save() const {
    std::ostringstream o;
    o << "v 2\nname " << name << "\nhero " << p_.x << ' ' << p_.y << "\nhearts " << hearts << "\nstamina " << stamina << "\nday " << day.t << ' ' << day.date << "\nsel " << sel << "\ncoins " << coins << "\nlantern " << lantern
      << "\nmark " << marked << ' ' << mark.x << ' ' << mark.y << "\ncrow " << crowTalks;
    for (int i = 0; i < SLOTS; ++i) if (!slots[size_t(i)].empty()) o << "\nslot " << i << ' ' << slots[size_t(i)].item << ' ' << slots[size_t(i)].n;
    for (const Plot& p : plots_) o << "\nplot " << p.state << ' ' << p.wet << ' ' << p.t;
    for (size_t i = 0; i < objs_.size(); ++i) if (objs_[i].kind && objs_[i].left < 3) o << "\nleft " << i << ' ' << objs_[i].left;
    o << "\n";
    return plat::writeText(saveFile(), o.str());
}
bool World::restore() {
    if (!hasSave()) return false;
    newGame(""); slots = {};
    std::istringstream f(plat::readText(saveFile()));
    std::string line, k; size_t n = 0;
    while (std::getline(f, line)) {
        std::istringstream l(line); l >> k;
        if (k == "name") { std::getline(l, name); if (!name.empty()) name.erase(0, 1); }
        else if (k == "hero") { Vec2 p; if (l >> p.x >> p.y && walk_.has(p)) p_ = pp_ = p; }
        else if (k == "hearts") { l >> hearts; hearts = std::clamp(hearts, 1, 5); }
        else if (k == "stamina") { l >> stamina; stamina = clamp01(stamina); }
        else if (k == "day") { l >> day.t >> day.date; if (!(day.t >= 0 && day.t < DayNight::TOTAL)) day.t = 0; dayDone_ = day.date; }
        else if (k == "sel") { l >> sel; sel = std::clamp(sel, 0, BELT - 1); }
        else if (k == "coins") l >> coins;
        else if (k == "lantern") l >> lantern;
        else if (k == "mark") l >> marked >> mark.x >> mark.y;
        else if (k == "crow") l >> crowTalks;
        else if (k == "slot") { int i, it, c; if (l >> i >> it >> c && i >= 0 && i < SLOTS && it > 0 && it < ITEM_KINDS && c > 0) slots[size_t(i)] = {it, std::min(c, 999)}; }
        else if (k == "plot" && n < plots_.size()) { Plot& p = plots_[n++]; int s = p.state; if (l >> s >> p.wet >> p.t) p.state = std::clamp(s, 0, 5); }
        else if (k == "left") { size_t i; int v; if (l >> i >> v && i < objs_.size()) objs_[i].left = std::clamp(v, 0, 3); }
    }
    return true;
}
