// [enemies] Враги и боссы: создание, поведение, отрисовка.
#pragma once
#include "../common/Common.hpp"
#include "../weapons/Bullet.hpp"
#include "../textures/Textures.hpp"
#include "../gameplay/Waves.hpp"
#include <vector>

constexpr int kBossType = 100;

struct Enemy {
    V p;                  // позиция
    int type = 0;         // тип из Waves.hpp или kBossType
    float hp = 1, maxhp = 1;
    float t = 0;          // время жизни (для синусоид)
    float shoot = 1.f;    // таймер до следующего выстрела
    float bx = 0;         // базовая X-координата для покачивания
    int atk = 0;          // счётчик атак
    bool boss = false;
    int kind = 0;         // вид босса: 0 крейсер, 1 матка, 2 лазерный страж, 3 таранщик
    bool elite = false;   // усиленная версия босса
    unsigned id = 0;      // уникальный номер (нужен пробивающим пулям)
    unsigned partner = 0; // второй дрон связки
    float moveT = 0;      // время движения после выезда на позицию
    float hoverY = 200;   // высота, на которой враг зависает
    bool counted = false; // смерть уже обработана
    bool noLoot = false;  // призванный боссом: без дропа
    bool expired = false; // исчез сам (мина, камикадзе за экраном): без очков и взрыва
    bool arrived = false; // босс выехал на позицию
    float flash = -1;     // > 0: враг затемнён после попадания
    float alpha = 1;      // прозрачность фантома
    int state = 0;        // этап поведения
    float stateT = 0;     // время на этом этапе
    V dir{0.f, 1.f};      // направление рывка камикадзе
    float targetX = 640;  // полоса тарана
    int mv = 0;           // способ движения босса (см. Boss.cpp)
    float mvT = 0;        // сколько ещё держится этот способ движения
    int mvDir = 1;        // направление рывков из края в край
    float tilt = 0;       // наклон босса при движении, градусы
    // атаки босса: подготовка (орудия светятся) -> серия залпов -> отдых
    float charge = 0;     // сколько осталось до начала серии
    int volleys = 0;      // сколько залпов осталось в серии
    int pattern = 0;      // текущий вид атаки
    std::vector<V> glows; // где светиться во время подготовки (смещения от центра)
    std::vector<V> healing; // кого сейчас чинит ремонтник

    // затемняется коротко и не чаще раза в 0,13 с, чтобы под очередью мигать, а не темнеть насовсем
    void damage(float amount) { hp -= amount; if (flash <= -0.07f) flash = 0.06f; }
    bool hittable() const { return hp > 0 && alpha > 0.5f; }
};

// Луч: сначала предупреждающая линия, потом сам удар. Следует за владельцем.
struct Beam {
    unsigned owner;       // id врага; луч гаснет вместе с ним
    V offset;             // начало относительно центра врага
    float angle, spin;    // направление и скорость поворота (рад/с) во время удара
    float warn, time;     // сколько ещё предупреждать и сколько бить
    float width;
    bool aimed = false;   // снайпер: ведёт цель в начале предупреждения
    V from{};             // начало в мировых координатах (обновляется каждый кадр)
};
constexpr float kBeamLength = 1600.f;

// всё, что враг видит и на что может влиять
struct World {
    V player;
    int level;
    std::vector<Bullet>& bullets;
    std::vector<Beam>& beams;
    std::vector<Enemy>& spawned;   // новые враги: добавляются после обхода
    std::vector<Enemy>& all;
};

// Обычный враг заданного типа в точке x; связка добавляет сразу двух.
void spawnEnemy(std::vector<Enemy>& out, int level, int type, float x);
Enemy makeMine(int level, V at);
// Босс 4-й волны: вид зависит от локации.
Enemy spawnBoss(int level);
const wchar_t* bossName(int kind);

// Радиус попадания пули и радиус столкновения с кораблём игрока.
float enemyHitRadius(const Enemy& e);
float enemyRamRadius(const Enemy& e);
float enemySize(const Enemy& e);   // размер картинки на экране

// Движение и атаки одного врага.
void updateEnemy(Enemy& e, float dt, World& world);
void updateBoss(Enemy& e, float dt, World& world);

// Второй дрон связки, если жив (иначе nullptr). Нужен для луча между ними.
const Enemy* linkPartner(const Enemy& e, const std::vector<Enemy>& all);

void drawEnemies(sf::RenderWindow& window, const std::vector<Enemy>& en, const Textures& textures);
void drawBeams(sf::RenderWindow& window, const std::vector<Beam>& beams);
