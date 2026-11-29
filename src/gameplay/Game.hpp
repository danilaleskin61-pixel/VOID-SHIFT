// [gameplay] Состояние забега: игрок, волны, столкновения, дропы, эффекты.
#pragma once
#include "../common/Common.hpp"
#include "../enemies/Enemy.hpp"
#include "../weapons/Bullet.hpp"
#include "../textures/Textures.hpp"
#include "../audio/Sfx.hpp"
#include "Barrier.hpp"
#include "Perks.hpp"
#include "Waves.hpp"
#include "../shop/Shop.hpp"
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// Экраны игры
enum class State { Menu, Settings, Play, Pause, PerkChoice, Victory, GameOver, Shop };

struct Drop { V p; int kind; };       // 0 coin, 1 weapon, 2 life, 3 rage, 4 energy
struct Fx   { V p; float t, life, r; sf::Color c; };     // вспышка/взрыв (круг, который растёт и гаснет)
struct Zap  { V a, b; float t; };                         // разряд цепной молнии

class Game {
public:
    Game(const Textures& textures, Sfx& sfx);   // sfx — общий проигрыватель звуков из main

    void resetRun();     // новая игра с нуля
    void choosePerk(int index);   // взять улучшение с карточки и начать следующий уровень
    void startEndless();          // после победы: продолжить бесконечно
    bool choiceReady() const { return choiceDelay <= 0.f; }
    const std::vector<Perk>& getOffers() const { return offers; }
    const Perks& getPerks() const { return perks; }
    // надпись в паузе между волнами (пустая, если идёт бой)
    std::wstring banner() const;
    void update(float dt);                  // обновление (работает только в State::Play)
    void draw(sf::RenderWindow& window);    // мир: дропы, враги, пули, корабль, эффекты
    bool inRun() const {
        return st != State::Menu && st != State::Settings &&
               (st != State::Shop || shopReturn != State::Menu);
    }
    void openShop();
    void closeShop();
    bool buy(Item item);
    const Shop& getShop() const { return shop; }
    void dash();         // Shift
    void bomb();         // Space
    float dashReadyIn() const { return dashT; }
    void toggleBarrier();
    bool saveProgress() const;
    const Barrier& getBarrier() const { return barrier; }

    State st = State::Menu;

    // --- данные игрока (читает интерфейс для HUD) ---
    V pp{W / 2, H - 120};
    int lives = 3, coins = 0, wpn = 1, level = 1, wave = 1, score = 0;
    int bombs = 0;       // заряды бомбы (пополняются каждый уровень)
    float inv = 0;       // таймер неуязвимости после удара
    float rage = 0;      // таймер ярости (неуязвимость + быстрая стрельба)
    bool endless = false;

    std::vector<Enemy> en;   // враги (интерфейс рисует по ним полоску босса)

private:
    void startWave();
    void applyShop();
    void addCoins(float amount);
    void nextLevel();
    void finishLevel();
    void enterPerkChoice();
    void updateDrops(float dt);
    void updateEffects(float dt);
    void hitEnemy(Bullet& b, Enemy& e);
    Enemy* nearestEnemy(V from, float range, const std::vector<unsigned>& skip);
    enum class Damage { Bullet, Collision };
    void hurt(Damage damage);
    void loadProgress();
    void onKill(const Enemy& e);     // враг убит: очки, взрыв, дроп
    void addFx(V p, float life, float r, sf::Color c);

    const Textures& textures;
    sf::Sprite ship;
    Sfx& sfx;            // порядок полей = порядок в списке инициализации Game.cpp
    Barrier barrier;
    Shop shop;
    V dashDir{0.f, -1.f};          // последнее направление движения
    float dashT = 0, dashMove = 0, droneT = 0, coinPart = 0;
    bool focus = false;            // Ctrl: медленное точное движение
    State shopReturn = State::Menu;
    std::vector<Bullet> bl;
    std::vector<Drop> dr;
    std::vector<Fx> fx;
    std::vector<Zap> zaps;
    std::vector<Spawn> plan;       // враги текущей волны
    std::size_t planPos = 0;       // сколько из них уже вышло
    Perks perks;
    std::vector<Perk> offers;      // карточки на экране выбора
    float fireT = 0, missileT = 0;
    float waveT = 0;               // время с начала боя в волне
    float introT = 0;              // пауза перед волной
    float clearT = 0;              // пауза после победы над боссом
    int killsNoWeapon = 0;         // врагов подряд без усиления оружия
    float choiceDelay = 0;         // защита от случайного клика на экране выбора
};
