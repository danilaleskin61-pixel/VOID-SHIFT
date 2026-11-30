// [textures] Загрузка всех картинок игры в одном месте.
#pragma once
#include "../common/Common.hpp"
#include <SFML/Graphics.hpp>
#include <array>

// Все картинки обрезаются по видимой части, поэтому прозрачные поля в PNG
// не влияют ни на размер, ни на центр спрайта.
struct Textures {
    sf::Texture ship, bullet, drone, droneFiring, rocket, mine;
    std::array<sf::Texture, 9> enemies;                 // по типам из Waves.hpp
    std::array<std::array<sf::Texture, 2>, 4> bosses;   // [вид][обычный/усиленный]
    std::array<sf::Texture, 5> bonuses;                 // монета, оружие, жизнь, ярость, энергия
    std::array<sf::Texture, 4> backgrounds;             // по локациям
    std::array<sf::Texture, 3> meteors, planets, stations;
    // части картинки связки: дрон и луч между дронами
    sf::IntRect linkDrone, linkBeam;

    // false, если какого-то файла нет. Новые текстуры добавляй сюда.
    bool load();
};

// Рисует картинку с центром в pos так, чтобы большая сторона была равна size пикселей.
void drawArt(sf::RenderWindow& window, const sf::Texture& art, V pos, float size,
             float degrees = 0.f, sf::Color color = sf::Color::White,
             const sf::RenderStates& states = sf::RenderStates::Default);
