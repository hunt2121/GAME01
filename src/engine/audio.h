#pragma once
// Звук: свій змішувач поверх аудіопотоку. Короткі звуки, два фони (день і ніч) та музика.
#include <memory>
#include <string>

enum class Snd { Step1, Step2, Step3, Swing, Heavy, Hit, Wood, Stone, Death, Hurt, Dash, Water, Dig, Seed, Pick, Coin, Tap, No, Eat, Drink, Bow, Crow, COUNT };

class Audio {
public:
    Audio(); ~Audio();
    bool init();
    void play(Snd s, float volume = 1, float pitch = 1);
    void volumes(float music, float sounds);      // повзунки з налаштувань
    void scene(float dark, float world);          // 0 день .. 1 ніч; world: гучність фону (у меню тихіше)
    void sleep(bool on);                          // згорнуто: тиша й нуль роботи
private:
    struct Impl; std::unique_ptr<Impl> d_;
};
