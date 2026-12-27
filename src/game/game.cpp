#include "game.h"
#include "../platform/platform.h"
#include <cstdio>

static const Col DIMMED{.72f, .73f, .74f, 1};

bool Game::init(void* r) {
    g_.init(r); set_.load(); plat::setFps(set_.fps);
    if (!ui_.init(g_) || !world_.load(g_)) return false;
    f_.reserve(16);
    snd_.init(); snd_.volumes(set_.music, set_.sounds);
    hasSave_ = World::hasSave(); if (hasSave_) saveTitle_ = World::saveTitle();
    return true;
}
void Game::background(bool on) {
    snd_.sleep(on);
    if (on) { if (scr_ != Screen::Menu && scr_ != Screen::Choose) world_.save(); set_.save(); if (scr_ == Screen::Play) open(Screen::Pause); f_.clear(); stick_ = {}; }
    last_ = 0;
}
void Game::open(Screen s) {
    if (s == Screen::Pause) back_ = scr_ == Screen::Menu ? Screen::Menu : Screen::Play;
    if (scr_ == Screen::Pause) { set_.save(); }
    if (s == Screen::Menu) { hasSave_ = World::hasSave(); if (hasSave_) saveTitle_ = World::saveTitle(); }
    if (s != Screen::Choose && typing_) { typing_ = false; plat::keyboard(false); }
    if (s == Screen::Play || s == Screen::Menu) ui_.dropPictures();
    if (s != Screen::Menu && s != Screen::Choose && s != Screen::Pause) { g_.free(menuBg_); g_.free(chooseBg_); }
    scr_ = s; stick_ = {}; held_ = false; dragFrom_ = -1; noteT_ = 0;
    useNow_ = dashNow_ = handNow_ = false;
    f_.clear();   // дотик, що відкрив екран, більше нічого не натискає
}
void Game::play() { if (!world_.restore()) world_.newGame(""); open(Screen::Play); }
void Game::buzz(int h) { if (h && set_.haptics) plat::haptic(h == 1 ? plat::Haptic::Light : h == 2 ? plat::Haptic::Medium : plat::Haptic::Heavy); }
void Game::keys(Vec2 m, bool u, bool d, bool h) { keyMove_ = m; useNow_ |= u && !keyHeld_; keyHeld_ = u; dashNow_ |= d; handNow_ |= h; }

void Game::layout() {
    static const float SZ[3] = {.9f, 1, 1.12f};
    Layout& l = l_;
    l.uiK = (plat::tablet() ? 1.25f : 1.f) * SZ[set_.buttonSize];
    float s = plat::pointScale() * l.uiK;
    ui_.setScale(s);
    plat::Insets in = plat::safeArea();
    l.W = W_ / s; l.H = H_ / s;
    l.L = std::max(in.l / l.uiK, 16.f); l.R = l.W - std::max(in.r / l.uiK, 16.f);
    l.T = std::max(in.t / l.uiK, in.l > 0 ? 0.f : 6.f); l.B = l.H - std::max(in.b / l.uiK, 12.f);
    auto X = [&](float x) { return set_.leftHanded ? l.L + l.R - x : x; };
    l.stickR = 54; l.stick = {X(l.L + 73), l.B - 68};
    l.main = {X(l.R - 49), l.B - 52}; l.dash = {X(l.R - 127), l.B - 32}; l.hand = {X(l.R - 109), l.B - 102}; l.bag = {X(l.R - 45), l.B - 134};
    l.rTop = std::max(22.f, 22 / l.uiK);   // не менше 44 pt навіть із малими кнопками
    l.pause = {l.R - l.rTop, l.T + 36}; l.map = {l.pause.x - 2 * l.rTop - 2, l.T + 36};
    // пояс по центру; на вузькому екрані комірки трохи менші
    float a = (set_.leftHanded ? l.dash.x + 28 : l.stick.x + l.stickR) + 8, b = (set_.leftHanded ? l.stick.x - l.stickR : l.dash.x - 28) - 8;
    l.cell = std::clamp((b - a - 16) / float(World::BELT), 36.f, 48.f);
    float w = l.cell * float(World::BELT) + 16, x = std::clamp(l.W / 2 - w / 2, a, std::max(a, b - w));
    l.belt = {x, l.B - 48, w, 46};
}
void Game::touch(long long id, Phase ph, float xp, float yp) {
    if (ui_.scale() <= 0) return;
    Vec2 p{xp / ui_.scale(), yp / ui_.scale()};
    if (ph == Phase::Begin) { if (f_.size() < 10) f_.push_back({id, p, p, true, false, None}); return; }
    for (Finger& f : f_) if (f.id == id && !f.released) { f.p = p; if (ph == Phase::End) f.released = true; return; }
}
static bool in(Vec2 p, Vec2 c, float r) { return (p - c).len() <= r; }
void Game::handleHud() {
    const Layout& l = l_;
    stick_ = {}; held_ = keyHeld_;
    float want[8] = {};
    for (Finger& f : f_) {
        if (f.pressed) {
            // зони дотику трохи ширші за кнопки; якщо перетинаються, виграє ближча
            struct Z { Owner o; Vec2 c; float r; } z[] = {{Main, l.main, 42}, {DashB, l.dash, 28}, {HandB, l.hand, 28}, {BagB, l.bag, 28}, {MapB, l.map, l.rTop}, {PauseB, l.pause, l.rTop}, {Stick, l.stick, l.stickR + 22}};
            float best = 9; f.owner = None;
            for (auto& q : z) { float d = (f.p - q.c).len() - q.r; if (d < best && d < 8) { best = d; f.owner = q.o; } }
            if (f.owner == None || best > 0) if (Rf r{l.belt.x, l.belt.y - 8, l.belt.w, l.belt.h + 16}; r.has(f.p)) {
                f.owner = BeltB; int i = std::clamp(int((f.p.x - l.belt.x - 8) / l.cell), 0, World::BELT - 1);
                if (i != world_.sel) { world_.sel = i; buzz(1); snd_.play(Snd::Tap, .6f); }
            }
            if (f.owner == Main) useNow_ = true;
            if (f.owner == DashB) dashNow_ = true;
            if (f.owner == HandB) handNow_ = true;
        }
        if (f.owner == Stick) { Vec2 d = f.p - l.stick; float n = d.len(), k = n / (l.stickR * .72f); if (n > 4) stick_ = d * (std::min(1.f, k) / n); }
        if (f.owner == Main) held_ = true;
        if (f.owner > None && f.owner < 8) want[f.owner] = 1;
        if (f.released) {
            if (f.owner == PauseB && in(f.p, l.pause, l.rTop + 12)) { buzz(1); snd_.play(Snd::Tap); open(Screen::Pause); return; }
            if (f.owner == MapB && in(f.p, l.map, l.rTop + 12)) { snd_.play(Snd::Tap); open(Screen::Map); return; }
            if (f.owner == BagB && in(f.p, l.bag, 40)) { snd_.play(Snd::Tap); open(Screen::Bag); return; }
        }
    }
    for (int i = 0; i < 8; ++i) press_[i] += (want[i] - press_[i]) * std::min(1.f, uiDt_ * (want[i] > press_[i] ? 40 : 12));
}
// ---- кадр
void Game::frame(double now) {
    double t0 = plat::now();
    int w, h; g_.size(w, h);
    if (w < 16 || h < 16) return;
    if (w != W_ || h != H_) {
        W_ = w; H_ = h;
    }
    float dt = last_ > 0 ? float(now - last_) : 1 / 60.f, raw = dt;
    last_ = now;
    // системний годинник трохи тремтить: якщо крок майже рівний 1/60 чи 1/120, беремо рівний
    for (float n : {1 / 120.f, 1 / 60.f}) if (std::abs(dt - n) < n * .2f) dt = n;
    dt = std::min(dt, .1f); uiDt_ = dt;
    layout();
    time_ += dt;
    if (scr_ == Screen::Play) {
        handleHud();
        acc_ += dt; const float S = 1 / 60.f;
        Actions a; a.move = stick_.len() > .02f ? stick_ : keyMove_; a.use = useNow_; a.dash = dashNow_; a.hand = handNow_; a.useHeld = held_;
        while (acc_ >= S - 1e-5f) { world_.step(a, S); acc_ = std::max(0.f, acc_ - S); a.use = a.dash = a.hand = false; useNow_ = dashNow_ = handNow_ = false; }
        buzz(world_.hapticQueue); world_.hapticQueue = 0;
        for (auto& q : world_.sounds) snd_.play(q.first, q.second, .94f + .12f * std::fmod(time_ * 7.3f, 1.f));   // легка різниця висоти, щоб не набридало
        world_.sounds.clear();
        if (world_.talkWanted) { world_.talkWanted = false; talkTo(world_.crowTalks++ && world_.marked ? "znovu" : "start"); }
    }
    const bool outside = scr_ == Screen::Menu || scr_ == Screen::Choose || (scr_ == Screen::Pause && back_ == Screen::Menu);
    snd_.scene(outside ? 1 : world_.day.dark(), scr_ == Screen::Play || scr_ == Screen::Talk ? 1.f : .45f);
    if (noDraw) { for (Finger& f : f_) f.pressed = false; f_.erase(std::remove_if(f_.begin(), f_.end(), [](const Finger& f) { return f.released; }), f_.end()); return; }
    // розмова підіймає камеру, щоб вікно не закривало героя
    world_.viewY += ((scr_ == Screen::Talk ? .36f : .46f) - world_.viewY) * std::min(1.f, dt * 9);
    g_.drawCalls = 0;
    if (!outside) world_.draw(g_, W_, H_, scr_ == Screen::Play ? clamp01(acc_ * 60) : 1);
    noteT_ = std::max(0.f, noteT_ - dt);
    if (scr_ == Screen::Play) {
        drawHud();
        if (set_.stats) drawStats();
    } else if (scr_ == Screen::Menu) drawMenu();
    else if (scr_ == Screen::Choose) drawChoose();
    else if (scr_ == Screen::Talk) drawTalk();
    else {
        if (outside) { int k; Vec2 at; backdrop(menuBg_, "pictures/menu.png", .72f, 1, k, at); }
        g_.fill({0, 0, float(W_), float(H_)}, pal::ink.alpha(.72f));   // світ просто темніє, без розмиття
        if (scr_ == Screen::Pause) drawPause(); else if (scr_ == Screen::Bag) drawBag(); else drawMap();
    }
    for (Finger& f : f_) f.pressed = false;
    f_.erase(std::remove_if(f_.begin(), f_.end(), [](const Finger& f) { return f.released; }), f_.end());

    work_[head_] = float((plat::now() - t0) * 1000); gap_[head_] = raw * 1000; head_ = (head_ + 1) % 120;
    ++frames_; statT_ += raw;
    if (statT_ >= .5f) {
        shownFps_ = int(std::lround(frames_ / statT_)); int n = std::min(frames_, 120); float m = 0;
        for (int i = 1; i <= n; ++i) m += work_[(head_ + 120 - i) % 120];
        shownMs_ = m / n; shownMb_ = plat::memoryMB(); frames_ = 0; statT_ = 0;
    }
}
// ---- екран гри
void Game::drawHud() {
    const Layout& l = l_; const float D = .30f + .45f * set_.opacity;
    for (int i = 0; i < 5; ++i) ui_.icon(i < world_.hearts ? "sertse" : "sertse_porozhnie", {l.L + 15 + i * 24, l.T + 31}, .86f, {}, true);
    ui_.round({l.L + 4, l.T + 45, 118, 6}, 3, pal::ink.alpha(.85f));
    if (float w = 116 * world_.stamina; w > 1) { ui_.round({l.L + 5, l.T + 46, w, 4}, 2, pal::stamina); if (w > 5) ui_.rect({l.L + 7, l.T + 46.6f, w - 4, 1.1f}, pal::staminaHi.alpha(.8f)); }
    float tr = l.map.x - l.rTop - 17;
    int mn = world_.day.minutes(); char ck[16]; std::snprintf(ck, sizeof ck, "%02d:%02d", mn / 60, mn / 10 % 6 * 10);
    ui_.text(ck, {tr - 26, l.T + 34}, 21, pal::bone, Al::Right, true, true);
    ui_.icon(mn >= 420 && mn < 1140 ? "sontse" : "misiats", {tr - 9, l.T + 27}, 1, {}, true);
    ui_.text("Осінь, " + std::to_string(world_.day.date), {tr, l.T + 53}, 15.5f, pal::dim, Al::Right, true, true);
    ui_.disc(l.map, l.rTop, D - .05f, press_[MapB]); ui_.icon("mapa", l.map, .5f);
    ui_.disc(l.pause, l.rTop, D - .05f, press_[PauseB]); ui_.icon("pauza", l.pause, 1, pal::bone);
    // пояс
    ui_.panel(l.belt, 11, D + .07f);
    for (int i = 0; i < World::BELT; ++i) {
        bool on = i == world_.sel; Vec2 c{l.belt.x + 8 + l.cell * (i + .5f), l.belt.y + 22 - (on ? 6.f : 0.f)};
        const Stack& st = world_.slots[size_t(i)]; const ItemInfo& in = info(st.item);
        float fit = std::min(1.f, l.cell / 46);
        if (!st.empty()) ui_.icon(in.icon, c, in.k * fit * (on ? 1.08f : 1.f), on ? Col{} : DIMMED, on);
        if (on) ui_.round({c.x - 11, l.belt.y + 41.5f, 22, 2.4f}, 1.2f, pal::amber);
        if (!st.empty() && in.stack) ui_.text(std::to_string(st.n), {c.x + l.cell / 2 - 4, l.belt.y + 40.5f}, 15, pal::bone, Al::Right, true, false, 1.6f);
    }
    // джойстик
    ui_.disc(l.stick, l.stickR, D - .11f);
    int act = -1;
    if (stick_.len() > .12f) act = std::abs(stick_.x) > std::abs(stick_.y) ? (stick_.x > 0 ? 1 : 3) : (stick_.y > 0 ? 2 : 0);
    static const Vec2 DV[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    for (int i = 0; i < 4; ++i) ui_.icon("strilka", l.stick + DV[i] * 41.7f, 1, i == act ? pal::bone : pal::dim.alpha(.55f), false, i);
    ui_.disc(l.stick + stick_ * 14, 23, D + .11f);
    // дії
    ui_.disc(l.main, 42, D, press_[Main]); if (world_.cur() != Nothing) ui_.icon(info(world_.cur()).icon, l.main + Vec2{1, 0}, info(world_.cur()).k * 1.42f, world_.cur() == Lantern && !world_.lantern ? DIMMED : Col{}, true);
    ui_.disc(l.dash, 28, D - .05f, press_[DashB]);
    bool can = world_.stamina >= .18f;
    ui_.icon("ryvok1", l.dash, 1, pal::dim.alpha(can ? .75f : .3f)); ui_.icon("ryvok2", l.dash, 1, pal::bone.alpha(can ? 1.f : .4f));
    bool near = world_.handReady();
    ui_.disc(l.hand, 28, D - .05f, press_[HandB]); ui_.icon("ruka", l.hand, .66f, near ? Col{} : DIMMED.alpha(.8f), near);
    if (near) ui_.ring(l.hand, 27.6f, 2, pal::amber);
    ui_.disc(l.bag, 28, D - .05f, press_[BagB]); ui_.icon("sumka", l.bag + Vec2{0, -1}, .72f, {}, true);
    // коротке повідомлення над поясом
    float t = std::max(noteT_, world_.noteT); const std::string& s = noteT_ > world_.noteT ? note_ : world_.note;
    if (t > 0) { float a = clamp01(t / .35f), w = ui_.width(s, 18) + 28; ui_.round({l.W / 2 - w / 2, l.belt.y - 42, w, 30}, 10, pal::ink.alpha(.62f * a)); ui_.text(s, {l.W / 2, l.belt.y - 21}, 18, pal::bone.alpha(a), Al::Center); }
}
void Game::drawStats() {
    float x = l_.L + 4, y = l_.T + 61, w = 132, h = 78; char b[32];
    ui_.panel({x, y, w, h}, 11, .62f);
    std::string f = std::to_string(shownFps_);
    ui_.text(f, {x + 10, y + 24}, 21, pal::bone, Al::Left, true); ui_.text("к/с", {x + 14 + ui_.width(f, 21, true), y + 24}, 14, pal::dim);
    std::snprintf(b, sizeof b, "%.1f мс", shownMs_); for (char* c = b; *c; ++c) if (*c == '.') *c = ',';
    ui_.text(b, {x + w - 10, y + 24}, 15, pal::bone, Al::Right);
    const int n = 28; float bud = 1000.f / set_.fps, bw = (w - 20) / n, base = y + 53, k = 14 / bud;
    for (int i = 0; i < n; ++i) {
        int q = (head_ + 120 - n + i) % 120; bool late = gap_[q] > bud * 1.5f || work_[q] > bud; float v = std::min(late ? std::max(gap_[q], work_[q]) : work_[q], bud * 1.4f);
        float bh = std::max(1.f, v * k); ui_.rect({x + 10 + i * bw, base - bh, bw - 1.2f, bh}, late ? pal::slow : pal::bone.alpha(.62f));
    }
    for (float q = x + 10; q < x + w - 10; q += 5) ui_.rect({q, base - bud * k, 2, .8f}, pal::bone.alpha(.4f));
    ui_.text("Пам’ять", {x + 10, y + 69}, 13, pal::dim); std::snprintf(b, sizeof b, "%.0f МБ", shownMb_); ui_.text(b, {x + w - 10, y + 69}, 13, pal::bone, Al::Right);
}
// ---- пауза й налаштування
bool Game::tap(Rf r) { for (Finger& f : f_) if (f.released && f.owner == None && r.has(f.p) && r.has(f.start)) { buzz(1); snd_.play(Snd::Tap); return true; } return false; }
float Game::slider(int id, Rf r, float v) {
    for (Finger& f : f_) {
        if (f.pressed && Rf{r.x - 16, r.y - 22, r.w + 32, 44}.has(f.p)) f.owner = Slider0 + id;
        if (f.owner == Slider0 + id) v = clamp01((f.p.x - r.x) / r.w);
    }
    ui_.round({r.x, r.y - 2.5f, r.w, 5}, 2.5f, pal::bone.alpha(.18f));
    if (v > .02f) ui_.round({r.x, r.y - 2.5f, r.w * v, 5}, 2.5f, pal::bone);
    ui_.circle({r.x + r.w * v, r.y + 1.5f}, 11.5f, hex(0x07060b, .35f)); ui_.circle({r.x + r.w * v, r.y}, 11, pal::bone);
    return v;
}
void Game::toggle(Vec2 c, bool on) { ui_.round({c.x - 26, c.y - 14, 52, 28}, 14, on ? pal::amber : pal::bone.alpha(.18f)); ui_.circle({c.x + (on ? 12.f : -12.f), c.y}, 11, on ? pal::onAmber : pal::bone); }
int Game::segments(float right, float cy, const std::vector<std::pair<const char*, float>>& it, int on) {
    float w = 0; for (auto& i : it) w += i.second;
    // на вузькому екрані кнопки трохи вужчі, щоб не наїхати на назву
    const float room = std::max(120.f, l_.R - l_.L - 8 - 236 - 40 - 140), q = back_ == Screen::Menu ? 1.f : std::min(1.f, room / w); w *= q;
    float x = right - w; int res = on;
    ui_.round({x, cy - 22, w, 44}, 10, pal::bone.alpha(.08f));
    for (size_t j = 0; j < it.size(); ++j) {
        const float sw = it[j].second * q; bool s = int(j) == on; if (s) ui_.round({x + 2, cy - 20, sw - 4, 40}, 8, pal::bone);
        fitText(it[j].first, {x + sw / 2, cy + 6}, 18, sw - 10, s ? hex(0x1a1620) : pal::bone, Al::Center, s);
        if (tap({x, cy - 22, sw, 44})) res = int(j);
        x += sw;
    }
    return res;
}
void Game::drawPause() {
    const Layout& l = l_;
    float X = l.L + 4;
    ui_.text(back_ == Screen::Menu ? "Налаштування" : "Пауза", {X, l.T + 46}, 31, pal::bone, Al::Left, true, true);
    ui_.disc(l.pause, l.rTop, .5f); ui_.icon("khrest", l.pause, 1, pal::bone);
    if (tap({l.pause.x - 26, l.pause.y - 26, 52, 52})) { open(back_); return; }
    static const char* M[4] = {"Продовжити", "Налаштування", "Зберегти гру", "Головне меню"};
    float top = l.T + 78, step = std::min(58.f, (l.B - top - 4) / 4);
    if (back_ != Screen::Menu) for (int i = 0; i < 4; ++i) {
        float y = top + i * step; bool on = i == 1;
        if (on) { ui_.round({X, y, 216, 52}, 10, pal::ink.alpha(.7f)); ui_.round({X, y + 12, 2.8f, 28}, 1.4f, pal::amber); }
        ui_.text(M[i], {X + 18, y + 34}, 25, on ? pal::bone : pal::menu, Al::Left, on);
        if (tap({X, y, 216, 52})) {
            if (i == 0) { open(back_); return; }
            if (i == 2) toast(world_.save() ? "Гру збережено" : "Не вдалося зберегти");
            if (i == 3) { world_.save(); open(Screen::Menu); return; }
        }
    }
    float px = back_ == Screen::Menu ? X : X + 236, pr = l.R - 4, py = l.T + 66; Rf p{px, py, pr - px, std::max(l.B - 2 - py, 270.f)};
    if (p.h > 304) p.h = 304;
    ui_.panel(p, 14, .6f);
    float a = p.x + 20, b = p.x + p.w - 20, tw = (b - a) / 3; static const char* TB[3] = {"Екран", "Звук", "Кнопки"};
    for (int i = 0; i < 3; ++i) {
        float cx = a + tw * (i + .5f); bool on = i == tab;
        ui_.text(TB[i], {cx, p.y + 33}, 20, on ? pal::bone : pal::dim, Al::Center, on);
        if (on) ui_.round({cx - 24, p.y + 47.6f, 48, 2.4f}, 1.2f, pal::amber);
        if (tap({a + tw * i, p.y + 4, tw, 46})) tab = i;
    }
    ui_.rect({a, p.y + 49.5f, b - a, 1}, pal::bone.alpha(.12f));
    float rh = std::min(72.f, (p.h - 62) / 3), y0 = p.y + 58, R = b - 4;
    auto row = [&](int i, const char* t, const char* sub = nullptr) {
        float c = y0 + rh * (i + .5f);
        if (i) ui_.rect({a, y0 + rh * i, b - a, 1}, pal::bone.alpha(.08f));
        ui_.text(t, {a, sub ? c - 3 : c + 6.5f}, 20, pal::bone); if (sub) fitText(sub, {a, c + 18}, 16, b - a - 160, pal::dim);
        return c;
    };
    auto flip = [&](float c, bool v) { toggle({R - 26, c}, v); return tap({R - 70, c - 24, 74, 48}) ? !v : v; };
    float sw = std::min(206.f, (b - a) * .45f);
    if (tab == 0) {
        if (plat::maxHz() >= 100) {
            float c = row(0, "Кадри за секунду", "120 плавніше, але батарея сідає швидше"); int s = segments(R, c, {{"60", 72.f}, {"120", 72.f}}, set_.fps == 120);
            if ((s == 1) != (set_.fps == 120)) { set_.fps = s ? 120 : 60; plat::setFps(set_.fps); }
        } else { float c = row(0, "Кадри за секунду", "Цей екран показує до 60"); segments(R, c, {{"60", 72.f}}, 0); }
        set_.stats = flip(row(1, "Статистика", "Кадри, час кадру й пам’ять під час гри"), set_.stats);
    } else if (tab == 1) {
        set_.music = slider(0, {R - sw, row(0, "Музика"), sw, 0}, set_.music); set_.sounds = slider(1, {R - sw, row(1, "Звуки"), sw, 0}, set_.sounds);
        snd_.volumes(set_.music, set_.sounds);
        set_.haptics = flip(row(2, "Вібрація"), set_.haptics);
    } else {
        set_.buttonSize = segments(R, row(0, "Розмір кнопок"), {{"Малі", 72.f}, {"Звичайні", 102.f}, {"Великі", 81.f}}, set_.buttonSize);
        set_.opacity = slider(2, {R - sw, row(1, "Непрозорість кнопок"), sw, 0}, set_.opacity); set_.leftHanded = flip(row(2, "Для лівої руки"), set_.leftHanded);
    }
    if (noteT_ > 0) ui_.text(note_, {X, top + 4 * step + 14}, 18, pal::amber.alpha(clamp01(noteT_ / .35f)));
}
