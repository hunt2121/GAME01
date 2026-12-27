#pragma once
// Доба: день, вечір, ніч, світанок. Тривалість стадій міняється лише тут, у секундах.
#include "../engine/types.h"

struct DayNight {
    static constexpr float DAY = 600, DUSK = 120, NIGHT = 600, DAWN = 120, TOTAL = DAY + DUSK + NIGHT + DAWN;
    float t = 0;          // секунд від початку дня
    int date = 13;

    void step(float dt) {
        int before = minutes();
        t += dt; if (t >= TOTAL) t -= TOTAL;
        if (minutes() < before && before > 1200) ++date;   // минула північ
    }
    // 24 хвилини = 24 години: хвилина справжнього часу дорівнює годині в грі.
    // День 08:00-18:00, вечір 18:00-20:00, ніч 20:00-06:00, світанок 06:00-08:00
    int minutes() const { return (480 + int(t)) % 1440; }
    static float smooth(float x) { x = clamp01(x); return x * x * x * (x * (x * 6 - 15) + 10); }
    // 0 — ясний день, 1 — глибока ніч; без ривка на початку й у кінці переходу
    float dark() const {
        if (t < DAY) return 0;
        if (t < DAY + DUSK) return smooth((t - DAY) / DUSK);
        if (t < DAY + DUSK + NIGHT) return 1;
        return 1 - smooth((t - DAY - DUSK - NIGHT) / DAWN);
    }
    // Колір повітря. Увечері шлях до ночі йде через теплий захід, на світанку через рожевий.
    Col air() const {
        constexpr Col day{1, 1, 1}, night{.42f, .50f, .70f}, sunset{1.04f, .74f, .60f}, dawn{.90f, .74f, .80f};
        float d = dark(); const Col& m = t < DAY + DUSK ? sunset : dawn;
        auto f = [&](float a, float b, float c) { return a * (1 - d) * (1 - d) + 2 * b * d * (1 - d) + c * d * d; };
        return {f(day.r, 2 * m.r - (day.r + night.r) / 2, night.r), f(day.g, 2 * m.g - (day.g + night.g) / 2, night.g), f(day.b, 2 * m.b - (day.b + night.b) / 2, night.b)};
    }
};
