// [background-effects]
#include "Background.hpp"
#include <algorithm>
#include <cmath>

Background::Background(const Textures& t) : tex(t) {
    for (int i = 0; i < 70; i++) stars.push_back({rnd(0, W), rnd(0, H)});
    spawnLarge(180.f);
}

void Background::setTheme(int value) {
    if (value == theme) return;
    theme = value;
    large.clear(); rocks.clear();
    spawnLarge(160.f);
    bodyT = rnd(14, 22);
}

// планета или станция, подходящая локации; держим ближе к краям, чтобы не мешала бою
void Background::spawnLarge(float y) {
    // пары {планета, станция} для локаций: пограничье, улей, лазерный рубеж, свалка
    static const int planet[4] = {0, 1, 0, 2}, station[4] = {0, 1, 0, 2};
    const bool isPlanet = rng() % 2 == 0;
    const sf::Texture* art = isPlanet ? &tex.planets[planet[theme]] : &tex.stations[station[theme]];
    const float x = rng() % 2 ? rnd(140, 400) : rnd(W - 400, W - 140);
    large.push_back({{x, y}, rnd(170, 300), rnd(16, 26), isPlanet ? 0.f : rnd(-20, 20),
                     isPlanet ? 0.f : rnd(-3, 3), art});
}

void Background::update(float dt, bool menuLike) {
    time += dt;
    for (std::size_t i = 0; i < stars.size(); i++) {
        stars[i].y += (i % 3 == 0 ? 110.f : 45.f) * dt;   // два слоя звёзд разной скорости
        if (stars[i].y > H) stars[i] = {rnd(0, W), 0.f};
    }
    rockT -= dt; bodyT -= dt;
    if (rockT <= 0) {
        rockT = menuLike ? rnd(0.5f, 1.0f) : rnd(1.6f, 3.2f);
        const float size = rnd(18, 62);
        rocks.push_back({{rnd(0, W), -60.f}, size, 40.f + size * 1.8f, rnd(0, 360), rnd(-50, 50),
                         &tex.meteors[rng() % 3]});
    }
    if (bodyT <= 0 && large.empty()) {   // крупный объект всегда один
        spawnLarge(-200.f);
        bodyT = rnd(14, 22);
    }
    for (auto* list : {&large, &rocks}) {
        for (auto& b : *list) { b.p.y += b.speed * dt; b.rot += b.spin * dt; }
        list->erase(std::remove_if(list->begin(), list->end(),
                    [](const Body& b) { return b.p.y > H + b.size; }), list->end());
    }
}

void Background::draw(sf::RenderWindow& window) {
    // фон закрывает экран с небольшим запасом и медленно "плывёт"
    const sf::Texture& back = tex.backgrounds[theme];
    sf::Sprite sprite(back);
    const V s(back.getSize());
    const float scale = std::max(W / s.x, H / s.y) * 1.06f;
    sprite.setOrigin(s / 2.f);
    sprite.setScale({scale, scale});
    sprite.setPosition({W / 2, H / 2 + std::sin(time * 0.15f) * 18.f});
    sprite.setColor(sf::Color(205, 205, 205));    // темнее, чтобы пули читались
    window.draw(sprite);

    sf::RectangleShape star({2.f, 2.f});
    for (std::size_t i = 0; i < stars.size(); i++) {
        star.setPosition(stars[i]);
        star.setFillColor(sf::Color(255, 255, 255, i % 3 == 0 ? 150 : 80));
        window.draw(star);
    }
    // декор приглушён: он не должен выглядеть как враг
    for (const auto& b : large) drawArt(window, *b.art, b.p, b.size, b.rot, sf::Color(130, 130, 150, 225));
    for (const auto& b : rocks) drawArt(window, *b.art, b.p, b.size, b.rot, sf::Color(145, 140, 155, 235));
}
