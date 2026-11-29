// [gameplay]
#include "Game.hpp"
#include "../weapons/Weapon.hpp"
#include "Hull.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
constexpr float kBarrierRadius = 80.f;
constexpr float kGrazeMargin = 20.f;       // пуля впритирку к корпусу даёт энергию и очки
constexpr float kEnemyBulletRadius = 6.f;  // чуть меньше нарисованной, в пользу игрока
constexpr float kPickupRadius = 12.f;      // дроп касается корпуса
constexpr float kWeaponChance = 0.055f;    // шанс усиления оружия с врага
constexpr int kFirstWeaponKills = 5;       // вторая пуля гарантирована не позже 5-го врага
constexpr int kWeaponKills = 20;           // дальше усиление не позже каждого 20-го
constexpr float kCoinValue = 6.f;
constexpr float kDashTime = 0.14f, kDashSpeed = 1300.f;
constexpr float kWavePause = 2.5f;     // передышка перед волной
constexpr float kLevelClearPause = 4.f; // успеть собрать дропы после босса

float length(V v) { return std::sqrt(v.x * v.x + v.y * v.y); }
}

Game::Game(const Textures& tex, Sfx& s) : textures(tex), ship(tex.ship), sfx(s) {
    // центр видимой части картинки чуть выше центра файла
    ship.setOrigin(V(tex.ship.getSize()) / 2.f + V(2.f, -34.f));
    ship.setScale({kShipScale, kShipScale});
    loadProgress();
    sfx.play("gamestart", 80.f);
}

void Game::loadProgress() {
    std::ifstream file("save/progress.txt");
    std::string version;
    int savedCoins = 0;
    if (!(file >> version >> savedCoins) || savedCoins < 0 || savedCoins > 100000000) return;
    if (version == "VOID_SHIFT_V1") {            // старое сохранение: монеты и барьер
        int purchased = 0;
        if (!(file >> purchased) || purchased < 0 || purchased > 1) return;
        shop.restore(Item::Barrier, purchased);
    } else if (version == "VOID_SHIFT_V2") {
        Shop loaded;
        for (int i = 0; i < kItemCount; i++) {
            int value = 0;
            if (!(file >> value) || !loaded.restore(static_cast<Item>(i), value)) return;
        }
        shop = loaded;
    } else {
        return;
    }
    coins = savedCoins;
    barrier.restorePurchase(shop.level(Item::Barrier) > 0);
}

bool Game::saveProgress() const {
    std::error_code error;
    std::filesystem::create_directories("save", error);
    if (error) return false;
    std::ofstream file("save/progress.txt");
    file << "VOID_SHIFT_V2\n" << coins << '\n';
    for (int i = 0; i < kItemCount; i++) file << shop.level(static_cast<Item>(i)) << '\n';
    file.flush();
    return file.good();
}

// магазин доступен только в главном меню и после гибели корабля
void Game::openShop() {
    if (st != State::Menu && st != State::GameOver) return;
    shopReturn = st;
    st = State::Shop;
}

void Game::closeShop() { if (st == State::Shop) st = shopReturn; }

bool Game::buy(Item item) {
    if (st != State::Shop || !shop.buy(item, coins)) return false;
    barrier.restorePurchase(shop.level(Item::Barrier) > 0);
    sfx.play("upgrade", 70.f);
    if (!saveProgress()) std::cerr << "Could not save shop progress\n";
    return true;
}

void Game::applyShop() {
    barrier.tune(shop.barrierCooldown(), shop.barrierDrain());
}

void Game::addCoins(float amount) {
    coinPart += amount * shop.coinRate();   // дробная часть копится
    int whole = static_cast<int>(coinPart + 0.001f);
    coins += whole;
    coinPart -= whole;
}

void Game::dash() {
    if (st != State::Play || shop.level(Item::Dash) == 0 || dashT > 0) return;
    dashT = shop.dashCooldown();
    dashMove = kDashTime;
    inv = std::max(inv, 0.4f);
    addFx(pp, 0.25f, 34.f, sf::Color(120, 220, 255));
}

void Game::bomb() {
    if (st != State::Play || bombs <= 0) return;
    bombs--;
    inv = std::max(inv, 1.5f);
    for (auto& b : bl) if (b.enemy) b.dead = true;
    removeDeadBullets(bl);
    for (auto& e : en)   // боссу — только малая часть здоровья
        if (e.hp > 0 && e.p.y > 0) e.damage(e.boss ? e.maxhp * 0.05f : 14.f + 2.f * level);
    addFx(pp, 0.7f, 900.f, sf::Color(150, 200, 255));
    sfx.play("explosion", 100.f);
}

void Game::toggleBarrier() {
    if (st == State::Play) barrier.toggle();
}

void Game::addFx(V p, float life, float r, sf::Color c) { fx.push_back({p, 0, life, r, c}); }

void Game::startWave() {
    plan = buildWave(level, wave, rng);
    planPos = 0;
    waveT = 0.f;
    introT = kWavePause;   // враги (и босс) выходят после надписи
}

std::wstring Game::banner() const {
    if (clearT > 0.f) return L"Уровень " + std::to_wstring(level) + L" пройден!";
    if (introT <= 0.f) return L"";
    if (wave == kBossWave) return L"БОСС";
    std::wstring s = L"Волна " + std::to_wstring(wave);
    if (wave == 1) s = L"Уровень " + std::to_wstring(level) + L" — " + s;
    return s;
}

void Game::resetRun() {
    en.clear(); bl.clear(); dr.clear(); fx.clear(); zaps.clear();
    perks.reset(); offers.clear();
    endless = false; clearT = 0.f; missileT = 0.f;
    pp = {W / 2, H - 120};
    applyShop();
    lives = shop.startLives(); bombs = shop.bombs(); coinPart = 0.f;
    dashT = dashMove = droneT = 0.f; dashDir = {0.f, -1.f}; focus = false;
    killsNoWeapon = 0;
    wpn = 1; level = 1; wave = 1; score = 0; inv = 0; rage = 0;
    barrier.resetRun();
    fireT = 0.f;
    startWave();
}

void Game::nextLevel() {
    level++; wave = 1;
    en.clear(); bl.clear(); dr.clear(); fx.clear(); zaps.clear();
    bombs = shop.bombs(); dashMove = 0.f; inv = std::max(inv, 1.f);
    startWave();
    st = State::Play;
}

void Game::finishLevel() {
    if (!saveProgress()) std::cerr << "Could not save progress\n";
    if (level == kFinalLevel && !endless) {
        st = State::Victory;
        choiceDelay = 0.8f;
    } else {
        enterPerkChoice();
    }
}

void Game::enterPerkChoice() {
    offers = perks.offer(rng);
    st = State::PerkChoice;
    choiceDelay = 0.8f;
}

void Game::startEndless() {
    if (st != State::Victory || !choiceReady()) return;
    endless = true;
    enterPerkChoice();
}

void Game::choosePerk(int index) {
    if (st != State::PerkChoice || !choiceReady()) return;
    if (!offers.empty()) {   // всё прокачано — просто идём дальше
        if (index < 0 || index >= (int)offers.size()) return;
        perks.add(offers[index]);
        offers.clear();
    }
    nextLevel();
}

// ближайший живой враг на экране, кроме перечисленных в skip
Enemy* Game::nearestEnemy(V from, float range, const std::vector<unsigned>& skip) {
    Enemy* best = nullptr;
    float bestD = range * range;
    for (auto& e : en) {
        if (e.hp <= 0 || e.p.y < 0) continue;
        if (std::find(skip.begin(), skip.end(), e.id) != skip.end()) continue;
        float d = len2(from, e.p);
        if (d < bestD) { bestD = d; best = &e; }
    }
    return best;
}

// пуля игрока попала во врага: урон, молния, рикошет или пробитие
void Game::hitEnemy(Bullet& b, Enemy& e) {
    b.hit.push_back(e.id);
    e.damage(b.dmg);
    addFx(b.p, 0.15f, 14, sf::Color(255, 240, 120)); // маленькая вспышка попадания

    const int chain = perks.level(Perk::Chain);
    if (chain > 0 && !b.homing && rnd(0, 1) < 0.08f + 0.06f * chain) {
        std::vector<unsigned> used{e.id};
        V from = e.p;
        for (int i = 0; i <= chain; i++) {
            Enemy* next = nearestEnemy(from, 220.f, used);
            if (!next) break;
            next->damage(2.f * shop.damage());
            used.push_back(next->id);
            zaps.push_back({from, next->p, 0.15f});
            from = next->p;
        }
    }

    if (b.bounce > 0) {
        if (Enemy* next = nearestEnemy(b.p, 320.f, b.hit)) {
            b.bounce--;
            V d = next->p - b.p;
            float len = std::max(1.f, length(d));
            b.v = d * (shop.bulletSpeed() / len);
            return;
        }
    }
    if (b.pierce > 0) b.pierce--;
    else b.dead = true;
}

void Game::hurt(Damage damage) {
    if (st != State::Play) return;
    if (barrier.active()) {
        if (damage == Damage::Collision) {
            barrier.stop();
            inv = std::max(inv, 0.7f); // The shield absorbs this impact.
            addFx(pp, 0.4f, 90.f, sf::Color(60, 170, 255));
        }
        return;
    }
    if (inv > 0 || rage > 0) return; // неуязвимость / ярость
    
    lives--;
    wpn = std::max(1, wpn - 1);   // удар сбивает одну ступень оружия
    for (auto& b : bl)            // расчищаем пули рядом, чтобы не получить удар подряд
        if (b.enemy && len2(b.p, pp) < 150.f * 150.f) b.dead = true;
    sfx.play("loselife", 80.f); // <-- Звук потери жизни
    inv = 2.f; // 2 секунды мигания
    addFx(pp, 0.5f, 50, sf::Color(255, 150, 40));
    
    if (lives <= 0) {
        st = State::GameOver;
        sfx.play("gameover", 100.f); // <-- Звук смерти (Game Over)
        if (!saveProgress()) std::cerr << "Could not save progress\n";
    }
}

void Game::onKill(const Enemy& e) {
    score += e.boss ? 500 : 10 * level;
    sfx.play("explosion", 70.f); // <-- Звук взрыва врага
    addFx(e.p, e.boss ? 1.0f : 0.5f, e.boss ? 140.f : 45.f, sf::Color(255, 170, 50)); // взрыв врага
    const int boom = perks.level(Perk::Explosion);
    if (boom > 0) {
        const float radius = 60.f + 25.f * boom;
        addFx(e.p, 0.3f, radius, sf::Color(255, 110, 40));
        for (auto& other : en) {
            if (other.id == e.id || other.hp <= 0) continue;
            float reach = radius + enemyHitRadius(other);
            if (len2(other.p, e.p) < reach * reach) other.damage((1.f + boom) * shop.damage());
        }
    }
    if (e.boss) {
        for (auto& b : bl) if (b.enemy) b.dead = true;   // победа: пули босса исчезают
        addCoins(60.f + 20.f * level);
        if (!saveProgress()) std::cerr << "Could not save progress\n";
        return;
    }
    // усиление оружия: случайный шанс плюс гарантия после серии врагов без него
    if (wpn < 8) {
        const int guarantee = wpn == 1 ? kFirstWeaponKills : kWeaponKills;
        if (++killsNoWeapon >= guarantee || rnd(0, 1) < kWeaponChance) {
            killsNoWeapon = 0;
            dr.push_back({e.p, 1});
            return;
        }
    }
    // Монета 35%, жизнь 0.6%, ярость 2%, энергия 7%.
    float r = rnd(0, 1);
    if (r < 0.35f) dr.push_back({e.p, 0});
    else if (r < 0.356f) dr.push_back({e.p, 2});
    else if (r < 0.376f) dr.push_back({e.p, 3});
    else if (r < 0.446f) dr.push_back({e.p, 4});
}

void Game::update(float dt) {
    if (st == State::PerkChoice || st == State::Victory) choiceDelay = std::max(0.f, choiceDelay - dt);
    if (st != State::Play) return;

    // --- управление: стрелки или WASD ---
    using K = sf::Keyboard::Key;
    V move{0.f, 0.f};
    if (sf::Keyboard::isKeyPressed(K::Left) || sf::Keyboard::isKeyPressed(K::A)) move.x -= 1;
    if (sf::Keyboard::isKeyPressed(K::Right) || sf::Keyboard::isKeyPressed(K::D)) move.x += 1;
    if (sf::Keyboard::isKeyPressed(K::Up) || sf::Keyboard::isKeyPressed(K::W)) move.y -= 1;
    if (sf::Keyboard::isKeyPressed(K::Down) || sf::Keyboard::isKeyPressed(K::S)) move.y += 1;
    focus = sf::Keyboard::isKeyPressed(K::LControl) || sf::Keyboard::isKeyPressed(K::RControl);
    const float len = length(move);
    if (len > 0) { move /= len; dashDir = move; }   // по диагонали не быстрее
    pp += move * (shop.shipSpeed() * (focus ? 0.45f : 1.f) * dt);
    if (dashMove > 0) {
        pp += dashDir * (kDashSpeed * std::min(dt, dashMove));
        dashMove -= dt;
    }
    pp.x = std::clamp(pp.x, 52.f, W - 52.f);
    pp.y = std::clamp(pp.y, 42.f, H - 42.f);
    inv = std::max(0.f, inv - dt);
    rage = std::max(0.f, rage - dt);
    dashT = std::max(0.f, dashT - dt);
    barrier.update(dt);

    // --- автоогонь (в ярости стреляем вдвое быстрее) ---
    fireT -= dt;
    if (fireT <= 0) {
        fireT = shop.fireInterval() * (rage > 0 ? 0.5f : 1.f);
        playerFire(bl, pp, wpn, shop.damage(), shop.bulletSpeed(),
                   perks.level(Perk::Pierce), perks.level(Perk::Ricochet));
        sfx.play("lasershot", 15.f); // <-- Звук выстрела
    }
    // --- дроны по бокам ---
    droneT -= dt;
    if (shop.drones() > 0 && droneT <= 0) {
        droneT = shop.fireInterval() * 2.f;
        for (int i = 0; i < shop.drones(); i++) {
            V at = pp + V(i == 0 ? -84.f : 84.f, 14.f);
            bl.push_back({at, {0.f, -shop.bulletSpeed()}, 0.8f * shop.damage(), false});
        }
    }

    // --- ракеты ---
    const int rockets = perks.level(Perk::Homing);
    if (rockets > 0) {
        missileT -= dt;
        if (missileT <= 0 && nearestEnemy(pp, 2000.f, {})) {
            missileT = rockets == 1 ? 1.6f : rockets == 2 ? 1.1f : 0.75f;
            Bullet m{pp + V(0, -30), {rnd(-250, 250), -350.f}, 3.f * shop.damage(), false};
            m.homing = true;
            bl.push_back(m);
        }
    }
    for (auto& b : bl) {
        if (!b.homing) continue;
        if (Enemy* target = nearestEnemy(b.p, 2000.f, {})) {
            V d = target->p - b.p;
            V wanted = d * (700.f / std::max(1.f, length(d)));
            b.v += (wanted - b.v) * std::min(1.f, 7.f * dt);   // плавный поворот к цели
        }
    }

    // --- пауза перед волной и выход врагов по сценарию ---
    if (introT > 0) {
        introT -= dt;
        if (introT <= 0 && wave == kBossWave) en.push_back(spawnBoss(level));
    } else {
        waveT += dt;
        while (planPos < plan.size() && plan[planPos].time <= waveT) {
            const Spawn& s = plan[planPos++];
            en.push_back(spawnEnemy(level, s.type, s.x));
        }
    }

    // --- враги ---
    for (auto& e : en) updateEnemy(e, dt, pp, level, bl);
    // обычные враги, улетевшие вниз, пропадают
    en.erase(std::remove_if(en.begin(), en.end(), [](const Enemy& e) { return !e.boss && e.p.y > H + 80; }), en.end());

    // --- пули и попадания ---
    updateBullets(bl, dt);
    for (auto& b : bl) {
        if (b.dead) continue;
        if (b.enemy) {
            const float shield = kBarrierRadius + kEnemyBulletRadius;
            const V d = b.p - pp;
            const bool touched = barrier.active() ? len2(b.p, pp) < shield * shield
                                                  : touchesShip(d.x, d.y, kEnemyBulletRadius);
            if (touched) {
                b.dead = true;
                if (barrier.active())
                    addFx(b.p, 0.12f, 12.f, sf::Color(100, 210, 255));
                hurt(Damage::Bullet);
            } else if (!b.grazed && !barrier.active() && inv <= 0 &&
                       touchesShip(d.x, d.y, kEnemyBulletRadius + kGrazeMargin)) {
                b.grazed = true;       // грейз: риск вознаграждается
                score += 5;
                if (barrier.owned()) barrier.addEnergy(0.8f);
                addFx(b.p, 0.12f, 9.f, sf::Color(255, 255, 255));
            }
            continue;
        }
        for (auto& e : en) {
            float r = enemyHitRadius(e);
            if (e.hp > 0 && len2(b.p, e.p) < r * r &&
                std::find(b.hit.begin(), b.hit.end(), e.id) == b.hit.end()) {
                hitEnemy(b, e);
                break;
            }
        }
    }
    removeDeadBullets(bl);

    // --- столкновение с кораблём ---
    for (auto& e : en) {
        if (e.hp <= 0) continue;
        const float shield = kBarrierRadius + enemyRamRadius(e);
        const V d = e.p - pp;
        if (barrier.active() ? len2(e.p, pp) < shield * shield
                             : touchesShip(d.x, d.y, enemyRamRadius(e))) {
            hurt(Damage::Collision);
            if (!e.boss) e.hp = 0;
        }
    }
    // --- смерть врагов (повторяем, пока взрывы убивают новых) ---
    for (bool again = true; again;) {
        again = false;
        for (auto& e : en) {
            if (e.hp > 0 || e.counted) continue;
            e.counted = again = true;
            onKill(e);
        }
    }
    en.erase(std::remove_if(en.begin(), en.end(), [](const Enemy& e) { return e.hp <= 0; }), en.end());

    updateDrops(dt);
    updateEffects(dt);

    // --- конец волны / уровня ---
    if (st != State::Play) return;
    if (clearT > 0) {
        clearT -= dt;
        if (clearT <= 0) finishLevel();
    } else if (introT <= 0 && planPos == plan.size() && en.empty()) {
        if (wave < kBossWave) { wave++; startWave(); }
        else clearT = kLevelClearPause;
    }
}

void Game::updateDrops(float dt) {
    // дропы падают вниз и подбираются касанием; магнит притягивает их
    const int magnet = perks.level(Perk::Magnet);
    const float pull = magnet == 0 ? 0.f : 60.f + 110.f * magnet;
    for (auto& d : dr) {
        V to = pp - d.p;
        float dist = length(to);
        if (dist < pull && dist > 1.f) d.p += to * (std::min(dist, 520.f * dt) / dist);
        else d.p.y += 70 * dt;
    }
    for (auto& d : dr) if (touchesShip(d.p.x - pp.x, d.p.y - pp.y, kPickupRadius)) {
        if (d.kind == 0) {
            addCoins(kCoinValue);
            sfx.play("coin", 60.f); // <-- Звук монеты
            if (!saveProgress()) std::cerr << "Could not save progress\n";
        }
        else if (d.kind == 1) { wpn = std::min(8, wpn + 1); sfx.play("upgrade", 70.f); } // апгрейд оружия
        else if (d.kind == 2) { lives = std::min(9, lives + 1); sfx.play("extralife", 70.f); } // доп жизнь
        else if (d.kind == 3) { rage = 6.f; sfx.play("upgrade", 70.f); } // ярость
        else if (d.kind == 4) { barrier.collectEnergy(); sfx.play("coin", 80.f); } // энергия щита
        d.p.y = 9999; // помечаем на удаление
    }
    dr.erase(std::remove_if(dr.begin(), dr.end(), [](const Drop& d) { return d.p.y > H + 20; }), dr.end());
}

void Game::updateEffects(float dt) {
    for (auto& f : fx) f.t += dt;
    fx.erase(std::remove_if(fx.begin(), fx.end(), [](const Fx& f) { return f.t >= f.life; }), fx.end());
    for (auto& z : zaps) z.t -= dt;
    zaps.erase(std::remove_if(zaps.begin(), zaps.end(), [](const Zap& z) { return z.t <= 0; }), zaps.end());
}

void Game::draw(sf::RenderWindow& window) {
    if (!inRun()) return;

    // Weapons are purple now; blue is reserved for energy spheres.
    static const sf::Color cols[5] = {{255, 210, 40}, {190, 100, 255},
        {80, 230, 90}, {255, 70, 70}, {40, 160, 255}};
    for (auto& d : dr) {
        sf::CircleShape c(10); c.setOrigin({10, 10}); c.setPosition(d.p);
        c.setOutlineThickness(2); c.setOutlineColor(sf::Color::White);
        c.setFillColor(cols[d.kind]);
        window.draw(c);
        if (d.kind == 4) {
            sf::CircleShape core(4.f);
            core.setOrigin({4.f, 4.f}); core.setPosition(d.p);
            core.setFillColor(sf::Color(180, 235, 255));
            window.draw(core);
        }
    }
    drawEnemies(window, en, textures.enemies);
    drawBullets(window, bl, false);

    // корабль мигает, пока действует неуязвимость
    if (st != State::GameOver && (inv <= 0 || std::fmod(inv, 0.2f) < 0.1f)) {
        ship.setPosition(pp);
        ship.setColor(rage > 0 ? sf::Color(255, 140, 140) : sf::Color::White); // в ярости краснеет
        window.draw(ship);
    }
    // дроны
    for (int i = 0; i < shop.drones() && st != State::GameOver; i++) {
        sf::CircleShape d(11.f, 6);
        d.setOrigin({11.f, 11.f}); d.setPosition(pp + V(i == 0 ? -84.f : 84.f, 14.f));
        d.setFillColor(sf::Color(60, 130, 230)); d.setOutlineThickness(2);
        d.setOutlineColor(sf::Color(170, 230, 255));
        window.draw(d);
    }
    if (barrier.active() && st != State::GameOver) {
        sf::CircleShape ring(kBarrierRadius, 64);
        ring.setOrigin({kBarrierRadius, kBarrierRadius});
        ring.setPosition(pp);
        ring.setFillColor(sf::Color(40, 140, 255, 35));
        ring.setOutlineColor(sf::Color(100, 220, 255, 220));
        ring.setOutlineThickness(3.f);
        window.draw(ring);
    }
    // пули врагов поверх всего, чтобы их всегда было видно
    drawBullets(window, bl, true);
    // разряды молнии: ломаная из двух отрезков
    for (auto& z : zaps) {
        V mid = (z.a + z.b) / 2.f + V(rnd(-18, 18), rnd(-18, 18));
        const sf::Color c(160, 220, 255);
        sf::Vertex line[3] = {{z.a, c}, {mid, c}, {z.b, c}};
        window.draw(line, 3, sf::PrimitiveType::LineStrip);
    }
    // взрывы: круг растёт и затухает
    for (auto& f : fx) {
        float k = f.t / f.life, r = f.r * (0.3f + 0.7f * k);
        sf::CircleShape c(r); c.setOrigin({r, r}); c.setPosition(f.p);
        c.setFillColor(sf::Color(f.c.r, f.c.g, f.c.b, (uint8_t)(220 * (1 - k))));
        window.draw(c);
    }
}
