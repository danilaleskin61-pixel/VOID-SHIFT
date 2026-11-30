// [enemies] Обычные враги. Боссы — в Boss.cpp.
#include "Enemy.hpp"
#include "Patterns.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>

unsigned newEnemyId() { static unsigned next = 1; return next++; }

namespace {
constexpr float kFireDelay = 1.2f;   // больше значение — реже стрельба обычных врагов
constexpr float kLinkGap = 110.f;    // половина расстояния между дронами связки

// здоровье = база + прибавка * уровень
float baseHp(int type, int level) {
    static const float base[] = {1.5f, 2.f, 7.f, 2.f, 3.f, 5.f, 6.f, 10.f, 8.f, 2.f};
    static const float step[] = {0.5f, 0.8f, 2.f, 0.7f, 0.8f, 1.6f, 1.8f, 2.2f, 1.8f, 0.4f};
    return base[type] + step[type] * level;
}

// выезд сверху до высоты зависания; true, когда доехал
bool descend(Enemy& e, float speed, float dt) {
    if (e.p.y >= e.hoverY) return true;
    e.p.y += speed * dt;
    return false;
}
}  // namespace

void spawnEnemy(std::vector<Enemy>& out, int level, int type, float x) {
    Enemy e{};
    e.id = newEnemyId();
    e.type = type;
    e.p = {std::clamp(x, 60.f, W - 60.f), -40.f};
    e.shoot = rnd(0.4f, 1.6f) * (level == 1 ? 1.6f : 1.f);   // вразнобой; на 1-м уровне первый выстрел позже
    e.hoverY = rnd(110, 230);
    if (type == kSniper) e.hoverY = rnd(70, 140);
    if (type == kKamikaze) e.hoverY = rnd(90, 210);
    if (type == kPhantom) {      // не прилетает, а проявляется на месте
        e.p.y = rnd(100, 280);
        e.alpha = 0.f;
    }
    e.hp = e.maxhp = baseHp(type, level);
    if (type == kLink) {
        const float cx = std::clamp(x, 70.f + kLinkGap, W - 70.f - kLinkGap);
        Enemy other = e;
        other.id = newEnemyId();
        e.p.x = e.bx = cx - kLinkGap;
        other.p.x = other.bx = cx + kLinkGap;
        e.partner = other.id;
        other.partner = e.id;
        out.push_back(e);
        out.push_back(other);
        return;
    }
    e.bx = e.p.x;
    out.push_back(e);
}

Enemy makeMine(int level, V at) {
    Enemy m{};
    m.id = newEnemyId();
    m.type = kMine;
    m.p = at;
    m.hp = m.maxhp = baseHp(kMine, level);
    m.noLoot = true;
    return m;
}

float enemySize(const Enemy& e) {
    if (e.boss) {
        static const float width[] = {240.f, 310.f, 260.f, 250.f};
        return width[e.kind] * (e.elite ? 1.12f : 1.f);
    }
    static const float size[] = {64.f, 62.f, 68.f, 62.f, 62.f, 96.f, 78.f, 84.f, 70.f, 42.f};
    return size[e.type];
}
// хитбоксы привязаны к размеру картинки
float enemyHitRadius(const Enemy& e) {
    if (e.boss) return enemySize(e) * 0.38f;
    return e.type == kSniper ? 30.f : enemySize(e) * 0.5f;
}
float enemyRamRadius(const Enemy& e) {
    if (e.boss) return enemySize(e) * 0.29f;
    return e.type == kSniper ? 18.f : enemySize(e) * 0.34f;
}

const Enemy* linkPartner(const Enemy& e, const std::vector<Enemy>& all) {
    if (e.type != kLink || e.partner == 0) return nullptr;
    for (const auto& other : all)
        if (other.id == e.partner && other.hp > 0) return &other;
    return nullptr;
}

void updateEnemy(Enemy& e, float dt, World& w) {
    e.t += dt;
    e.stateT += dt;
    e.flash = std::max(-1.f, e.flash - dt);
    if (e.boss) { updateBoss(e, dt, w); return; }

    const int L = std::min(w.level, 16);
    const Pressure press = pressureOf(w.level);
    const float speed = (1.f + 0.025f * L) * press.bullet;
    const auto gap = [&](float seconds) { return seconds / press.fire; };   // пауза между выстрелами
    // не стреляем из-за края экрана, из нижней части и в упор
    auto canShoot = [&] {
        return e.p.y >= 10 && e.p.y <= H * 0.6f && len2(e.p, w.player) >= 170.f * 170.f;
    };
    auto next = [&](int state) { e.state = state; e.stateT = 0; };
    e.shoot -= dt;

    switch (e.type) {
    case kInterceptor:   // летит вниз, прицельный выстрел из носа
        e.p.y += (130 + std::min(w.level, 25) * 5) * dt;
        if (e.shoot <= 0 && canShoot()) {
            e.shoot = gap(kFireDelay * std::max(1.2f, 2.4f - 0.1f * L));
            V gun = e.p + V(0, 30);
            fan(w.bullets, gun, aimAt(gun, w.player), w.level >= 3 ? 3 : 1, 0.28f, 220 * speed);
        }
        break;
    case kWeaver:        // змейкой, расходящиеся залпы из боковых модулей
        e.p.y += 105 * dt;
        e.p.x = e.bx + std::sin(e.t * 3) * 110;
        if (e.shoot <= 0 && canShoot()) {
            e.shoot = gap(kFireDelay * std::max(0.9f, 1.6f - 0.06f * L));
            for (int side = -1; side <= 1; side += 2)
                fan(w.bullets, e.p + V(side * 20.f, 8), PI / 2 + side * 0.35f,
                    w.level >= 4 ? 3 : 2, 0.4f, 190 * speed);
        }
        break;
    case kShooter:       // зависает: по очереди кольцо и веер из двух стволов
        if (descend(e, 150, dt)) { e.moveT += dt; e.p.x = e.bx + std::sin(e.moveT * 1.5f) * 80; }
        if (e.shoot <= 0 && canShoot()) {
            e.shoot = gap(kFireDelay * std::max(1.1f, 1.9f - 0.07f * L));
            if (e.atk++ % 2 == 0) ring(w.bullets, e.p, 9 + L / 4, e.atk * 0.13f, 160 * speed);
            else for (int side = -1; side <= 1; side += 2) {
                V gun = e.p + V(side * 17.f, 32);
                fan(w.bullets, gun, aimAt(gun, w.player), 2, 0.3f, 250 * speed);
            }
        }
        break;
    case kKamikaze:      // выезжает, мигает и наводится, затем таранит по прямой
        if (e.state == 0) {
            if (descend(e, 220, dt)) next(1);
        } else if (e.state == 1) {
            if (e.stateT < 0.6f) {           // в конце прицел замирает: можно увернуться
                const float a = aimAt(e.p, w.player);
                e.dir = {std::cos(a), std::sin(a)};
            }
            if (e.stateT > 0.9f) next(2);
        } else {
            e.p += e.dir * (520.f * speed * dt);
            if (e.p.y > H + 60 || e.p.y < -80 || e.p.x < -60 || e.p.x > W + 60) {
                e.hp = 0; e.expired = true;
            }
        }
        break;
    case kLink: {        // пара летит вниз синхронно; одиночка начинает стрелять
        e.p.y += 80 * dt;
        e.p.x = e.bx + std::sin(e.t * 1.1f) * 60;
        if (!linkPartner(e, w.all) && e.shoot <= 0 && canShoot()) {
            e.shoot = gap(kFireDelay * 1.5f);
            fan(w.bullets, e.p + V(0, 26), aimAt(e.p, w.player), 1, 0.f, 230 * speed);
        }
        break;
    }
    case kSniper:        // линия прицела, затем луч
        if (!descend(e, 160, dt)) break;
        if (e.state == 0) {
            e.moveT += dt;
            e.p.x = std::clamp(e.bx + std::sin(e.moveT * 0.8f) * 120, 60.f, W - 60.f);
            if (e.shoot <= 0) {
                w.beams.push_back({e.id, {0.f, 48.f}, aimAt(e.p + V(0, 48), w.player), 0.f,
                                   1.3f, 0.25f, 10.f, true});
                next(1);
            }
        } else if (e.stateT > 1.6f) {        // стоит на месте, пока бьёт
            e.shoot = gap(kFireDelay * std::max(1.4f, 2.4f - 0.08f * L));
            next(0);
        }
        break;
    case kPhantom:       // проявился -> залп -> растворился -> перенёсся
        if (e.state == 0) {
            e.alpha = std::min(1.f, e.stateT / 0.55f);
            if (e.stateT >= 0.55f) { next(1); e.atk = 0; }
        } else if (e.state == 1) {
            if (e.atk == 0 && e.stateT > 0.35f) {
                e.atk = 1;
                fan(w.bullets, e.p, aimAt(e.p, w.player), 3 + L / 5, 0.28f, 230 * speed);
            }
            if (e.atk == 1 && e.stateT > 1.1f) {
                e.atk = 2;
                fan(w.bullets, e.p, PI / 2, 5, 0.5f, 170 * speed);
            }
            if (e.stateT > 2.0f) next(2);
        } else if (e.state == 2) {
            e.alpha = std::max(0.f, 1.f - e.stateT / 0.35f);
            if (e.stateT >= 0.35f) next(3);
        } else if (e.stateT > 0.6f) {
            for (int tries = 0; tries < 10; tries++) {   // не появляемся вплотную к игроку
                e.p = {rnd(100, W - 100), rnd(90, 330)};
                if (len2(e.p, w.player) > 260.f * 260.f) break;
            }
            next(0);
        }
        break;
    case kMiner: {       // ходит из стороны в сторону и сбрасывает мины
        if (!descend(e, 130, dt)) break;
        if (e.state == 0) { e.state = e.p.x < W / 2 ? 1 : -1; }
        e.p.x += e.state * 90.f * dt;
        if (e.p.x < 90) e.state = 1;
        if (e.p.x > W - 90) e.state = -1;
        const auto mines = std::count_if(w.all.begin(), w.all.end(),
                               [](const Enemy& o) { return o.type == kMine && o.hp > 0; });
        if (e.shoot <= 0 && mines < 8) {
            e.shoot = gap(std::max(1.6f, 2.8f - 0.08f * L));
            w.spawned.push_back(makeMine(w.level, e.p + V(0, 46)));
        }
        break;
    }
    case kRepair:        // чинит соседей и держится рядом с повреждёнными
        e.healing.clear();
        if (!descend(e, 130, dt)) break;
        {
            float goal = e.bx;
            for (auto& other : w.all) {
                if (other.id == e.id || other.boss || other.type == kMine || other.type == kRepair ||
                    !other.hittable() || other.hp >= other.maxhp) continue;
                goal = other.p.x;
                if (len2(other.p, e.p) < 280.f * 280.f) {
                    other.hp = std::min(other.maxhp, other.hp + other.maxhp * 0.2f * dt);
                    e.healing.push_back(other.p);
                }
            }
            e.p.x += std::clamp(goal - e.p.x, -70.f * dt, 70.f * dt);
        }
        if (e.shoot <= 0 && canShoot()) {
            e.shoot = gap(kFireDelay * 2.2f);
            fan(w.bullets, e.p + V(0, 30), aimAt(e.p, w.player), 2, 0.35f, 200 * speed);
        }
        break;
    case kMine: {        // дрейфует и взрывается кольцом пуль
        e.p.y += 45 * dt;
        if (e.state == 0 && (e.t > 5.f || len2(e.p, w.player) < 120.f * 120.f)) next(1);
        if (e.state == 1 && e.stateT > 0.8f) {
            ring(w.bullets, e.p, 8 + L / 4, rnd(0, 1), 170 * speed);
            e.hp = 0; e.expired = true;
        }
        if (e.p.y > H + 40) { e.hp = 0; e.expired = true; }
        break;
    }
    }
}

// ---------------------------------------------------------------- отрисовка

namespace {
void drawLine(sf::RenderWindow& window, V from, V to, float width, sf::Color color) {
    const V d = to - from;
    const float len = std::sqrt(d.x * d.x + d.y * d.y);
    sf::RectangleShape r({len, width});
    r.setOrigin({0.f, width / 2});
    r.setPosition(from);
    r.setRotation(sf::radians(std::atan2(d.y, d.x)));
    r.setFillColor(color);
    window.draw(r);
}
void drawGlow(sf::RenderWindow& window, V at, float r, sf::Color color) {
    sf::CircleShape c(r);
    c.setOrigin({r, r}); c.setPosition(at); c.setFillColor(color);
    window.draw(c, sf::BlendAdd);
}
}  // namespace

void drawBeams(sf::RenderWindow& window, const std::vector<Beam>& beams) {
    for (const auto& b : beams) {
        const V to = b.from + V(std::cos(b.angle), std::sin(b.angle)) * kBeamLength;
        if (b.warn > 0) {   // тонкая линия; перед ударом начинает мигать
            const bool blink = b.warn < 0.4f && std::fmod(b.warn, 0.12f) < 0.06f;
            drawLine(window, b.from, to, blink ? 4.f : 2.f, sf::Color(255, 60, 90, blink ? 230 : 140));
        } else {
            drawLine(window, b.from, to, b.width * 2.2f, sf::Color(255, 40, 110, 90));
            drawLine(window, b.from, to, b.width, sf::Color(255, 110, 170, 235));
            drawLine(window, b.from, to, b.width * 0.35f, sf::Color::White);
        }
    }
}

void drawEnemies(sf::RenderWindow& window, const std::vector<Enemy>& en, const Textures& tex) {
    // сначала связи между врагами, чтобы корабли были поверх них
    for (const auto& e : en) {
        const Enemy* other = linkPartner(e, en);
        if (other && e.id < other->id) {
            sf::Sprite beam(tex.enemies[kLink], tex.linkBeam);
            const V s(tex.linkBeam.size);
            const V d = other->p - e.p;
            beam.setOrigin({s.x / 2, s.y / 2});
            beam.setPosition((e.p + other->p) / 2.f);
            beam.setScale({(std::abs(d.x) - 40.f) / s.x, (std::rand() % 2 ? 1.f : -1.f) * 34.f / s.y});
            window.draw(beam);
        }
        for (V target : e.healing) drawLine(window, e.p, target, 4.f, sf::Color(90, 255, 120, 150));
    }
    for (const auto& e : en) {
        if (e.alpha <= 0.02f) continue;
        sf::Color color = sf::Color::White;
        if (e.flash > 0) color = e.boss ? sf::Color(165, 150, 165) : sf::Color(110, 100, 110);  // затемнение
        color.a = static_cast<std::uint8_t>(255 * e.alpha);
        const float size = enemySize(e);

        // таранщик показывает полосу, по которой полетит
        if (e.boss && e.kind == 3 && e.state == 1) {
            sf::RectangleShape lane({size * 0.75f, H});
            lane.setPosition({e.targetX - size * 0.375f, 0.f});
            lane.setFillColor(sf::Color(255, 60, 40, std::fmod(e.stateT, 0.2f) < 0.1f ? 80 : 40));
            window.draw(lane);
        }
        if (e.type == kKamikaze && e.state == 1)   // линия будущего рывка
            drawLine(window, e.p, e.p + e.dir * 420.f, 2.f, sf::Color(255, 170, 40, 120));

        if (e.boss) {
            drawArt(window, tex.bosses[e.kind][e.elite], e.p, size, e.tilt, color);
        } else if (e.type == kMine) {
            drawArt(window, tex.mine, e.p, size, e.t * 60.f, color);
            if (e.state == 1 && std::fmod(e.stateT, 0.2f) < 0.1f)
                drawGlow(window, e.p, 24.f, sf::Color(255, 40, 40, 170));
        } else if (e.type == kLink) {
            sf::Sprite drone(tex.enemies[kLink], tex.linkDrone);
            const V s(tex.linkDrone.size);
            drone.setOrigin(s / 2.f);
            const float k = size / std::max(s.x, s.y);
            drone.setScale({k, k});
            drone.setPosition(e.p);
            drone.setColor(color);
            window.draw(drone);
        } else {
            drawArt(window, tex.enemies[e.type], e.p, size, 0.f, color);
            if (e.type == kKamikaze && e.state == 1 && std::fmod(e.stateT, 0.18f) < 0.09f)
                drawArt(window, tex.enemies[e.type], e.p, size, 0.f, sf::Color(255, 90, 40, 200), sf::BlendAdd);
        }
        // свечение орудий перед атакой босса
        if (e.boss && e.charge > 0)
            for (V gun : e.glows) {
                const float r = 8.f + 24.f * (e.charge / 0.6f);
                drawGlow(window, e.p + gun, r, sf::Color(255, 200, 90, 150));
                drawGlow(window, e.p + gun, r * 0.4f, sf::Color(255, 255, 220, 220));
            }
    }
}
