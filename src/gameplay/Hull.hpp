// [gameplay] Хитбокс корабля игрока: несколько кругов по силуэту спрайта.
#pragma once

constexpr float kShipWidth = 101.f;   // ширина корабля на экране (высота ~75)
constexpr float kHullScale = kShipWidth / 72.1f;   // круги ниже заданы для ширины 72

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

// Касается ли корпуса луч — отрезок от (ax, ay) до (bx, by) относительно корабля
inline bool segmentTouchesShip(float ax, float ay, float bx, float by, float halfWidth) {
    const float dx = bx - ax, dy = by - ay, len = dx * dx + dy * dy;
    for (const auto& c : kHull) {
        const float px = c.x * kHullScale, py = c.y * kHullScale;
        float t = len > 0.f ? ((px - ax) * dx + (py - ay) * dy) / len : 0.f;
        t = t < 0.f ? 0.f : t > 1.f ? 1.f : t;       // ближайшая точка отрезка
        const float x = px - (ax + dx * t), y = py - (ay + dy * t);
        const float d = c.r * kHullScale + halfWidth;
        if (x * x + y * y < d * d) return true;
    }
    return false;
}
