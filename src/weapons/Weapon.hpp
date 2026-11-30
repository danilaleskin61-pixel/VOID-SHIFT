// [weapons] Стрельба, движение и отрисовка пуль.
#pragma once
#include "Bullet.hpp"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <vector>

// Выстрел игрока. level = число пуль веером (1..8) — это и есть "скейл оружия".
void playerFire(std::vector<Bullet>& bl, V pos, int level, float damage, float speed,
                int pierce = 0, int bounce = 0);

// Выстрел врага под углом ang (радианы) со скоростью sp.
void enemyShoot(std::vector<Bullet>& bl, V pos, float ang, float sp);

// Двигает пули; вылетевшие за экран помечает dead.
void updateBullets(std::vector<Bullet>& bl, float dt);

// Удаляет помеченные пули.
void removeDeadBullets(std::vector<Bullet>& bl);

// enemy = true рисует только вражеские пули, false — только наши
// art — картинка нашей пули (если nullptr, рисуются голубые круги)
void drawBullets(sf::Ren    derWindow& window, const std::vector<Bullet>& bl, bool enemy,
                 const sf::Texture* art = nullptr);
