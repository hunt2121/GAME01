#pragma once
// Усе, що залежить від пристрою. Гра й двигун звертаються лише сюди, не до SDL і не до iOS.
#include <string>
#include <vector>

namespace plat {
struct Insets { float l = 0, t = 0, r = 0, b = 0; };  // у пунктах

std::string assetPath(const std::string& name);   // файл із ресурсів гри
std::string readText(const std::string& path);     // порожньо, якщо файла нема
bool writeText(const std::string& path, const std::string& text);
std::string saveDir();
void log(const std::string& s);

double now();             // секунди
float pointScale();       // скільки пікселів екрана в одному пункті
Insets safeArea();        // безпечна зона
bool tablet();
int maxHz();              // найвища частота екрана
void setFps(int fps);     // 60 або 120
float memoryMB();
enum class Haptic { Light, Medium, Heavy };
void haptic(Haptic h);
void keyboard(bool on);   // екранна клавіатура
}  // namespace plat
