// [gameplay]
#include "Waves.hpp"
#include <algorithm>

namespace {
constexpr float kWidth = 1280.f;

// Сколько "очков сложности" стоит один враг (связка — это сразу пара)
int cost(int type) {
    static const int c[kEnemyTypes] = {1, 2, 4, 2, 4, 4, 5, 6, 5};
    return c[type];
}

float uniform(std::mt19937& g, float a, float b) { return std::uniform_real_distribution<float>(a, b)(g); }
int pick(std::mt19937& g, int a, int b) { return std::uniform_int_distribution<int>(a, b)(g); }

// ---------- строи: из них собираются и заготовленные, и случайные части ----------

// ровный ряд: все появляются одновременно
void line(std::vector<Spawn>& w, float t, int type, int n) {
    for (int i = 0; i < n; i++) w.push_back({t, type, kWidth * (i + 1) / (n + 1)});
}
// клин: сначала центр, потом крылья
void wedge(std::vector<Spawn>& w, float t, int type, int rows, float cx) {
    w.push_back({t, type, cx});
    for (int i = 1; i < rows; i++) {
        w.push_back({t + i * 0.35f, type, cx - i * 80.f});
        w.push_back({t + i * 0.35f, type, cx + i * 80.f});
    }
}
// клещи: пары с двух краёв
void pincer(std::vector<Spawn>& w, float t, int type, int pairs) {
    for (int i = 0; i < pairs; i++) {
        float shift = i * 60.f;
        w.push_back({t + i * 0.8f, type, 170.f + shift});
        w.push_back({t + i * 0.8f, type, kWidth - 170.f - shift});
    }
}
// колонна: друг за другом в одной точке
void column(std::vector<Spawn>& w, float t, int type, int n, float x) {
    for (int i = 0; i < n; i++) w.push_back({t + i * 0.45f, type, x});
}

// новые враги локации (в порядке знакомства) и старые, что идут вместе с ними
const int kNew[4][2] = {{kInterceptor, kWeaver}, {kKamikaze, kLink}, {kSniper, kPhantom}, {kMiner, kRepair}};
const std::vector<int> kPool[4] = {
    {kInterceptor, kWeaver, kShooter},
    {kInterceptor, kKamikaze, kLink, kWeaver, kShooter},
    {kInterceptor, kSniper, kPhantom, kKamikaze, kWeaver},
    {kInterceptor, kMiner, kRepair, kShooter, kKamikaze},
};

// заготовленное знакомство с врагом
void introduce(std::vector<Spawn>& w, float t, int type) {
    switch (type) {
    case kKamikaze: line(w, t, type, 3); line(w, t + 3.f, type, 4); break;
    case kLink: w.push_back({t, type, 380.f}); w.push_back({t + 2.5f, type, 900.f}); break;
    case kSniper: pincer(w, t, type, 1); break;
    case kPhantom: w.push_back({t, type, 420.f}); w.push_back({t + 2.f, type, 860.f}); break;
    case kMiner: w.push_back({t, type, 300.f}); w.push_back({t + 4.f, type, 980.f}); break;
    case kRepair:   // ремонтнику нужно кого чинить
        w.push_back({t, kShooter, 480.f}); w.push_back({t, kShooter, 800.f});
        w.push_back({t + 1.f, type, 640.f}); break;
    default: line(w, t, type, 4); break;
    }
}

// Случайные группы из доступных типов, пока не кончится бюджет сложности
void randomGroups(std::vector<Spawn>& w, float t, int level, int budget,
                  const std::vector<int>& pool, std::mt19937& g) {
    while (budget > 0) {
        int type = pool[pick(g, 0, (int)pool.size() - 1)];
        const int present = (int)std::count_if(w.begin(), w.end(),
                                [type](const Spawn& s) { return s.type == type; });
        if (present >= typeLimit(type, level) || cost(type) > budget) type = kInterceptor;
        const std::size_t before = w.size();
        const float x = uniform(g, 200.f, kWidth - 200.f);
        if (type == kInterceptor) {
            if (pick(g, 0, 1) && budget >= 5) wedge(w, t, type, 3, uniform(g, 260.f, kWidth - 260.f));
            else column(w, t, type, std::min(budget, pick(g, 3, 4)), uniform(g, 90.f, kWidth - 90.f));
        } else if (type == kWeaver && budget >= 4 && pick(g, 0, 1)) {
            pincer(w, t, type, 1);
        } else {
            w.push_back({t, type, x});
        }
        for (std::size_t i = before; i < w.size(); i++) budget -= cost(w[i].type);
        t += uniform(g, 0.9f, 1.4f);
    }
}
}  // namespace

int typeLimit(int type, int level) {
    switch (type) {
    case kShooter: return level <= 1 ? 1 : level <= 2 ? 3 : level <= 5 ? 4 : 5;
    case kLink: case kSniper: case kPhantom: return level <= 4 ? 3 : 4;
    case kMiner: case kRepair: return level <= 4 ? 2 : 3;
    default: return 1000;
    }
}

std::vector<Spawn> buildWave(int level, int wave, std::mt19937& g) {
    std::vector<Spawn> w;
    if (wave >= kBossWave) return w;
    const int theme = themeOf(level);
    const int base = 18 + 5 * std::min(level, 12) + (wave == 3 ? 8 : 0) - (wave == 1 ? 8 : 0);
    const int budget = static_cast<int>(base * pressureOf(level).budget);

    std::vector<int> all;
    for (int i = 0; i < kEnemyTypes; i++) all.push_back(i);

    if (level == 1) {
        // первый уровень: разминка, змейки, затем стрелки
        if (wave == 1) {
            line(w, 0.f, kInterceptor, 5); line(w, 1.6f, kInterceptor, 6); pincer(w, 3.2f, kWeaver, 2);
            randomGroups(w, 5.5f, level, budget, {kInterceptor, kWeaver}, g);
        } else if (wave == 2) {
            pincer(w, 0.f, kWeaver, 3); column(w, 0.8f, kInterceptor, 5, kWidth / 2);
            randomGroups(w, 3.2f, level, budget, {kInterceptor, kWeaver}, g);
        } else {
            w.push_back({0.f, kShooter, kWidth / 2}); column(w, 1.0f, kInterceptor, 6, kWidth / 2);
            randomGroups(w, 3.5f, level, budget, kPool[0], g);
        }
    } else {
        const int first = kNew[theme][0], second = kNew[theme][1];
        if (wave < 3) {
            // волны 1 и 2 знакомят с врагами локации по одному
            const int lead = wave == 1 ? first : second;
            introduce(w, 0.f, lead);
            column(w, 1.5f, kInterceptor, 5, wave == 1 ? kWidth / 2 : 200.f);
            randomGroups(w, 5.f, level, budget,
                         level > 4 ? all : std::vector<int>{kInterceptor, lead}, g);
        } else {
            introduce(w, 0.f, first);
            introduce(w, 2.f, second);
            randomGroups(w, 5.5f, level, budget, level > 4 ? all : kPool[theme], g);
        }
    }
    std::stable_sort(w.begin(), w.end(), [](const Spawn& a, const Spawn& b) { return a.time < b.time; });
    return w;
}
