// [shop] Постоянные улучшения: цены, уровни и итоговые характеристики корабля.
// Не зависит от SFML, поэтому проверяется тестами без окна.
#pragma once
#include <array>

enum class Item {
    Damage, FireRate, BulletSpeed, Engine, Hull, Barrier, Battery,
    Dash, Bomb, Drone, Greed, Count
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
        {L"Урон",             L"+25% к урону за уровень",                 5, {40, 70, 110, 160, 230}},
        {L"Скорострельность", L"+12% выстрелов за уровень",                5, {40, 70, 110, 160, 230}},
        {L"Скорость пуль",    L"+12% за уровень",                         3, {30, 60, 100}},
        {L"Двигатели",        L"Скорость корабля +35 за уровень",         4, {30, 60, 100, 150}},
        {L"Корпус",           L"+1 жизнь в начале забега",                3, {80, 180, 320}},
        {L"Барьер",           L"E: щит от пуль, тратит энергию",          1, {30}},
        {L"Аккумулятор",      L"КД барьера -5 сек, расход -12%",          3, {60, 120, 200}},
        {L"Рывок",            L"Shift: рывок с неуязвимостью",            3, {60, 110, 180}},
        {L"Бомба",            L"Space: стирает пули. +1 заряд на уровень", 3, {70, 150, 260}},
        {L"Боевой дрон",      L"Дрон стреляет рядом с кораблём",          2, {150, 300}},
        {L"Жадность",         L"+15% монет за уровень",                   3, {80, 160, 260}},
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
    int drones() const         { return level(Item::Drone); }
    float coinRate() const     { return 1.f + 0.15f * level(Item::Greed); }

private:
    std::array<int, kItemCount> levels{};
};
