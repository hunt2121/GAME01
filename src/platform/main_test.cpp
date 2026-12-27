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
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
    if (!SDL_Init(SDL_INIT_VIDEO)) { std::printf("SDL: %s\n", SDL_GetError()); return 1; }
    SDL_Surface* s = SDL_CreateSurface(W, H, SDL_PIXELFORMAT_ARGB8888); SDL_Renderer* r = SDL_CreateSoftwareRenderer(s);
    static Game g; if (!g.init(r)) return 1;
    if (c > 9) {   // ціла доба за кілька секунд: кадри для відео
        g.world().day.t = 300; g.world().setHero({505, 300}); double q = 1; int N = std::atoi(v[9]);
        for (int i = 0; i < N; ++i) {
            DayNight& d = g.world().day; d.t = std::fmod(300 + DayNight::TOTAL * float(i) / N, DayNight::TOTAL); d.date = 13;
            q += 1 / 30.; g.frame(q); SDL_FlushRenderer(r);
            char n[32]; std::snprintf(n, sizeof n, "k%04d.bmp", i); SDL_SaveBMP(s, (pre + n).c_str());
        }
        return 0;
    }
    g.world().day.t = 820;   // перші знімки вночі
    double t = 1; float ms = 0; int n = 0, fails = 0;
    auto run = [&](float sec, double hz = 60) { for (int i = 0, k = int(sec * hz); i < k; ++i) { t += 1 / hz; g.frame(t); ms += g.lastWorkMs(); ++n; } };
    auto shot = [&](const char* name) { SDL_FlushRenderer(r); SDL_SavePNG(s, (pre + name + ".png").c_str()); };
    auto check = [&](bool ok, const char* what) { std::printf("%s %s\n", ok ? "  так " : "  НІ  ", what); if (!ok) ++fails; };
    const float R = W - gIn.r * gScale, B = H - gIn.b * gScale, L = gIn.l * gScale, P = gScale;
    World& w = g.world(); Vec2 p0 = w.heroPos();
    run(.3f); shot("1_start");
    // біг управо джойстиком
    g.touch(1, Game::Phase::Begin, L + 73 * P, B - 68 * P); g.touch(1, Game::Phase::Move, L + 73 * P + 45 * P, B - 68 * P); run(.5f); shot("2_bih");
    check(w.heroPos().x > p0.x + 25, "герой біжить управо");
    g.touch(1, Game::Phase::Move, L + 73 * P + 14 * P, B - 68 * P - 12 * P); run(.4f); shot("3_khodba"); g.touch(1, Game::Phase::End, L, B); run(.1f);
    Vec2 q = w.heroPos(); run(.3f); check((w.heroPos() - q).len() < .01f, "герой зупинився, коли палець прибрали");
    // збір гарбуза рукою
    int pk = w.count[Pumpkin]; w.setHero({533, 258}); g.keys({0, -1}, false, false, false); run(.05f); g.keys({}, false, false, false); run(.1f); check(w.handReady(), "гарбуз поруч підсвічено"); shot("4_ruka");
    g.touch(2, Game::Phase::Begin, R - 109 * P, B - 102 * P); run(.1f); g.touch(2, Game::Phase::End, R - 109 * P, B - 102 * P); run(.1f); check(w.count[Pumpkin] == pk + 1, "гарбуз зібрано");
    // удар косою біля ворога
    w.setHero({650, 226}); g.select(Scythe); g.keys({0, -1}, false, false, false); run(.05f); g.keys({}, false, false, false);
    g.touch(3, Game::Phase::Begin, R - 49 * P, B - 52 * P); run(.27f); shot("5_kosa"); g.touch(3, Game::Phase::End, R - 49 * P, B - 52 * P); run(.8f);
    // біля краю мапи герой лишається в центрі
    w.setHero({254, 120}); run(.1f); shot("6_krai");
    // статистика, 120 кадрів
    g.settings().stats = true; w.setHero({512, 296}); g.select(Can); run(1.2f, 120); shot("7_stat");
    // доба: чотири стадії й плавність переходу
    { DayNight d; float worst = 0, prev = d.dark(); for (int i = 0; i < int(DayNight::TOTAL * 60); ++i) { d.step(1 / 60.f); worst = std::max(worst, std::abs(d.dark() - prev)); prev = d.dark(); }
      check(worst < .0006f, "перехід день-ніч без стрибків"); check(d.date == 14, "за добу дата зросла на один день"); }
    g.settings().stats = false; const char* nm[6] = {"d1_den", "d2_vechir", "d3_vechir", "d4_nich", "d5_svitanok", "d6_svitanok"}; float tt[6] = {240, 650, 672, 930, 1372, 1400};
    for (int i = 0; i < 6; ++i) { w.day.t = tt[i]; run(.05f); shot(nm[i]); }
    g.settings().stats = true;
    // пауза дотиком
    float px = R - 22 * P, py = (gIn.l > 0 ? 36 : 42) * P; g.touch(4, Game::Phase::Begin, px, py); run(.05f); g.touch(4, Game::Phase::End, px, py); run(.05f); check(g.paused(), "кнопка паузи працює");
    run(.1f); shot("8_ekran"); g.tab = 1; run(.05f); shot("9_zvuk"); g.tab = 2; run(.05f); shot("10_knopky");
    g.background(true); g.background(false); run(.1f);
    std::printf("кадр у середньому %.1f мс (програмний рендер, без відеочипа), спрайтів у кадрі %d, викликів %d, пам'ять %.0f МБ\n", ms / n, g.sprites(), g.gfx().drawCalls, plat::memoryMB());
    return fails;
}
