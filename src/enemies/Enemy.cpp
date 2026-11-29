// [enemies]
#include "Enemy.hpp"
#include "../weapons/Weapon.hpp"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <algorithm>
#include <cmath>

namespace { unsigned nextEnemyId = 1; }

Enemy spawnEnemy(int level, int type, float x) {
    Enemy e{};
    e.id = nextEnemyId++;
    e.type = type;
    e.p = {std::clamp(x, 60.f, W - 60.f), -40.f};
    e.bx = e.p.x;
    e.hoverY = rnd(110, 230);
    e.shoot = rnd(0.4f, 1.6f);   // вразнобой, чтобы строй не стрелял одним залпом
    // здоровье зависит от типа и растёт с уровнем
    e.hp = e.maxhp = e.type == 0 ? 1.5f + 0.5f * level : e.type == 1 ? 2.f + 0.8f * level : 7.f + 2.f * level;
    return e;
}

Enemy spawnBoss(int level) {
    Enemy b{};
    b.id = nextEnemyId++;
    b.p = {W / 2, -120.f};
    b.type = 3;
    b.boss = true;
    b.hp = b.maxhp = 120.f + 150.f * (level - 1);
    b.shoot = 0.8f;
    return b;
}

float enemyHitRadius(const Enemy& e) { return e.boss ? 92.f : 34.f; }   // для пуль игрока
float enemyRamRadius(const Enemy& e) { return e.boss ? 70.f : 22.f; }   // корпус для столкновения

namespace {
constexpr float kFireDelay = 1.2f;   // больше значение — реже стрельба обычных врагов
// точки орудий босса относительно центра спрайта (200 пикселей шириной)
const V kLeftGun{-57.f, 62.f}, kRightGun{57.f, 62.f}, kCore{0.f, 2.f}, kNose{0.f, 84.f};

float aim(V from, V to) { return std::atan2(to.y - from.y, to.x - from.x); }

// веер из n пуль вокруг направления ang
void fan(std::vector<Bullet>& bl, V from, float ang, int n, float step, float speed) {
    for (int i = 0; i < n; i++) enemyShoot(bl, from, ang + (i - (n - 1) / 2.f) * step, speed);
}
void ring(std::vector<Bullet>& bl, V from, int n, float turn, float speed) {
    for (int i = 0; i < n; i++) enemyShoot(bl, from, turn + i * 2 * PI / n, speed);
}

void updateBoss(Enemy& e, float dt, V pp, int level, std::vector<Bullet>& bl) {
    if (e.p.y < 130) { e.p.y += 110 * dt; return; }
    e.moveT += dt;
    e.p.x = W / 2 + std::sin(e.moveT * 0.7f) * 380;

    const bool low = e.hp < e.maxhp / 2;            // вторая фаза
    const int L = std::min(level, 16);
    const float speed = 1.f + 0.025f * L;

    if (e.volleys == 0) {                           // отдых между атаками
        e.shoot -= dt;
        if (e.shoot > 0) return;
        const int count = low ? 5 : 4;              // кольца только во второй фазе
        e.pattern = e.atk++ % count;
        e.charge = 0.55f;                           // предупреждение: орудия светятся
        e.volleys = e.pattern == 0 ? 4 + L / 4 : e.pattern == 1 ? 6 + L / 3
                  : e.pattern == 2 ? 28 + L : e.pattern == 3 ? 5 : 3 + L / 5;
        e.shoot = e.charge;
        return;
    }
    e.charge = std::max(0.f, e.charge - dt);
    e.shoot -= dt;
    if (e.shoot > 0) return;
    e.volleys--;
    const int k = e.volleys;
    switch (e.pattern) {
    case 0:   // веера из боковых пушек
        for (V gun : {kLeftGun, kRightGun})
            fan(bl, e.p + gun, PI / 2 + (k % 2) * 0.14f, 3 + L / 8 + (low ? 1 : 0), 0.36f, 205 * speed);
        e.shoot = 0.55f; break;
    case 1:   // прицельные очереди
        for (V gun : {kLeftGun, kRightGun})
            fan(bl, e.p + gun, aim(e.p + gun, pp), low ? 3 : 2, 0.12f, 330 * speed);
        e.shoot = 0.22f; break;
    case 2: { // двойная спираль из ядра
        float a = k * 0.27f;
        for (int arm = 0; arm < (low ? 4 : 3); arm++)
            enemyShoot(bl, e.p + kCore, a + arm * 2 * PI / (low ? 4 : 3), 200 * speed);
        e.shoot = 0.12f; break;
    }
    case 3:   // стена с проходом: проход смещается
        for (int i = -9; i <= 9; i++)
            if (std::abs(i - (k - 2) * 3) > 2) enemyShoot(bl, e.p + kNose, PI / 2 + i * 0.12f, 190 * speed);
        e.shoot = 0.6f; break;
    default:  // кольца
        ring(bl, e.p + kCore, 14 + L / 4, k * 0.2f, 175 * speed);
        e.shoot = 0.65f; break;
    }
    if (e.volleys == 0) e.shoot = low ? 0.5f : 0.9f;
}
}  // namespace

void updateEnemy(Enemy& e, float dt, V pp, int level, std::vector<Bullet>& bl) {
    e.t += dt;
    e.flash = std::max(0.f, e.flash - dt);
    if (e.boss) { updateBoss(e, dt, pp, level, bl); return; }

    const int L = std::min(level, 16);
    const float speed = 1.f + 0.025f * L;
    if (e.type == 0) {
        // тип 0: просто летит вниз
        e.p.y += (130 + std::min(level, 25) * 5) * dt;
    } else if (e.type == 1) {
        // тип 1: летит вниз, покачиваясь влево-вправо
        e.p.y += 105 * dt;
        e.p.x = e.bx + std::sin(e.t * 3) * 110;
    } else {
        // тип 2: выезжает и зависает; качание считаем от момента остановки
        if (e.p.y < e.hoverY) e.p.y += 150 * dt;
        else { e.moveT += dt; e.p.x = e.bx + std::sin(e.moveT * 1.5f) * 80; }
    }

    e.shoot -= dt;
    // не стреляем из-за края экрана, из нижней части и в упор
    if (e.shoot > 0 || e.p.y < 10 || e.p.y > H * 0.6f || len2(e.p, pp) < 170.f * 170.f) return;
    if (e.type == 0) {
        // прицельный выстрел из носа, с 3-го уровня — тройной
        e.shoot = kFireDelay * std::max(1.2f, 2.4f - 0.1f * L);
        V gun = e.p + V(0, 28);
        fan(bl, gun, aim(gun, pp), level >= 3 ? 3 : 1, 0.28f, 220 * speed);
    } else if (e.type == 1) {
        // расходящиеся залпы из боковых модулей
        e.shoot = kFireDelay * std::max(0.9f, 1.6f - 0.06f * L);
        for (int side = -1; side <= 1; side += 2)
            fan(bl, e.p + V(side * 19.f, 10), PI / 2 + side * 0.35f, level >= 4 ? 3 : 2, 0.4f, 190 * speed);
    } else {
        // по очереди: кольцо из центра и веер из двух стволов
        e.shoot = kFireDelay * std::max(1.1f, 1.9f - 0.07f * L);
        if (e.atk++ % 2 == 0) ring(bl, e.p, 9 + L / 4, e.atk * 0.13f, 160 * speed);
        else for (int side = -1; side <= 1; side += 2) {
            V gun = e.p + V(side * 13.f, 29);
            fan(bl, gun, aim(gun, pp), 2, 0.3f, 250 * speed);
        }
    }
}

void drawEnemies(sf::RenderWindow& window, const std::vector<Enemy>& en,
                 const std::array<sf::Texture, 4>& textures) {
    for (auto& e : en) {
        const auto& texture = textures[e.boss ? 3 : std::clamp(e.type, 0, 2)];
        sf::Sprite sprite(texture);
        V size(texture.getSize());
        sprite.setOrigin(size / 2.f);
        float scale = (e.boss ? 200.f : 64.f) / std::max(size.x, size.y);
        sprite.setScale({scale, scale});
        sprite.setPosition(e.p);
        if (e.flash > 0) sprite.setColor(sf::Color(110, 100, 110));   // затемнение от попадания
        // Generated ships already face down. No 180-degree rotation needed.
        window.draw(sprite);
        // свечение орудий перед атакой босса
        if (e.boss && e.charge > 0) {
            const float r = 6.f + 20.f * (e.charge / 0.55f);
            std::vector<V> guns;
            if (e.pattern <= 1) guns = {kLeftGun, kRightGun};
            else if (e.pattern == 3) guns = {kNose};
            else guns = {kCore};
            for (V gun : guns) {
                sf::CircleShape glow(r);
                glow.setOrigin({r, r}); glow.setPosition(e.p + gun);
                glow.setFillColor(sf::Color(255, 230, 120, 110));
                glow.setOutlineThickness(2); glow.setOutlineColor(sf::Color(255, 255, 220));
                window.draw(glow);
            }
        }
    }
}
