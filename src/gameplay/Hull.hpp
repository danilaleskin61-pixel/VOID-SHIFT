// [gameplay] Хитбокс корабля игрока: несколько кругов по силуэту спрайта.
#pragma once

constexpr float kShipScale = 0.196f;  // масштаб спрайта (картинка корабля ~101x75 пикселей)
constexpr float kHullScale = kShipScale / 0.14f;   // круги ниже заданы для масштаба 0.14

struct HullCircle { float x, y, r; }; // смещение от центра корабля и радиус

constexpr HullCircle kHull[] = {
    {0.f, -20.f, 4.f},                      // нос
    {0.f, -10.f, 7.f},
    {0.f, 4.f, 12.f},                       // корпус
    {-16.f, 6.f, 9.f}, {16.f, 6.f, 9.f},    // крылья
    {-27.f, 8.f, 7.f}, {27.f, 8.f, 7.f},    // законцовки
    {0.f, 18.f, 6.f},                       // хвост
};

// Касается ли круг радиуса r с центром (dx, dy) относительно корабля его корпуса
inline bool touchesShip(float dx, float dy, float r) {
    for (const auto& c : kHull) {
        const float x = dx - c.x * kHullScale, y = dy - c.y * kHullScale;
        const float d = c.r * kHullScale + r;
        if (x * x + y * y < d * d) return true;
    }
    return false;
}
