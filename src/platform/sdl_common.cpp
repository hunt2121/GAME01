// Спільна для всіх платформ частина: файли, час, безпечна зона. Тут і в main_*.cpp / ios.mm живе SDL.
#include "platform.h"
#include "sdl_common.h"

SDL_Window* gWindow = nullptr;
namespace plat {
std::string assetPath(const std::string& n) { static const std::string base = [] { const char* b = SDL_GetBasePath(); return std::string(b ? b : "") + "assets/"; }(); return base + n; }
std::string readText(const std::string& p) { size_t n = 0; void* d = SDL_LoadFile(p.c_str(), &n); if (!d) return {}; std::string s(static_cast<char*>(d), n); SDL_free(d); return s; }
bool writeText(const std::string& p, const std::string& t) {
    // спершу тимчасовий файл, потім заміна: збереження не зіпсується, якщо програму закриють посеред запису
    std::string tmp = p + ".tmp";
    return SDL_SaveFile(tmp.c_str(), t.data(), t.size()) && SDL_RenamePath(tmp.c_str(), p.c_str());
}
std::string saveDir() { static const std::string d = [] { char* p = SDL_GetPrefPath("hunt2121", "GAME01"); std::string s(p ? p : ""); SDL_free(p); return s; }(); return d; }
void keyboard(bool on) { if (!gWindow) return; if (on) SDL_StartTextInput(gWindow); else SDL_StopTextInput(gWindow); }
void log(const std::string& s) { SDL_Log("%s", s.c_str()); }
double now() { return double(SDL_GetPerformanceCounter()) / double(SDL_GetPerformanceFrequency()); }
}  // namespace plat

void handleEvent(Game& g, const SDL_Event& e) {
    int w = 0, h = 0; if (gWindow) SDL_GetWindowSizeInPixels(gWindow, &w, &h);
    auto finger = [&](Game::Phase p) { g.touch(static_cast<long long>(e.tfinger.fingerID), p, e.tfinger.x * w, e.tfinger.y * h); };
    switch (e.type) {
        case SDL_EVENT_FINGER_DOWN: finger(Game::Phase::Begin); break;
        case SDL_EVENT_FINGER_MOTION: finger(Game::Phase::Move); break;
        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_CANCELED: finger(Game::Phase::End); break;
        case SDL_EVENT_WILL_ENTER_BACKGROUND: g.background(true); break;
        case SDL_EVENT_DID_ENTER_FOREGROUND: g.background(false); break;
        case SDL_EVENT_TERMINATING: g.background(true); break;
        case SDL_EVENT_TEXT_INPUT: g.typed(e.text.text); break;
        case SDL_EVENT_KEY_DOWN: if (e.key.key == SDLK_BACKSPACE) g.backspace(); else if (e.key.key == SDLK_RETURN) g.enter(); break;
        default: break;
    }
}
