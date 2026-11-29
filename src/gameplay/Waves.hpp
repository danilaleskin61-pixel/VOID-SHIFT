// [gameplay] Сценарий волн: наполовину заготовленный, наполовину случайный.
// Не зависит от SFML, поэтому проверяется тестами без окна.
#pragma once
#include <random>
#include <vector>

constexpr int kFinalLevel = 8;     // после этого уровня — победа и бесконечный режим
constexpr int kBossWave = 4;

// Типы обычных врагов (совпадают с Enemy::type)
constexpr int kInterceptor = 0, kWeaver = 1, kShooter = 2;

struct Spawn {
    float time;   // через сколько секунд после начала волны
    int type;     // тип врага
    float x;      // где появится (логические пиксели, ширина 1280)
};

// Враги волны 1..3, отсортированные по времени. Для волны босса список пуст.
std::vector<Spawn> buildWave(int level, int wave, std::mt19937& gen);
