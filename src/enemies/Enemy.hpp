// [enemies] Враги и босс: создание, поведение, отрисовка.
#pragma once
#include "../common/Common.hpp"
#include "../weapons/Bullet.hpp"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <array>
#include <vector>

struct Enemy {
    V p;                  // позиция
    int type;             // 0 — летит вниз, 1 — змейкой, 2 — стреляет, 3 — босс
    float hp, maxhp;      // здоровье (задаётся при создании)
    float t = 0;          // время жизни (для синусоид)
    float shoot = 1.f;    // таймер до следующего выстрела
    float bx = 0;         // базовая X-координата для покачивания
    int atk = 0;          // счётчик атак босса (выбор паттерна)
    bool boss = false;
    unsigned id = 0;      // уникальный номер (нужен пробивающим пулям)
    float moveT = 0;      // время после выезда на позицию
    float hoverY = 200;   // высота, на которой зависает стрелок
    bool counted = false; // смерть уже обработана
    float flash = 0;      // > 0: враг затемнён после попадания
    // атаки босса: подготовка (орудия светятся) -> серия залпов -> отдых
    float charge = 0;     // сколько осталось до начала серии
    int volleys = 0;      // сколько залпов осталось в серии
    int pattern = 0;      // текущий вид атаки

    void damage(float amount) { hp -= amount; flash = 0.08f; }
};

// Обычный враг заданного типа в точке x; чем выше level, тем больше hp.
Enemy spawnEnemy(int level, int type, float x);

// Босс 4-й волны: полоска hp и несколько видов атак.
Enemy spawnBoss(int level);

// Радиус попадания пули и радиус столкновения с кораблём игрока.
float enemyHitRadius(const Enemy& e);
float enemyRamRadius(const Enemy& e);

// Движение и стрельба одного врага (пули добавляются в bl).
void updateEnemy(Enemy& e, float dt, V playerPos, int level, std::vector<Bullet>& bl);

void drawEnemies(sf::RenderWindow& window, const std::vector<Enemy>& en,
                 const std::array<sf::Texture, 4>& textures);
