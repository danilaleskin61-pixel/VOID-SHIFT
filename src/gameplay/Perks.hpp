// [gameplay] Улучшения на один забег: после уровня предлагаются 3 случайных.
// Не зависит от SFML, поэтому проверяется тестами без окна.
#pragma once
#include <algorithm>
#include <array>
#include <random>
#include <vector>

enum class Perk { Pierce, Ricochet, Explosion, Chain, Homing, Magnet, Count };
constexpr int kPerkCount = static_cast<int>(Perk::Count);

struct PerkInfo {
    const wchar_t* name;
    const wchar_t* text;     // описание на карточке
    int maxLevel;
    int weight;              // чем больше, тем чаще выпадает
};

inline const PerkInfo& perkInfo(Perk p) {
    static const std::array<PerkInfo, kPerkCount> info{{
        {L"Пробитие",       L"Пули проходят\nсквозь врагов.\n+1 цель за уровень",      3, 10},
        {L"Рикошет",        L"После попадания пуля\nлетит в соседнего врага.\n+1 отскок за уровень", 3, 10},
        {L"Взрыв",          L"Убитый враг взрывается\nи ранит соседей.\nРадиус и урон растут", 3, 6},
        {L"Цепная молния",  L"Попадание может\nударить током соседей.\nШанс и число целей растут", 3, 3},
        {L"Ракеты",         L"Самонаводящиеся\nракеты, урон 3.\nС уровнем летят чаще",   3, 6},
        {L"Магнит",         L"Монеты и бонусы\nсами летят к кораблю.\nРадиус растёт",    2, 10},
    }};
    return info[static_cast<int>(p)];
}

class Perks {
public:
    int level(Perk p) const { return levels[static_cast<int>(p)]; }
    void reset() { levels.fill(0); }
    bool add(Perk p) {
        if (level(p) >= perkInfo(p).maxLevel) return false;
        levels[static_cast<int>(p)]++;
        return true;
    }

    // До count разных улучшений, ещё не прокачанных до конца; редкие выпадают реже.
    std::vector<Perk> offer(std::mt19937& gen, int count = 3) const {
        std::vector<Perk> pool, result;
        for (int i = 0; i < kPerkCount; i++) {
            Perk p = static_cast<Perk>(i);
            if (level(p) < perkInfo(p).maxLevel) pool.push_back(p);
        }
        while (!pool.empty() && static_cast<int>(result.size()) < count) {
            std::vector<int> weights;
            for (Perk p : pool) weights.push_back(perkInfo(p).weight);
            std::discrete_distribution<int> dist(weights.begin(), weights.end());
            int i = dist(gen);
            result.push_back(pool[i]);
            pool.erase(pool.begin() + i);
        }
        return result;
    }

private:
    std::array<int, kPerkCount> levels{};
};
