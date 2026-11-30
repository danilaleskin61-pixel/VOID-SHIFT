// [background-effects] Фон локации + звёзды, метеориты, планеты и станции.
#pragma once
#include "../common/Common.hpp"
#include "../textures/Textures.hpp"
#include <vector>

// Объект заднего плана
struct Body {
    V p;                          // позиция
    float size, speed, rot, spin; // размер, скорость вниз, угол и вращение
    const sf::Texture* art;
};

class Background {
public:
    explicit Background(const Textures& textures);

    void setTheme(int theme);     // локация 0..3
    // menuLike = true в меню: метеоритов больше, чтобы фон был живее
    void update(float dt, bool menuLike);
    void draw(sf::RenderWindow& window);

private:
    void spawnLarge(float y);

    const Textures& tex;
    int theme = 0;
    float time = 0;
    float bodyT = 8;       // таймер до новой планеты/станции
    float rockT = 0;       // таймер до нового метеорита
    std::vector<Body> large, rocks;
    std::vector<V> stars;
};
