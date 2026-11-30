// [shop] Постоянные улучшения: цены, уровни и итоговые характеристики корабля.
// Не зависит от SFML, поэтому проверяется тестами без окна.
#pragma once
#include <array>

enum class Item {
    Damage, FireRate, BulletSpeed, Engine, Hull, Barrier, Battery,
    Dash, Bomb, Drone, Greed, Rocket, Count   // новые товары только в конец: порядок есть в сохранении
};
constexpr int kItemCount = static_cast<int>(Item::Count);

struct ItemInfo {
    const wchar_t* name;
    const wchar_t* text;
    int maxLevel;
    std::array<int, 5> price;   // цена каждого уровня
};

inline const ItemInfo& itemInfo(Item i) {
    static const std::array<ItemInfo, kItemCount> info{{
        {L"Урон",             L"+25% к урону за уровень",                 5, {35, 60, 90, 130, 190}},
        {L"Скорострельность", L"+12% выстрелов за уровень",                5, {35, 60, 90, 130, 190}},
        {L"Скорость пуль",    L"+12% за уровень",                         3, {25, 50, 80}},
        {L"Двигатели",        L"Скорость корабля +35 за уровень",         4, {25, 50, 80, 120}},
        {L"Корпус",           L"+1 жизнь в начале забега",                3, {70, 150, 260}},
        {L"Барьер",           L"E: щит от пуль, тратит энергию",          1, {30}},
        {L"Аккумулятор",      L"КД барьера -5 сек, расход -12%",          3, {50, 100, 160}},
        {L"Рывок",            L"Shift: рывок с неуязвимостью",            3, {50, 90, 150}},
        {L"Бомба",            L"Space: стирает пули. +1 заряд на уровень", 3, {60, 120, 210}},
        {L"Боевые дроны",     L"1 дрон | 2 дрона по 2 пули | 2 дрона по 3 пули", 3, {120, 260, 390}},
        {L"Жадность",         L"+15% монет за уровень",                   3, {70, 130, 210}},
        {L"Ракеты",           L"Сами наводятся на врага: раз в 4 / 3 / 2 сек", 3, {90, 130, 180}},
    }};
    return info[static_cast<int>(i)];
}

class Shop {
public:
    int level(Item i) const { return levels[static_cast<int>(i)]; }
    bool maxed(Item i) const { return level(i) >= itemInfo(i).maxLevel; }
    int price(Item i) const { return maxed(i) ? 0 : itemInfo(i).price[level(i)]; }
    // аккумулятор бесполезен без барьера
    bool locked(Item i) const { return i == Item::Battery && level(Item::Barrier) == 0; }
    bool buy(Item i, int& coins) {
        if (maxed(i) || locked(i) || coins < price(i)) return false;
        coins -= price(i);
        levels[static_cast<int>(i)]++;
        return true;
    }
    // восстановление из сохранения; значения вне диапазона отклоняются
    bool restore(Item i, int value) {
        if (value < 0 || value > itemInfo(i).maxLevel) return false;
        levels[static_cast<int>(i)] = value;
        return true;
    }

    // ---------- характеристики корабля ----------
    float damage() const       { return 1.f + 0.25f * level(Item::Damage); }
    float fireInterval() const { return 0.18f / (1.f + 0.12f * level(Item::FireRate)); }
    float bulletSpeed() const  { return 900.f * (1.f + 0.12f * level(Item::BulletSpeed)); }
    float shipSpeed() const    { return 500.f + 35.f * level(Item::Engine); }
    int startLives() const     { return 3 + level(Item::Hull); }
    float barrierCooldown() const { return 30.f - 5.f * level(Item::Battery); }
    float barrierDrain() const { return 12.5f * (1.f - 0.12f * level(Item::Battery)); }
    float dashCooldown() const { return 4.f - 0.9f * (level(Item::Dash) - 1); }
    int bombs() const          { return level(Item::Bomb); }
    // дроны: 1 → один дрон с 1 пулей, 2 → два по 2 пули, 3 → два по 3 пули
    int drones() const         { return level(Item::Drone) == 0 ? 0 : level(Item::Drone) == 1 ? 1 : 2; }
    int droneShots() const     { return level(Item::Drone); }
    // ракеты: 0 = нет; на максимуме одна ракета раз в 2 секунды
    float rocketInterval() const { return level(Item::Rocket) == 0 ? 0.f : 5.f - level(Item::Rocket); }
    float coinRate() const     { return 1.f + 0.15f * level(Item::Greed); }

private:
    std::array<int, kItemCount> levels{};
};
