// [enemies] Общие заготовки для стрельбы.
#pragma once
#include "../common/Common.hpp"
#include "../weapons/Weapon.hpp"
#include <cmath>

inline float aimAt(V from, V to) { return std::atan2(to.y - from.y, to.x - from.x); }

// веер из n пуль вокруг направления ang
inline void fan(std::vector<Bullet>& bl, V from, float ang, int n, float step, float speed) {
    for (int i = 0; i < n; i++) enemyShoot(bl, from, ang + (i - (n - 1) / 2.f) * step, speed);
}
// кольцо из n пуль
inline void ring(std::vector<Bullet>& bl, V from, int n, float turn, float speed) {
    for (int i = 0; i < n; i++) enemyShoot(bl, from, turn + i * 2 * PI / n, speed);
}
// следующий id врага
unsigned newEnemyId();
