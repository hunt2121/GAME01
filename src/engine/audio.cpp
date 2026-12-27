#include "audio.h"
#include "../platform/platform.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <vector>

static const char* FILES[] = {"krok1", "krok2", "krok3", "zamah", "zamah_vazh", "vluchannia", "derevo", "kamin", "smert", "bil", "ryvok", "polyv", "zemlia", "nasinnia", "zbir", "moneta", "natysk", "nema", "yizha", "zillia", "luk", "voron"};
static_assert(std::size(FILES) == size_t(Snd::COUNT));
static constexpr int RATE = 22050, VOICES = 20;

struct Audio::Impl {
    struct Voice { const std::vector<int16_t>* s = nullptr; double pos = 0, step = 1; float vol = 0; };
    std::vector<int16_t> snd[size_t(Snd::COUNT)], loop[3];   // 0 день, 1 ніч, 2 музика
    size_t at[3] = {}; float now[3] = {}, want[3] = {};
    Voice v[VOICES]; float music = .6f, sounds = .8f, dark = 0, world = 0; SDL_AudioStream* st = nullptr;
    std::vector<float> mix; 

    static std::vector<int16_t> load(const std::string& n) {
        SDL_AudioSpec sp{}; Uint8* b = nullptr; Uint32 len = 0; std::vector<int16_t> o;
        if (!SDL_LoadWAV(plat::assetPath("sounds/" + n + ".wav").c_str(), &sp, &b, &len)) { plat::log("нема звуку " + n); return o; }
        if (sp.format == SDL_AUDIO_S16LE && sp.channels == 1 && sp.freq == RATE) o.assign(reinterpret_cast<int16_t*>(b), reinterpret_cast<int16_t*>(b) + len / 2);
        SDL_free(b); return o;
    }
    void targets() { want[0] = sounds * world * (1 - dark) * .5f; want[1] = sounds * world * dark * .6f; want[2] = music * .55f; }
    static void SDLCALL feed(void* u, SDL_AudioStream* s, int need, int) {   // окремий потік звуку
        Impl& d = *static_cast<Impl*>(u); int n = need / int(sizeof(float));
        if (n <= 0) return;
        if (d.mix.size() < size_t(n)) d.mix.resize(size_t(n));
        std::fill_n(d.mix.begin(), n, 0.f);
        for (int l = 0; l < 3; ++l) {
            auto& w = d.loop[l]; if (w.empty()) continue;
            for (int i = 0; i < n; ++i) {
                d.now[l] += (d.want[l] - d.now[l]) * .00008f;     // гучність фону міняється плавно, близько секунди
                d.mix[size_t(i)] += w[d.at[l]] * (d.now[l] / 32768.f);
                if (++d.at[l] >= w.size()) d.at[l] = 0;
            }
        }
        for (Voice& v : d.v) {
            if (!v.s) continue;
            for (int i = 0; i < n; ++i) {
                size_t p = size_t(v.pos); if (p + 1 >= v.s->size()) { v.s = nullptr; break; }
                float f = float(v.pos - double(p)); d.mix[size_t(i)] += ((*v.s)[p] * (1 - f) + (*v.s)[p + 1] * f) * (v.vol / 32768.f); v.pos += v.step;
            }
        }
        for (int i = 0; i < n; ++i) { float x = d.mix[size_t(i)]; d.mix[size_t(i)] = x / (1 + std::abs(x) * .25f); }   // м'яко, без тріску на піках
        SDL_PutAudioStreamData(s, d.mix.data(), n * int(sizeof(float)));
    }
};
Audio::Audio() : d_(new Impl) {}
Audio::~Audio() { if (d_->st) SDL_DestroyAudioStream(d_->st); }
bool Audio::init() {
    SDL_SetHint(SDL_HINT_AUDIO_CATEGORY, "ambient");    // слухає перемикач «без звуку» і не глушить чужу музику
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) { plat::log(std::string("звук: ") + SDL_GetError()); return false; }
    for (size_t i = 0; i < size_t(Snd::COUNT); ++i) d_->snd[i] = Impl::load(FILES[i]);
    d_->loop[0] = Impl::load("fon_den"); d_->loop[1] = Impl::load("fon_nich"); d_->loop[2] = Impl::load("muzyka");
    d_->mix.resize(8192);
    SDL_AudioSpec sp{SDL_AUDIO_F32, 1, RATE};
    d_->st = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &sp, Impl::feed, d_.get());
    if (!d_->st) { plat::log(std::string("звук: ") + SDL_GetError()); return false; }
    SDL_ResumeAudioStreamDevice(d_->st);
    return true;
}
void Audio::play(Snd s, float vol, float pitch) {
    if (!d_->st || d_->snd[size_t(s)].empty() || d_->sounds <= .001f) return;
    SDL_LockAudioStream(d_->st);
    Impl::Voice* best = &d_->v[0];
    for (auto& v : d_->v) { if (!v.s) { best = &v; break; } if (v.pos > best->pos) best = &v; }   // нема вільного: замінюємо найстаріший
    *best = {&d_->snd[size_t(s)], 0, pitch, vol * d_->sounds};
    SDL_UnlockAudioStream(d_->st);
}
void Audio::volumes(float m, float s) { if (d_->st) SDL_LockAudioStream(d_->st); d_->music = m; d_->sounds = s; d_->targets(); if (d_->st) SDL_UnlockAudioStream(d_->st); }
void Audio::scene(float k, float w) {
    if (std::abs(k - d_->dark) < .01f && w == d_->world) return;
    if (d_->st) SDL_LockAudioStream(d_->st);
    d_->dark = k; d_->world = w; d_->targets();
    if (d_->st) SDL_UnlockAudioStream(d_->st);
}
void Audio::sleep(bool on) { if (!d_->st) return; if (on) SDL_PauseAudioStreamDevice(d_->st); else SDL_ResumeAudioStreamDevice(d_->st); }
