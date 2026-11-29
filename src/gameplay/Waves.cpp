// [gameplay]
#include "Waves.hpp"
#include <algorithm>

namespace {
constexpr float kWidth = 1280.f;

// Сколько "очков сложности" стоит один враг
int cost(int type) { return type == kInterceptor ? 1 : type == kWeaver ? 2 : 4; }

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

int shooterLimit(int level) { return level <= 2 ? 3 : level <= 5 ? 4 : 5; }

// Случайные группы, пока не кончится бюджет сложности
void randomGroups(std::vector<Spawn>& w, float t, int level, int wave, std::mt19937& g) {
    int budget = 18 + 5 * std::min(level, 12) + (wave == 3 ? 8 : 0) - (wave == 1 ? 8 : 0);
    int shooters = (int)std::count_if(w.begin(), w.end(), [](const Spawn& s) { return s.type == kShooter; });
    // на 1-м уровне стрелки впервые появляются только в 3-й волне
    bool shootersAllowed = level > 1 || wave == 3;
    while (budget > 0) {
        int kind = pick(g, 0, 4);
        if (kind == 4 && (!shootersAllowed || shooters >= shooterLimit(level) || budget < cost(kShooter))) kind = 0;
        std::size_t before = w.size();
        if (kind == 0) wedge(w, t, kInterceptor, budget >= 5 ? 3 : 1, uniform(g, 260.f, kWidth - 260.f));
        else if (kind == 1) column(w, t, kInterceptor, std::min(budget, pick(g, 3, 4)), uniform(g, 90.f, kWidth - 90.f));
        else if (kind == 2 && budget >= 4) pincer(w, t, kWeaver, 1);
        else if (kind == 3 && budget >= 2) w.push_back({t, kWeaver, uniform(g, 180.f, kWidth - 180.f)});
        else if (kind == 4) { w.push_back({t, kShooter, uniform(g, 160.f, kWidth - 160.f)}); shooters++; }
        else column(w, t, kInterceptor, budget, uniform(g, 90.f, kWidth - 90.f));
        for (std::size_t i = before; i < w.size(); i++) budget -= cost(w[i].type);
        t += uniform(g, 0.9f, 1.4f);
    }
}
}  // namespace

std::vector<Spawn> buildWave(int level, int wave, std::mt19937& g) {
    std::vector<Spawn> w;
    if (wave >= kBossWave) return w;

    if (wave == 1) {
        // заготовленное начало: три варианта чередуются по уровням, потом случайные группы
        switch ((level - 1) % 3) {
        case 0: line(w, 0.f, kInterceptor, 5); line(w, 1.6f, kInterceptor, 6); pincer(w, 3.2f, kWeaver, 2); break;
        case 1: wedge(w, 0.f, kInterceptor, 4, 360.f); wedge(w, 1.2f, kInterceptor, 4, kWidth - 360.f);
                pincer(w, 3.f, kWeaver, 2); break;
        default: column(w, 0.f, kInterceptor, 6, 200.f); column(w, 0.f, kInterceptor, 6, kWidth - 200.f);
                 line(w, 2.5f, kWeaver, 4); break;
        }
        randomGroups(w, 5.5f, level, wave, g);
    } else if (wave == 2) {
        // заготовка: змейки с флангов и перехватчики по центру, дальше случайно
        pincer(w, 0.f, kWeaver, 3);
        column(w, 0.8f, kInterceptor, 5, kWidth / 2);
        randomGroups(w, 3.2f, level, wave, g);
    } else {
        // заготовка: два стрелка и поток перехватчиков, дальше случайно
        w.push_back({0.f, kShooter, 320.f});
        w.push_back({0.f, kShooter, kWidth - 320.f});
        column(w, 1.0f, kInterceptor, 6, kWidth / 2);
        pincer(w, 2.0f, kWeaver, 2);
        randomGroups(w, 3.5f, level, wave, g);
    }
    std::stable_sort(w.begin(), w.end(), [](const Spawn& a, const Spawn& b) { return a.time < b.time; });
    return w;
}
