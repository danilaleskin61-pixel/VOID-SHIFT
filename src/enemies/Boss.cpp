// [enemies] Четыре босса. Общая схема: отдых -> подготовка (свечение) -> серия.
#include "Enemy.hpp"
#include "Patterns.hpp"
#include <algorithm>
#include <cmath>

namespace {
constexpr float kHomeY = 140.f;     // высота, на которой босс сражается
constexpr float kWarn = 0.6f;       // сколько светятся орудия перед атакой

// точки на корпусе в долях ширины картинки
struct Guns { V left, right, core, nose; };
Guns gunsOf(const Enemy& e) {
    const float s = enemySize(e);
    switch (e.kind) {
    case 1:  return {{-.28f * s, .02f * s}, {.28f * s, .02f * s}, {0.f, -.05f * s}, {0.f, .20f * s}};
    case 2:  return {{-.165f * s, .42f * s}, {.165f * s, .42f * s}, {0.f, -.05f * s}, {0.f, .22f * s}};
    default: return {{-.29f * s, .30f * s}, {.29f * s, .30f * s}, {0.f, -.02f * s}, {0.f, .41f * s}};
    }
}

// ---------- движение босса ----------
// Босс не просто качается влево-вправо: каждые несколько секунд он меняет способ движения.
// Положение всегда едет к цели с ограниченной скоростью, поэтому скачков нет.
enum Move { Sway, Strafe, Eight, Shadow, Lunge, kMoveCount };

const char* movesOf(int kind, bool low, int& n) {
    static const char c0[] = {Sway, Strafe, Eight, Shadow, Strafe};
    static const char c1[] = {Eight, Sway, Lunge, Shadow, Eight};
    static const char c2[] = {Sway, Strafe, Shadow, Eight, Sway};
    static const char c3[] = {Sway, Strafe, Shadow, Eight, Shadow};
    n = low ? 5 : 4;   // во второй фазе добавляется ещё один рывок/преследование
    return kind == 0 ? c0 : kind == 1 ? c1 : kind == 2 ? c2 : c3;
}

void pickMove(Enemy& e, bool low) {
    int n = 0;
    const char* list = movesOf(e.kind, low, n);
    int next = list[(int)rnd(0.f, (float)n - 0.001f)];
    if (next == e.mv) next = list[(int)rnd(0.f, (float)n - 0.001f)];   // подряд одно и то же реже
    e.mv = next;
    e.mvDir = e.p.x < W / 2 ? 1 : -1;
    e.mvT = e.mv == Lunge ? 2.6f : e.mv == Shadow ? 4.f : rnd(3.5f, 6.f);
}

void moveBoss(Enemy& e, float dt, const V& player, bool low) {
    e.moveT += dt;
    e.mvT -= dt;
    if (e.mvT <= 0) pickMove(e, low);
    // тяжёлая матка двигается медленнее, таранщик и страж чуть быстрее
    const float heavy = e.kind == 1 ? 0.8f : 1.f;
    const float k = (low ? 1.25f : 1.f) * heavy;
    V goal{W / 2, kHomeY};
    float vx = 300.f, vy = 140.f;
    switch (e.mv) {
    case Sway:     // плавный маятник вдоль верхнего края
        goal.x = W / 2 + std::sin(e.moveT * 0.7f) * 380;
        break;
    case Strafe:   // быстрые проходы из края в край
        goal.x = e.mvDir > 0 ? W - 150.f : 150.f;
        if (std::abs(e.p.x - goal.x) < 25.f) e.mvDir = -e.mvDir;
        goal.y = kHomeY + 25.f;
        vx = 470.f;
        break;
    case Eight:    // восьмёрка: по горизонтали и вверх-вниз
        goal.x = W / 2 + std::sin(e.moveT * 0.9f) * 400;
        goal.y = kHomeY + 55.f + std::sin(e.moveT * 1.8f) * 55.f;
        vx = 380.f; vy = 220.f;
        break;
    case Shadow:   // следует за игроком с запаздыванием
        goal.x = std::clamp(player.x, 170.f, W - 170.f);
        goal.y = kHomeY + 15.f;
        vx = 230.f;
        break;
    default:       // Lunge: спускается ниже и нависает над игроком, потом уходит обратно
        goal.x = std::clamp(player.x, 200.f, W - 200.f);
        goal.y = kHomeY + 120.f;
        vx = 190.f; vy = 210.f;
        break;
    }
    const float before = e.p.x;
    e.p.x += std::clamp(goal.x - e.p.x, -vx * k * dt, vx * k * dt);
    e.p.y += std::clamp(goal.y - e.p.y, -vy * k * dt, vy * k * dt);
    // лёгкий наклон по ходу движения
    const float speedX = dt > 0 ? (e.p.x - before) / dt : 0.f;
    const float want = std::clamp(speedX / 470.f, -1.f, 1.f) * 4.f;
    e.tilt += (want - e.tilt) * std::min(1.f, 6.f * dt);
}

int minions(const World& w) {
    return (int)std::count_if(w.all.begin(), w.all.end(),
               [](const Enemy& o) { return !o.boss && o.hp > 0; });
}
void summon(World& w, int type, V at) {
    const std::size_t before = w.spawned.size();
    spawnEnemy(w.spawned, w.level, type, at.x);
    for (std::size_t i = before; i < w.spawned.size(); i++) {
        w.spawned[i].p.y = at.y;
        w.spawned[i].hoverY = at.y + 40.f;
        w.spawned[i].noLoot = true;
    }
}
void beam(World& w, const Enemy& e, V offset, float angle, float spin, float time, float width) {
    w.beams.push_back({e.id, offset, angle, spin, 0.9f, time, width, false});
}

// начало новой атаки: сколько залпов и где светиться
void begin(Enemy& e, World& w, bool low) {
    const Guns g = gunsOf(e);
    const int L = std::min(w.level, 16);
    e.charge = kWarn;
    switch (e.kind) {
    case 0: {   // крейсер
        e.pattern = e.atk++ % (low || e.elite ? 5 : 4);
        const int n[] = {4 + L / 4, 6 + L / 3, 28 + L, 5, 3 + L / 5};
        e.volleys = n[e.pattern];
        if (e.pattern <= 1) e.glows = {g.left, g.right};
        else if (e.pattern == 3) e.glows = {g.nose};
        else e.glows = {g.core};
        break;
    }
    case 1: {   // матка: 0 дроны, 1 веера, 2 кольца, 3 камикадзе, 4 связка
        static const int calm[] = {0, 1, 2, 1}, angry[] = {3, 1, 2, 0, 2};
        e.pattern = low ? angry[e.atk % 5] : calm[e.atk % 4];
        if (e.elite && e.atk % 5 == 3) e.pattern = 4;
        e.atk++;
        const int n[] = {2, 5 + L / 4, 4 + L / 5, 1, 1};
        e.volleys = n[e.pattern];
        if (e.pattern == 1) e.glows = {g.nose};
        else if (e.pattern == 2) e.glows = {g.core};
        else e.glows = {g.left, g.right};
        break;
    }
    case 2: {   // лазерный страж: 0 клещи, 1 веера, 2 ножницы, 3 очереди, 4 решётка
        static const int calm[] = {0, 1, 3}, angry[] = {2, 1, 0, 3};
        e.pattern = low ? angry[e.atk % 4] : calm[e.atk % 3];
        if (e.elite && e.atk % 4 == 1) e.pattern = 4;
        e.atk++;
        e.volleys = e.pattern == 1 ? 4 + L / 5 : e.pattern == 3 ? 6 + L / 4 : 1;
        if (e.pattern == 1) e.glows = {g.core};
        else if (e.pattern == 4) e.glows = {g.core, g.left, g.right};
        else e.glows = {g.left, g.right};
        if (e.pattern == 2) e.glows = {g.core};
        break;
    }
    default: {  // таранщик: 0 таран, 1 веера, 2 очереди
        static const int order[] = {0, 1, 0, 2};
        e.pattern = order[e.atk++ % 4];
        e.volleys = e.pattern == 0 ? 1 + (low ? 1 : 0) + (e.elite ? 1 : 0)
                  : e.pattern == 1 ? 4 + L / 5 : 6 + L / 4;
        e.glows = e.pattern == 0 ? std::vector<V>{g.nose} : std::vector<V>{g.left, g.right};
        break;
    }
    }
    e.shoot = kWarn;
    // лучи показывают свою линию предупреждения сразу
    if (e.kind == 2) {
        if (e.pattern == 0) {          // клещи: расходятся широко и сходятся к центру
            beam(w, e, g.left,  PI / 2 + 0.62f, -0.30f, 1.7f, 16);
            beam(w, e, g.right, PI / 2 - 0.62f,  0.30f, 1.7f, 16);
        } else if (e.pattern == 2) {   // ножницы с боков: спасение под центром
            beam(w, e, g.core, 0.12f,       0.46f, 2.3f, 18);
            beam(w, e, g.core, PI - 0.12f, -0.46f, 2.3f, 18);
        } else if (e.pattern == 4) {   // решётка из вертикальных лучей
            for (int i = -1; i <= 1; i++)
                beam(w, e, g.core + V(i * 230.f, 0.f), PI / 2, 0.f, 1.2f, 22);
        }
        if (e.pattern == 0 || e.pattern == 2 || e.pattern == 4) e.charge = e.shoot = 0.9f;
    }
}

// один залп; возвращает паузу до следующего
float volleyRaw(Enemy& e, World& w, bool low, int k);
float volley(Enemy& e, World& w, bool low, int k) {
    const float pause = volleyRaw(e, w, low, k);
    return pause / pressureOf(w.level).fire;   // на 1-м уровне паузы длиннее
}
float volleyRaw(Enemy& e, World& w, bool low, int k) {
    const Guns g = gunsOf(e);
    const int L = std::min(w.level, 16);
    const Pressure press = pressureOf(w.level);
    const float speed = (1.f + 0.025f * L) * press.bullet;
    const int extra = (low ? 1 : 0) + (e.elite ? 1 : 0);

    auto sideFans = [&] {
        for (V gun : {g.left, g.right})
            fan(w.bullets, e.p + gun, PI / 2 + (k % 2) * 0.14f, 3 + extra, 0.36f, 205 * speed);
        return 0.55f;
    };
    auto aimed = [&] {
        for (V gun : {g.left, g.right})
            fan(w.bullets, e.p + gun, aimAt(e.p + gun, w.player), 2 + (low ? 1 : 0), 0.12f, 320 * speed);
        return e.elite ? 0.2f : 0.26f;
    };

    if (e.kind == 0) {
        switch (e.pattern) {
        case 0: return sideFans();
        case 1: return aimed();
        case 2: {   // спираль из ядра
            const int arms = 3 + extra;
            for (int arm = 0; arm < arms; arm++)
                enemyShoot(w.bullets, e.p + g.core, k * 0.27f + arm * 2 * PI / arms, 200 * speed);
            return 0.13f;
        }
        case 3:     // стена с проходом: проход смещается
            for (int i = -9; i <= 9; i++)
                if (std::abs(i - (k - 2) * 3) > 2)
                    enemyShoot(w.bullets, e.p + g.nose, PI / 2 + i * 0.12f, 190 * speed);
            return 0.6f;
        default:
            ring(w.bullets, e.p + g.core, 14 + L / 4 + e.elite * 2, k * 0.2f, 175 * speed);
            return 0.65f;
        }
    }
    if (e.kind == 1) {
        switch (e.pattern) {
        case 0:     // дроны из боковых ангаров
            if (minions(w) < 7)
                for (V gun : {g.left, g.right}) summon(w, kInterceptor, e.p + gun);
            return 0.7f;
        case 1:
            fan(w.bullets, e.p + g.nose, aimAt(e.p + g.nose, w.player) + (k % 2) * 0.1f,
                5 + extra * 2, 0.22f, 220 * speed);
            return 0.45f;
        case 2:
            ring(w.bullets, e.p + g.core, 13 + L / 4 + extra * 2, k * 0.24f, 160 * speed);
            return 0.7f;
        case 3:     // рой камикадзе
            if (minions(w) < 7) {
                summon(w, kKamikaze, e.p + g.left);
                summon(w, kKamikaze, e.p + g.right);
                if (e.elite) summon(w, kKamikaze, e.p + g.nose);
            }
            return 1.0f;
        default:
            if (minions(w) < 6) summon(w, kLink, e.p + g.nose);
            return 0.8f;
        }
    }
    if (e.kind == 2) {
        if (e.pattern == 1) {
            fan(w.bullets, e.p + g.core, PI / 2 + (k % 2) * 0.15f, 5 + extra * 2, 0.34f, 200 * speed);
            return 0.5f;
        }
        if (e.pattern == 3) return aimed();
        return e.pattern == 2 ? 2.4f : 1.8f;   // ждём, пока отработают лучи
    }
    if (e.pattern == 1) return sideFans();
    if (e.pattern == 2) return aimed();
    // таран запускается этапом движения
    e.state = 1; e.stateT = 0; e.targetX = std::clamp(w.player.x, 140.f, W - 140.f);
    return 0.f;
}
}  // namespace

Enemy spawnBoss(int level) {
    Enemy b{};
    b.id = newEnemyId();
    b.type = kBossType;
    b.boss = true;
    b.kind = themeOf(level);
    b.elite = eliteAt(level);
    b.p = {W / 2, -170.f};
    b.hp = b.maxhp = 120.f + 150.f * (level - 1);
    b.shoot = 0.8f;
    return b;
}

const wchar_t* bossName(int kind) {
    static const wchar_t* names[] = {L"Крейсер", L"Матка улья", L"Лазерный страж", L"Таранщик"};
    return names[kind];
}

void updateBoss(Enemy& e, float dt, World& w) {
    if (!e.arrived) {
        e.p.y += 120 * dt;
        if (e.p.y >= kHomeY) { e.p.y = kHomeY; e.arrived = true; }
        return;
    }
    const bool low = e.hp < e.maxhp / 2;    // вторая фаза
    const int L = std::min(w.level, 16);

    // --- этапы тарана: 1 прицел, 2 пике, 3 возврат ---
    if (e.state == 1) {
        e.p.x += std::clamp(e.targetX - e.p.x, -900.f * dt, 900.f * dt);
        if (e.stateT > (low ? 0.75f : 0.95f)) { e.state = 2; e.stateT = 0; }
        return;
    }
    if (e.state == 2) {
        e.p.y += 950 * dt;
        if (e.p.y >= H - 130) {              // ударная волна
            e.p.y = H - 130;
            ring(w.bullets, e.p, 16 + L / 4 + e.elite * 4, rnd(0, 1), 190.f);
            e.state = 3; e.stateT = 0;
        }
        return;
    }
    if (e.state == 3) {
        if (e.stateT < 0.35f) return;
        e.p.y -= 420 * dt;
        if ((low || e.elite) && (e.shoot -= dt) <= 0) {   // мины на обратном пути
            e.shoot = 0.35f;
            w.spawned.push_back(makeMine(w.level, e.p));
        }
        if (e.p.y <= kHomeY) { e.p.y = kHomeY; e.state = 0; e.shoot = 0.5f; }
        return;
    }

    // пока бьют лучи, страж стоит на месте
    const bool firingBeams = std::any_of(w.beams.begin(), w.beams.end(),
                                 [&](const Beam& b) { return b.owner == e.id; });
    if (!firingBeams) moveBoss(e, dt, w.player, low);

    if (e.volleys == 0) {                    // отдых между атаками
        e.shoot -= dt;
        if (e.shoot <= 0 && !firingBeams) begin(e, w, low);
        return;
    }
    e.charge = std::max(0.f, e.charge - dt);
    e.shoot -= dt;
    if (e.shoot > 0) return;
    e.volleys--;
    e.shoot = volley(e, w, low, e.volleys);
    if (e.volleys == 0 && e.state == 0) e.shoot = (low || e.elite ? 0.55f : 0.95f) / pressureOf(w.level).fire;
}
