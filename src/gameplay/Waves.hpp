// [gameplay] Локации, типы врагов и сценарий волн: наполовину заготовленный,
// наполовину случайный. Не зависит от SFML, поэтому проверяется тестами без окна.
#pragma once
#include <random>
#include <vector>

constexpr int kFinalLevel = 8;     // после этого уровня — победа и бесконечный режим
constexpr int kBossWave = 4;

// Типы врагов (совпадают с Enemy::type)
constexpr int kInterceptor = 0, kWeaver = 1, kShooter = 2, kKamikaze = 3, kLink = 4,
              kSniper = 5, kPhantom = 6, kMiner = 7, kRepair = 8;
constexpr int kEnemyTypes = 9;
constexpr int kMine = 9;           // мина: в волнах не появляется, её ставят минёр и босс

// Локации идут по кругу: 1–4 обычные боссы, с 5-го уровня усиленные
constexpr int themeOf(int level) { return (level - 1) % 4; }
constexpr bool eliteAt(int level) { return level > 4; }

struct Spawn {
    float time;   // через сколько секунд после начала волны
    int type;     // тип врага
    float x;      // где появится (логические пиксели, ширина 1280)
};

// Давление уровня: 1-й уровень мягче, 2–4 понемногу жёстче, дальше растёт медленно.
struct Pressure {
    float fire;     // во сколько раз чаще стреляют враги и боссы (1 = как раньше)
    float bullet;   // множитель скорости вражеских пуль
    float budget;   // множитель числа врагов в волне
};
constexpr Pressure pressureOf(int level) {
    constexpr Pressure table[] = {
        {0.55f, 0.86f, 0.80f},   // 1: учимся, пуль заметно меньше
        {1.10f, 1.03f, 1.08f},   // 2
        {1.18f, 1.06f, 1.15f},   // 3
        {1.25f, 1.08f, 1.20f},   // 4
    };
    if (level <= 4) return table[level < 1 ? 0 : level - 1];
    const int k = level > 16 ? 12 : level - 4;
    return {1.25f + 0.02f * k, 1.08f + 0.005f * k, 1.20f + 0.02f * k};
}

// Враги волны 1..3, отсортированные по времени. Для волны босса список пуст.
std::vector<Spawn> buildWave(int level, int wave, std::mt19937& gen);
// Сколько врагов одного типа допускается в волне
int typeLimit(int type, int level);
