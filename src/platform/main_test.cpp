// Перевірка без телефона: грає за сценарієм, зберігає знімки екрана, рахує час кадру.
// gametest <ширина> <висота> <пікселів у пункті> <ліво> <право> <низ> <планшет 0/1> <префікс>
#include "platform.h"
#include "sdl_common.h"
#include <cstdio>
#include <cstdlib>

static float gScale = 3; static plat::Insets gIn; static bool gTab = false;
namespace plat {
float pointScale() { return gScale; }
Insets safeArea() { return gIn; }
bool tablet() { return gTab; }
int maxHz() { return 120; }
void setFps(int) {}
float memoryMB() { FILE* f = std::fopen("/proc/self/statm", "r"); long a = 0, b = 0; if (f) { if (std::fscanf(f, "%ld %ld", &a, &b) != 2) b = 0; std::fclose(f); } return b * 4096 / 1048576.f; }
void haptic(Haptic) {}
}
int main(int c, char** v) {
    int W = c > 1 ? std::atoi(v[1]) : 2556, H = c > 2 ? std::atoi(v[2]) : 1179; gScale = c > 3 ? float(std::atof(v[3])) : 3;
    gIn = {c > 4 ? float(std::atof(v[4])) : 59, 0, c > 5 ? float(std::atof(v[5])) : 59, c > 6 ? float(std::atof(v[6])) : 21}; gTab = c > 7 && std::atoi(v[7]);
    std::string pre = c > 8 ? v[8] : "/tmp/t_";
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen"); SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    if (!SDL_Init(SDL_INIT_VIDEO)) { std::printf("SDL: %s\n", SDL_GetError()); return 1; }
    SDL_Surface* s = SDL_CreateSurface(W, H, SDL_PIXELFORMAT_ARGB8888); SDL_Renderer* r = SDL_CreateSoftwareRenderer(s);
    static Game g; if (!g.init(r)) return 1;
    const std::string mode = c > 9 ? v[9] : "";
    double t = 1; float ms = 0; int n = 0, fails = 0;
    auto run = [&](float sec, double hz = 60) { g.noDraw = true; for (int i = 0, k = std::max(1, int(sec * hz)); i < k; ++i) { t += 1 / hz; g.frame(t); } g.noDraw = false; };   // лише логіка: швидко
    auto draw = [&](int k = 2) { for (int i = 0; i < k; ++i) { t += 1 / 60.; g.frame(t); ms += g.lastWorkMs(); ++n; } };
    auto shot = [&](const char* name) { draw(); SDL_FlushRenderer(r); SDL_SavePNG(s, (pre + name + ".png").c_str()); };
    auto check = [&](bool ok, const std::string& what) { std::printf("%s %s\n", ok ? "  так " : "  НІ  ", what.c_str()); if (!ok) ++fails; };
    const float P = gScale * (gTab ? 1.25f : 1.f), R = W - std::max(gIn.r * gScale, 16 * P), B = H - std::max(gIn.b * gScale, 12 * P), L = std::max(gIn.l * gScale, 16 * P);
    auto down = [&](int id, float x, float y) { g.touch(id, Game::Phase::Begin, x, y); }; auto up = [&](int id, float x, float y) { g.touch(id, Game::Phase::End, x, y); };
    auto tap = [&](float x, float y) { down(9, x, y); draw(1); up(9, x, y); draw(1); };
    World& w = g.world();
    using S = Game::Screen;

    draw(3); check(g.screen() == S::Menu, "гра відкривається з головного меню"); shot("m1_menu");
    g.open(S::Choose); shot("m2_vybir"); g.typed("не має друкуватись");
    { float pw = std::min(190.f, W / P * .3f), y = (gIn.l > 0 ? 0 : 6) + 66.f, h = std::min(304.f, B / P - 2 - y), fy = std::min(y + 158, y + h - 112); tap(R - 4 * P - pw / 2 * P, (fy + 22) * P); }
    g.typed("Марко"); g.typed("ї"); g.backspace(); shot("m3_imia"); g.enter(); shot("m4_vybir");
    { float pw = std::min(190.f, W / P * .3f), y = (gIn.l > 0 ? 0 : 6) + 66.f, h = std::min(304.f, B / P - 2 - y); tap(R - 4 * P - pw / 2 * P, (y + h - 34) * P); }
    check(g.screen() == S::Play && w.name == "Марко", "нова гра з ім'ям «" + w.name + "»"); check(World::hasSave(), "нову гру збережено");
    w.day.t = 240; Vec2 p0 = w.heroPos(); shot("1_hra");
    // біг, зупинка
    down(1, L + 73 * P, B - 68 * P); g.touch(1, Game::Phase::Move, L + 118 * P, B - 68 * P); run(.5f); check(w.heroPos().x > p0.x + 25, "герой біжить управо"); up(1, L, B); run(.1f);
    Vec2 q = w.heroPos(); run(.3f); check((w.heroPos() - q).len() < .01f, "герой зупинився, коли палець прибрали");
    // гарбуз рукою
    w.calm = true;
    int pk = w.count(Pumpkin); w.setHero({533, 258}); g.keys({0, -1}, false, false, false); run(.05f); g.keys({}, false, false, false); run(.1f); check(w.handReady(), "гарбуз поруч підсвічено");
    down(2, R - 109 * P, B - 102 * P); run(.1f); up(2, R - 109 * P, B - 102 * P); run(.1f); check(w.count(Pumpkin) == pk + 1, "гарбуз зібрано");
    // мотика, насіння, лійка на тій самій грядці, далі ріст
    auto use = [&](int item) { g.select(item); run(.05f); g.keys({}, true, false, false); run(.05f); g.keys({}, false, false, false); run(.4f); };
    int sd = w.count(Seeds); use(Hoe); use(Seeds); check(w.count(Seeds) == sd - 1, "скопано й посіяно"); use(Can); run(21); use(Can); run(21); run(.1f); check(w.handReady(), "политий паросток виріс у стиглий гарбуз");
    // гриб
    w.setHero({316, 278}); g.keys({0, -1}, false, false, false); run(.03f); g.keys({}, false, false, false); run(.1f); int mu = w.count(Mushroom); g.keys({}, false, false, true); run(.1f); check(w.count(Mushroom) == mu + 1, "гриб зібрано");
    // уся зброя: стоячи й на ходу, обличчям до ворога, що стоїть праворуч
    static const int ARM[8] = {Sword, Greatsword, Dagger, Axe, Scythe, Spear, Hammer, Bow};
    for (int i = 0; i < 8; ++i) {
        w.newGame("Марко"); w.day.t = 240; w.slots[0] = {ARM[i], 1}; w.sel = 0; w.setHero({612, 243}); g.keys({1, 0}, false, false, false); run(.04f); g.keys({}, false, false, false); run(.05f);
        int c0 = w.coins; float hit = 0; for (int k = 0; k < 40 && w.coins == c0; ++k) { w.hearts = 5; w.stamina = 1; w.setHero(w.foe(2) + Vec2{ARM[i] == Bow ? -60.f : -19.f, 1}); g.keys({}, true, false, false); run(.05f); g.keys({}, false, false, false); if (k == 0) { run(.16f); shot(("z" + std::to_string(i) + "_stoiachy").c_str()); } run(.85f); ++hit; }
        check(w.coins > c0, std::string("ворога подолано: ") + info(ARM[i]).name + ", ударів " + std::to_string(int(hit)));
        w.newGame("Марко"); w.slots[0] = {ARM[i], 1}; w.setHero({420, 340}); g.keys({1, 0}, false, false, false); run(.4f); Vec2 h0 = w.heroPos(); run(.3f); float fr = (w.heroPos() - h0).len(); g.keys({1, 0}, true, false, false); run(.05f); g.keys({1, 0}, false, false, false); h0 = w.heroPos(); run(.2f); if (i % 3 == 0 || i == 5) shot(("z" + std::to_string(i) + "_bih").c_str()); run(.1f); float hf = (w.heroPos() - h0).len();
        if (hf < fr * .7f) check(false, std::string("на ходу спиняється: ") + info(ARM[i]).name);
        g.keys({}, false, false, false); run(1.2f);
    }
    // дрова й камінь
    w.newGame("Марко"); w.slots[0] = {Axe, 1}; w.setHero({372, 182}); g.keys({0, -1}, false, false, false); run(.03f); g.keys({}, false, false, false); w.stamina = 1; g.keys({}, true, false, false); run(.05f); g.keys({}, false, false, false); run(1); check(w.count(Wood) == 1, "сокира дала дрова");
    w.slots[0] = {Hammer, 1}; w.setHero({440, 160}); g.keys({0, -1}, false, false, false); run(.03f); g.keys({}, false, false, false); w.stamina = 1; g.keys({}, true, false, false); run(.05f); g.keys({}, false, false, false); run(1.2f); check(w.count(Stone) == 1, "молот дав камінь");
    // їжа
    w.hearts = 2; g.select(Bread); use(Bread); check(w.hearts == 3 && w.count(Bread) == 1, "хліб лікує одне серце");
    // розмова з вороном
    w.setHero({482, 300}); w.day.t = 820; run(.1f); g.keys({}, false, false, true); run(.1f); check(g.screen() == S::Talk, "ворон заговорив"); for (int i = 0; i < 40; ++i) run(.02f), draw(1); shot("m5_rozmova");
    { float r0 = R / P - 4, bw = std::min(240.f, ((R - L) / P - 8) * .33f); tap((r0 - 13 - bw / 2) * P, B - (132 - 13 - 56 - 24) * P); } check(g.screen() == S::Play && w.marked, "після розмови цвинтар позначено на мапі");
    // сумка: перетягнути меч на пояс
    g.open(S::Bag); draw(2); w.slots[0] = {Can, 1}; shot("m6_sumka"); int from = -1; for (int i = 0; i < World::SLOTS; ++i) if (w.slots[size_t(i)].item == Sword) from = i;
    check(from >= World::BELT, "меч лежить у сумці"); std::swap(w.slots[size_t(from)], w.slots[7]); draw(1);
    { float x0 = L / P + 4, lw = 144, rw = std::min(216.f, W / P * .28f), x1 = R / P - 4, mx = x0 + lw + 12, mw = x1 - rw - 12 - mx, y = (gIn.l > 0 ? 0 : 6) + 66.f; down(3, (mx + 7 + (mw - 14) / 12) * P, (y + 30) * P); draw(1); g.touch(3, Game::Phase::Move, W / 2.f, B - 60 * P); draw(1); shot("m7_perenos"); g.touch(3, Game::Phase::Move, W / 2.f, B - 25 * P); draw(1); up(3, W / 2.f, B - 25 * P); draw(2); }
    { bool on = false; for (int i = 0; i < World::BELT; ++i) on |= w.slots[size_t(i)].item == Sword; check(on, "меч перетягнуто на пояс"); }
    g.open(S::Map); shot("m8_mapa"); g.open(S::Play);
    // збереження й відновлення
    w.coins = 77; w.day.date = 15; w.setHero({600, 300}); w.save(); w.newGame("інший"); w.restore(); check(w.coins == 77 && w.name == "Марко" && w.day.date == 15 && w.heroPos().x == 600, "гру збережено й відновлено");
    // герой помирає й отямлюється
    w.calm = false;
    w.hearts = 1; w.setHero({640, 280}); w.hurtHero({641, 280}); run(2.6f); check(w.hearts == 5, "після поразки герой отямився");
    { DayNight d; float worst = 0, prev = d.dark(); for (int i = 0; i < int(DayNight::TOTAL * 60); ++i) { d.step(1 / 60.f); worst = std::max(worst, std::abs(d.dark() - prev)); prev = d.dark(); } check(worst < .0006f, "перехід день-ніч без стрибків"); check(d.date == 14, "за добу дата зросла на один день"); }
    w.setHero({512, 296}); g.settings().stats = true; w.day.t = 820; shot("7_stat");
    { float px = R - 22 * P, py = (gIn.l > 0 ? 36 : 42) * P; tap(px, py); check(g.paused(), "кнопка паузи працює"); } shot("8_ekran"); g.tab = 1; shot("9_zvuk"); g.tab = 2; shot("10_knopky");
    g.background(true); g.background(false); draw(2); g.open(S::Menu); shot("m9_menu");
    std::printf("кадр у середньому %.1f мс (програмний рендер, без відеочипа), викликів %d, пам'ять %.0f МБ, помилок %d\n", ms / n, g.gfx().drawCalls, plat::memoryMB(), fails);
    return fails;
}
