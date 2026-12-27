// Екрани поверх двигуна: головне меню, вибір героя, сумка, мапа, розмова.
#include "../platform/platform.h"
#include "game.h"
#include <sstream>

void Game::fitText(const std::string& t, Vec2 p, float size, float maxW, Col c, Al al, bool bold) {
    float w = ui_.width(t, size, bold); if (w > maxW && w > 0) size = std::max(11.f, std::floor(size * maxW / w * 2) / 2);
    ui_.text(t, p, size, c, al, bold);
}
void Game::button(Rf r, const char* t, bool main) {
    bool down = false; for (Finger& f : f_) down |= f.owner == None && r.has(f.p) && r.has(f.start);
    if (main) ui_.round(r, 10, down ? hex(0xe5ad4c) : pal::amber); else { ui_.round(r, 10, (down ? pal::cellOn : pal::cell).alpha(.92f)); ui_.frame(r, 10, 1.1f, pal::bone.alpha(.28f)); }
    fitText(t, {r.x + r.w / 2, r.y + r.h / 2 + 6.4f}, 19, r.w - 14, main ? pal::onAmber : pal::bone, Al::Center, main);
}
void Game::closeX(Screen to) {
    ui_.disc(l_.pause, l_.rTop, .5f); ui_.icon("khrest", l_.pause, 1, pal::bone);
    if (tap({l_.pause.x - 26, l_.pause.y - 26, 52, 52})) open(to);
}
// Піксельний фон: найменше ціле збільшення, що закриває екран; fx, fy — яку частину лишити видимою
void Game::backdrop(Tex& t, const char* file, float fx, float fy, int& k, Vec2& at) {
    if (!t) t = g_.load(file);
    k = std::max(1, std::max((W_ + t.w - 1) / std::max(1, t.w), (H_ + t.h - 1) / std::max(1, t.h)));
    at = {-std::round((t.w * k - W_) * fx), -std::round((t.h * k - H_) * fy)};
    g_.draw(t, {0, 0, float(t.w), float(t.h)}, {at.x, at.y, float(t.w * k), float(t.h * k)}, {}, Blend::None);
}
// ---- головне меню
void Game::drawMenu() {
    int k; Vec2 at; backdrop(menuBg_, "pictures/menu.png", .72f, 1, k, at);
    const Layout& l = l_; float X = l.L + 4, top = l.T + std::max(26.f, (l.H - 330) * .45f);
    // цифри цього шрифту трохи нижчі за великі літери, тому в назві вони більші: висота виходить однакова
    ui_.text("GAME", {X, top + 48}, 50, pal::bone, Al::Left, true, true); ui_.text("01", {X + ui_.width("GAME ", 50, true), top + 48}, 54.2f, pal::bone, Al::Left, true, true);
    float y = top + 82; const float w = 252;
    auto item = [&](const char* t, const char* sub, bool on, float h) {
        Rf r{X, y, w, h};
        if (on) { ui_.round(r, 10, pal::ink.alpha(.62f)); ui_.round({X, y + 14, 2.8f, h - 28}, 1.4f, pal::amber); }
        ui_.text(t, {X + 18, y + (sub ? 31.f : h / 2 + 8)}, on ? 27 : 25, on ? pal::bone : pal::menu, Al::Left, on, !on);
        if (sub) fitText(sub, {X + 18, y + 53}, 17, w - 30, pal::dim);
        y += h; return tap(r);
    };
    if (hasSave_ && item("Продовжити", saveTitle_.c_str(), true, 66)) { play(); return; }
    y += hasSave_ ? 6 : 0;
    if (item("Нова гра", nullptr, !hasSave_, 52)) { typedName_.clear(); heroDir_ = 0; open(Screen::Choose); return; }
    if (item("Налаштування", nullptr, false, 52)) { open(Screen::Pause); return; }
}
// ---- вибір героя
void Game::typed(const std::string& t) {
    if (scr_ != Screen::Choose || !typing_) return;
    int n = 0; for (char c : typedName_) n += (c & 0xC0) != 0x80;
    for (size_t i = 0; i < t.size() && n < 14;) { size_t j = i + 1; while (j < t.size() && (t[j] & 0xC0) == 0x80) ++j; if (static_cast<unsigned char>(t[i]) >= 32) { typedName_.append(t, i, j - i); ++n; } i = j; }
}
void Game::backspace() { if (!typing_) return; while (!typedName_.empty() && (typedName_.back() & 0xC0) == 0x80) typedName_.pop_back(); if (!typedName_.empty()) typedName_.pop_back(); }
void Game::enter() { if (typing_) { typing_ = false; plat::keyboard(false); } }
void Game::drawChoose() {
    int k; Vec2 at; backdrop(chooseBg_, "pictures/vybir.png", .5f, 1, k, at);
    const Layout& l = l_;
    world_.drawHero(g_, at.x + 71 * k, at.y + 53 * k, k, "\0\1\3\2"[heroDir_ & 3], time_);   // по колу: вниз, вліво, вгору, вправо
    Vec2 bk{l.L + l.rTop, l.T + 36}; ui_.disc(bk, l.rTop, .5f); ui_.icon("nazad", bk + Vec2{-1, 0}, 1, pal::bone);
    if (tap({bk.x - 26, bk.y - 26, 52, 52})) { open(Screen::Menu); return; }
    ui_.text("Вибір героя", {l.L + 2 * l.rTop + 14, l.T + 46}, 31, pal::bone, Al::Left, true, true);
    float y = l.T + 66, h = std::min(304.f, l.B - 2 - y), cell = std::min(81.f, (h - 36) / 3);
    Rf a{l.L + 4, y, cell * 2 + 28, cell * 3 + 36}; ui_.panel(a, 12, .6f);
    for (int i = 0; i < 6; ++i) {
        Rf c{a.x + 10 + (i % 2) * (cell + 8), a.y + 10 + (i / 2) * (cell + 8), cell, cell}; ui_.round(c, 10, i ? pal::cell.alpha(.55f) : pal::cellOn.alpha(.95f)); ui_.frame(c, 10, i ? 1.f : 1.8f, i ? pal::bone.alpha(.12f) : pal::amber);
        if (!i) { int q = std::max(1, int(3 * ui_.scale())); world_.drawHero(g_, (c.x + c.w / 2) * ui_.scale(), (c.y + c.h - 2) * ui_.scale(), q > 1 ? std::max(1, int(c.h * ui_.scale() / 30)) : 1, 0, time_); }
    }
    // стрілки повертають героя
    float hx = (at.x + 71 * k) / ui_.scale(), hy = std::min(l.B - 30, (at.y + 53 * k) / ui_.scale()), gap = std::max(60.f, 11.f * k / ui_.scale() + 30);
    for (int s : {-1, 1}) { Vec2 c{hx + s * gap, hy}; ui_.disc(c, 24, .55f); ui_.icon("nazad", c + Vec2{float(s), 0}, 1, pal::bone, false, s < 0 ? 0 : 2); if (tap({c.x - 26, c.y - 26, 52, 52})) heroDir_ = (heroDir_ + (s < 0 ? 1 : 3)) % 4; }
    float pw = std::min(190.f, l.W * .3f); Rf p{l.R - 4 - pw, y, pw, h}; ui_.panel(p, 12, .6f);
    ui_.text("Мандрівник", {p.x + 16, y + 34}, 25, pal::bone, Al::Left, true);
    const char* T[3] = {"Чорний плащ, каптур", "і білі очі. Звідки", "прийшов, не каже."}; for (int i = 0; i < 3; ++i) fitText(T[i], {p.x + 16, y + 62 + i * 21}, 17.5f, pw - 28, pal::bone);
    float fy = std::min(y + 158, p.y + p.h - 112); Rf in{p.x + 12, fy, pw - 24, 44};
    ui_.text("Ім’я", {p.x + 16, fy - 8}, 16, pal::dim); ui_.round(in, 10, pal::ink.alpha(.75f)); ui_.frame(in, 10, typing_ ? 1.8f : 1.1f, typing_ ? pal::amber : pal::bone.alpha(.28f));
    fitText(typedName_.empty() ? "Введи ім’я" : typedName_, {in.x + 12, in.y + 28}, 19, in.w - 24, typedName_.empty() ? pal::dim : pal::bone);
    Rf go{p.x + 12, p.y + p.h - 56, pw - 24, 44};
    if (typing_) {   // клавіатура закриває низ, тому поле на час введення стоїть угорі
        g_.fill({0, 0, float(W_), float(H_)}, pal::ink.alpha(.8f)); Rf q{l.W / 2 - 170, l.T + 26, 340, 50}; ui_.text("Як звати героя?", {l.W / 2, l.T + 18}, 17, pal::dim, Al::Center); ui_.round(q, 12, pal::cell); ui_.frame(q, 12, 1.8f, pal::amber);
        fitText(typedName_ + (std::fmod(time_, 1.f) < .5f ? "|" : " "), {q.x + 16, q.y + 33}, 24, q.w - 120, pal::bone); Rf ok{q.x + q.w - 86, q.y + 4, 82, 42}; button(ok, "Готово", true);
        for (Finger& f : f_) if (f.released) { snd_.play(Snd::Tap); enter(); f_.clear(); break; }
        return;
    }
    if (tap(in)) { typing_ = true; plat::keyboard(true); return; }
    button(go, "Почати гру", true);
    if (hasSave_) fitText("Попередню гру буде замінено", {go.x + go.w / 2, go.y - 8}, 13, go.w, pal::dim, Al::Center);
    if (tap(go)) { world_.newGame(typedName_); world_.save(); open(Screen::Play); }
}
// ---- сумка
void Game::slot(int i, Rf r, bool on) {
    const Stack& s = world_.slots[size_t(i)]; const ItemInfo& in = info(s.item);
    ui_.round(r, 8, (on ? pal::cellOn : pal::cell).alpha(s.empty() ? .5f : .95f)); ui_.frame(r, 8, on ? 1.8f : 1.f, on ? pal::amber : pal::bone.alpha(.1f));
    if (s.empty() || i == dragFrom_) return;
    ui_.icon(in.icon, {r.x + r.w / 2, r.y + r.h / 2}, in.k * .96f * r.h / 50, {}, true);
    if (in.stack) ui_.text(std::to_string(s.n), {r.x + r.w - 5, r.y + r.h - 6}, 15, pal::bone, Al::Right, true, false, 1.6f);
}
void Game::drawBag() {
    const Layout& l = l_; const float s = ui_.scale();
    ui_.text("Сумка", {l.L + 4, l.T + 46}, 31, pal::bone, Al::Left, true, true);
    std::string c = std::to_string(world_.coins); float cx = l.pause.x - l.rTop - 26; ui_.text(c, {cx, l.T + 43}, 20, pal::bone, Al::Right, true); ui_.icon("moneta", {cx - ui_.width(c, 20, true) - 18, l.T + 36}, .46f, {}, true);
    float y = l.T + 66, by = l.belt.y - 8, h = std::min(by - 6 - y, 330.f), lw = 144, rw = std::min(216.f, l.W * .28f), x0 = l.L + 4, x1 = l.R - 4;
    // герой і одяг
    Rf a{x0, y, lw, h}; ui_.panel(a, 12, .6f); int k = std::max(1, int(std::min(4.f, (h - 128) / 28) * s));
    world_.drawHero(g_, (a.x + lw / 2) * s, (a.y + 12) * s + 27 * k, k, 0, time_);
    static const char* W[4] = {"kaptur", "plashch", "chobit", "kabluchka"};
    float ws = std::min(50.f, (h - 27 * k / s - 30) / 2); for (int i = 0; i < 4; ++i) { Rf r{a.x + lw / 2 - ws - 3 + (i % 2) * (ws + 6), a.y + h - 8 - (2 - i / 2) * (ws + 4) + 4, ws, ws}; ui_.round(r, 8, pal::cell.alpha(.95f)); ui_.frame(r, 8, 1, pal::bone.alpha(.1f)); ui_.icon(W[i], {r.x + ws / 2, r.y + ws / 2}, .64f * ws / 50, {}, true); }
    // комірки
    Rf m{a.x + lw + 12, y, x1 - rw - 12 - a.x - lw - 12, h}; ui_.panel(m, 12, .6f);
    float sx = (m.w - 14) / 6, sy = (h - 14) / 4, z = std::min({sx, sy, 57.f}) - 5; Rf R[World::SLOTS];
    for (int i = 0; i < World::BELT; ++i) R[i] = {l.belt.x + 8 + l.cell * i + 1, l.belt.y + 1, l.cell - 2, 44};
    for (int i = 0; i < World::BAG; ++i) R[World::BELT + i] = {m.x + 7 + sx * (i % 6) + (sx - z) / 2, y + 7 + sy * float(i / 6) + (sy - z) / 2, z, z};
    int over = -1; for (Finger& f : f_) for (int i = 0; i < World::SLOTS; ++i) if (R[i].has(f.p)) over = i;
    for (int i = World::BELT; i < World::SLOTS; ++i) slot(i, R[i], i == bagSel_ || (dragFrom_ >= 0 && i == over));
    ui_.panel(l.belt, 11, .62f);
    for (int i = 0; i < World::BELT; ++i) slot(i, R[i], i == bagSel_ || (dragFrom_ >= 0 && i == over));
    if (world_.sel < World::BELT) ui_.round({R[world_.sel].x + R[world_.sel].w / 2 - 11, l.belt.y + 44, 22, 2.4f}, 1.2f, pal::amber);
    // дотик вибирає, перетягування перекладає
    for (Finger& f : f_) {
        if (f.pressed) for (int i = 0; i < World::SLOTS; ++i) if (R[i].has(f.p)) { if (i != bagSel_) snd_.play(Snd::Tap, .6f); bagSel_ = i; if (!world_.slots[size_t(i)].empty()) f.owner = ItemDrag; }
        if (f.owner != ItemDrag) continue;
        if (dragFrom_ < 0 && (f.p - f.start).len() > 8) dragFrom_ = bagSel_;
        dragAt_ = f.p;
        if (f.released) {
            if (dragFrom_ >= 0 && over >= 0 && over != dragFrom_) {
                Stack &p = world_.slots[size_t(dragFrom_)], &q = world_.slots[size_t(over)];
                if (p.item == q.item && info(p.item).stack) { q.n += p.n; p = {}; } else std::swap(p, q);
                bagSel_ = over; buzz(1); snd_.play(Snd::Pick, .6f);
            }
            dragFrom_ = -1;
        }
    }
    // опис і дії
    Rf p{x1 - rw, y, rw, h}; ui_.panel(p, 12, .6f); Stack& st = world_.slots[size_t(bagSel_)]; const ItemInfo in = info(st.item);
    if (st.empty()) { ui_.text("Порожньо", {p.x + 16, y + 34}, 20, pal::dim); fitText("Перетягни сюди річ", {p.x + 16, y + 58}, 16, rw - 28, pal::dim); }
    else {
        ui_.icon(in.icon, {p.x + 40, y + 40}, in.k * 1.3f, {}, true); fitText(in.name, {p.x + 74, y + (in.stack ? 38.f : 47.f)}, 24, rw - 84, pal::bone, Al::Left, true);
        if (in.stack) ui_.text(std::to_string(st.n) + " шт.", {p.x + 74, y + 60}, 17, pal::dim);
        bool two = in.use || in.stack; float bh = 44, y2 = p.y + h - bh - 8, y1 = y2 - bh - 5, ty = y + 92, room = (two ? y1 : y2) - ty - 2, ls = std::min(21.f, room / 2.4f);
        for (int i = 0; i < 3; ++i) if (in.text[i][0]) fitText(in.text[i], {p.x + 16, ty + i * ls}, 17.5f, rw - 28, pal::bone);
        Rf b1{p.x + 12, two ? y1 : y2, rw - 24, bh}, b2{p.x + 12, y2, rw - 24, bh}; bool belt = bagSel_ < World::BELT;
        const char* t1 = in.use ? in.use : belt ? "У сумку" : "На пояс"; button(b1, t1, true);
        if (tap(b1)) {
            if (in.use) { world_.noteT = 0; world_.consume(bagSel_); if (world_.noteT > 0) { toast(world_.note); world_.noteT = 0; } for (auto& q : world_.sounds) snd_.play(q.first, q.second); world_.sounds.clear(); buzz(1); }
            else {
                int to = -1; if (belt) { for (int i = World::BELT; i < World::SLOTS && to < 0; ++i) if (world_.slots[size_t(i)].empty()) to = i; } else { to = world_.sel; for (int i = World::BELT - 1; i >= 0; --i) if (world_.slots[size_t(i)].empty()) to = i; }
                if (to < 0) toast("У сумці немає місця"); else { std::swap(world_.slots[size_t(bagSel_)], world_.slots[size_t(to)]); bagSel_ = to; if (to < World::BELT) world_.sel = to; snd_.play(Snd::Pick, .6f); }
            }
        } else if (two) { button(b2, "Викинути одну", false); if (tap(b2)) { if (--st.n <= 0) st = {}; snd_.play(Snd::Step2); } }
    }
    if (dragFrom_ >= 0) { const Stack& d = world_.slots[size_t(dragFrom_)]; ui_.icon(info(d.item).icon, dragAt_ + Vec2{0, -14}, info(d.item).k * 1.15f, {}, true); }
    if (noteT_ > 0) { float w = ui_.width(note_, 18) + 28; ui_.round({l.W / 2 - w / 2, l.T + 18, w, 32}, 10, pal::ink.alpha(.85f)); ui_.text(note_, {l.W / 2, l.T + 40}, 18, pal::amber, Al::Center); }
    closeX(Screen::Play);
}
// ---- мапа. Малюнок 500 × 304 показує світ від (160, 100), 0,735 пункта на піксель гри
void Game::drawMap() {
    const Layout& l = l_; float x0 = l.L + 4, y = l.T + 66, pw = std::min(214.f, l.W * .28f), hm = l.B - 2 - y, wm = l.R - 4 - pw - 12 - x0, k = std::min(wm / 500, hm / 304); Rf m{x0, y, 500 * k, 304 * k};
    ui_.text("Мапа", {x0, l.T + 46}, 31, pal::bone, Al::Left, true, true);
    ui_.picture("mapa", m); auto at = [&](Vec2 p) { return Vec2{m.x + (p.x - 160) * .735f * k, m.y + (p.y - 100) * .735f * k}; };
    struct Place { const char *name, *what; Vec2 p; float dy; }; static const Place P[4] = {{"Хутір", "Грядки й ворон", {574, 276}, 34}, {"Старий цвинтар", "Три розриті могили", {670, 190}, -44}, {"Грибна галявина", "Гриби біля дерев", {415, 440}, 26}, {"Західний ліхтар", "Кінець освітленої дороги", {352, 296}, 34}};
    const Col brown = hex(0x2f2014);
    for (const Place& q : P) { Vec2 c = at(q.p); float s = 17 * std::max(.8f, k); ui_.text(q.name, {c.x, c.y + q.dy * k}, s, brown, Al::Center, true, false, 1.7f, hex(0xdcc798)); }
    if (world_.marked) ui_.icon("tsil", at(world_.mark), 1);
    Vec2 h = at(world_.heroPos()); h.x = std::clamp(h.x, m.x + 14, m.x + m.w - 14); ui_.icon("mitka", h + Vec2{0, -13 + std::sin(time_ * 3) * 1.5f}, 1, {}, true);
    Rf p{l.R - 4 - pw, y, pw, m.h}; ui_.panel(p, 12, .6f); float rh = std::min(58.f, (p.h - 64) / 4); int here = -1; float bd = 90;
    for (int i = 0; i < 4; ++i) { float d = (P[i].p - world_.heroPos()).len(); if (d < bd) { bd = d; here = i; } }
    for (int i = 0; i < 4; ++i) {
        Rf r{p.x + 6, p.y + 6 + i * rh, pw - 12, rh - 3}; bool on = world_.marked && (world_.mark - P[i].p).len() < 2;
        if (on) { ui_.round(r, 9, pal::cellOn); ui_.round({r.x, r.y + 11, 2.6f, r.h - 22}, 1.3f, pal::amber); }
        fitText(P[i].name, {r.x + 15, r.y + r.h * .44f + 1}, 20, r.w - 24, pal::bone, Al::Left, true); fitText(i == here ? "Ти тут" : P[i].what, {r.x + 15, r.y + r.h * .44f + 20}, 16, r.w - 24, i == here ? pal::amber : pal::dim);
        if (tap(r)) { world_.mark = P[i].p; world_.marked = true; }
    }
    if (world_.marked) { Rf b{p.x + 12, p.y + p.h - 52, pw - 24, 44}; button(b, "Прибрати мітку", false); if (tap(b)) world_.marked = false; }
    closeX(Screen::Play);
}
// ---- розмова
void Game::talkTo(const std::string& id) {
    if (talk_.empty()) {
        std::istringstream f(plat::readText(plat::assetPath("dialogs/voron.txt"))); std::string s; auto trim = [](std::string t) { size_t a = t.find_first_not_of(" \t\r"), b = t.find_last_not_of(" \t\r"); return a == std::string::npos ? std::string() : t.substr(a, b - a + 1); };
        while (std::getline(f, s)) {
            s = trim(s); if (s.empty() || s[0] == '#') continue;
            if (s[0] == '@') { talk_.push_back({s.substr(1), {}, {}}); continue; }
            if (talk_.empty()) continue;
            if (s[0] == '>') { std::istringstream q(s.substr(1)); std::string a, b, c; std::getline(q, a, '|'); std::getline(q, b, '|'); std::getline(q, c, '|'); talk_.back().ans.push_back({trim(a), trim(b), trim(c)}); } else talk_.back().lines.push_back(s);
        }
    }
    step_ = -1; for (size_t i = 0; i < talk_.size(); ++i) if (talk_[i].id == id) step_ = int(i);
    if (step_ < 0) { if (scr_ == Screen::Talk) open(Screen::Play); return; }
    if (scr_ != Screen::Talk) open(Screen::Talk);
    snd_.play(Snd::Crow, .8f);
}
void Game::drawTalk() {
    const Layout& l = l_; if (step_ < 0) { open(Screen::Play); return; }
    const Step s = talk_[size_t(step_)]; Rf p{l.L + 4, l.B - 132, l.R - l.L - 8, 130}; ui_.panel(p, 14, .84f);
    float cw = 144; ui_.picture("voron", {p.x + 6, p.y + p.h - 124, cw, 124});
    float bw = std::min(240.f, p.w * .33f), tx = p.x + cw + 26, tw = p.x + p.w - bw - 26 - tx; ui_.text("Ворон", {tx, p.y + 32}, 23, pal::amber, Al::Left, true);
    for (size_t i = 0; i < s.lines.size() && i < 3; ++i) {
        std::string t = s.lines[i]; const std::string key = "{імʼя}"; if (size_t q = t.find(key); q != std::string::npos) { std::string n = world_.name.empty() ? "мандрівнику" : world_.name; t.replace(q, key.size(), n); }
        fitText(t, {tx, p.y + 59 + i * 24}, 20, tw, pal::bone);
    }
    for (size_t i = 0; i < s.ans.size() && i < 2; ++i) {
        Rf b{p.x + p.w - bw - 13, p.y + 13 + i * 56, bw, 48}; button(b, s.ans[i].text.c_str(), false);
        if (tap(b)) { if (s.ans[i].act == "mitka_tsvyntar") { world_.mark = {670, 190}; world_.marked = true; toast("Цвинтар позначено на мапі"); } std::string to = s.ans[i].to, n = note_; float nt = noteT_; talkTo(to); if (scr_ == Screen::Play && nt > 1.5f) { note_ = n; noteT_ = nt; } return; }
    }
}
