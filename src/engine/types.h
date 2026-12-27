#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

struct Vec2 {
    float x = 0, y = 0;
    Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float k) const { return {x * k, y * k}; }
    float len() const { return std::sqrt(x * x + y * y); }
};
struct Rf { float x = 0, y = 0, w = 0, h = 0; bool has(Vec2 p) const { return p.x >= x && p.y >= y && p.x < x + w && p.y < y + h; } };
// Колір із прозорістю, 0..1. Множити на прозорість не треба: це робить Gfx.
struct Col { float r = 1, g = 1, b = 1, a = 1; Col alpha(float k) const { return {r, g, b, a * k}; } };
constexpr Col hex(uint32_t v, float a = 1) { return {((v >> 16) & 255) / 255.f, ((v >> 8) & 255) / 255.f, (v & 255) / 255.f, a}; }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline Vec2 mix(Vec2 a, Vec2 b, float t) { return {mix(a.x, b.x, t), mix(a.y, b.y, t)}; }
inline float clamp01(float v) { return std::clamp(v, 0.f, 1.f); }

// Кольори інтерфейсу (аркуш «Стиль» у макетах)
namespace pal {
constexpr Col bone = hex(0xefe6d2), dim = hex(0xb9b0a0), menu = hex(0xd6ccb9), ink = hex(0x0f0d15), cell = hex(0x1c1924), cellOn = hex(0x2b2530),
              amber = hex(0xffc766), stamina = hex(0xa9bd7c), staminaHi = hex(0xdfe9bd), slow = hex(0xe0665c), onAmber = hex(0x241707), gold = hex(0xc9b48a);
}
