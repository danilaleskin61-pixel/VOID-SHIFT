// [weapons]
#include "Weapon.hpp"
#include <SFML/Graphics/CircleShape.hpp>
#include <algorithm>
#include <cmath>

void playerFire(std::vector<Bullet>& bl, V pos, int level, float damage, float speed,
                int pierce, int bounce) {
    for (int i = 0; i < level; i++) {
        // плотный веер: пули стартуют рядом и расходятся всего на 3.5°
        const float offset = i - (level - 1) / 2.f;
        float a = offset * 3.5f * PI / 180.f;
        Bullet b{pos + V(offset * 9.f, -42), {std::sin(a) * speed, -std::cos(a) * speed}, damage, false};
        b.pierce = pierce;
        b.bounce = bounce;
        bl.push_back(b);
    }
}

void enemyShoot(std::vector<Bullet>& bl, V pos, float ang, float sp) {
    bl.push_back({pos, {std::cos(ang) * sp, std::sin(ang) * sp}, 1.f, true});
}

void updateBullets(std::vector<Bullet>& bl, float dt) {
    for (auto& b : bl) {
        b.p += b.v * dt;
        if (b.p.x < -50 || b.p.x > W + 50 || b.p.y < -50 || b.p.y > H + 50) b.dead = true;
    }
}

void removeDeadBullets(std::vector<Bullet>& bl) {
    bl.erase(std::remove_if(bl.begin(), bl.end(), [](const Bullet& b) { return b.dead; }), bl.end());
}

void drawBullets(sf::RenderWindow& window, const std::vector<Bullet>& bl, bool enemy) {
    // две фигуры на все пули: так быстрее, чем создавать новую каждый раз
    sf::CircleShape outer(enemy ? 8.f : 5.f);
    outer.setOrigin({outer.getRadius(), outer.getRadius()});
    sf::CircleShape core(4.f);
    core.setOrigin({4.f, 4.f});
    core.setFillColor(sf::Color(255, 245, 235));
    for (auto& b : bl) {
        if (b.enemy != enemy) continue;
        // розовые с белым центром — вражеские, голубые — наши, оранжевые — ракеты
        outer.setFillColor(enemy ? sf::Color(255, 50, 120)
                           : b.homing ? sf::Color(255, 190, 60) : sf::Color(120, 230, 255, 190));
        outer.setPosition(b.p);
        window.draw(outer);
        if (enemy) { core.setPosition(b.p); window.draw(core); }
    }
}
