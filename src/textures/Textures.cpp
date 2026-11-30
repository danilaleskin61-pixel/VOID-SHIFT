// [textures]
#include "Textures.hpp"
#include <algorithm>
#include <iostream>
#include <string>

namespace {
// прямоугольник, в котором есть видимые пиксели
sf::IntRect visibleArea(const sf::Image& image) {
    const auto size = image.getSize();
    unsigned left = size.x, top = size.y, right = 0, bottom = 0;
    for (unsigned y = 0; y < size.y; y++)
        for (unsigned x = 0; x < size.x; x++)
            if (image.getPixel({x, y}).a > 40) {
                left = std::min(left, x); right = std::max(right, x);
                top = std::min(top, y);   bottom = std::max(bottom, y);
            }
    if (right < left) return {{0, 0}, {(int)size.x, (int)size.y}};
    return {{(int)left, (int)top}, {(int)(right - left + 1), (int)(bottom - top + 1)}};
}

bool loadArt(sf::Texture& texture, const std::string& name, bool crop = true) {
    const std::string path = "assets/textures/" + name;
    sf::Image image;
    if (!image.loadFromFile(path) ||
        !texture.loadFromImage(image, false, crop ? visibleArea(image) : sf::IntRect{})) {
        std::cerr << "Missing texture: " << path << '\n';
        return false;
    }
    texture.setSmooth(true);                    // большие картинки сильно уменьшаются:
    (void)texture.generateMipmap();             // сглаживание убирает рябь
    return true;
}
}  // namespace

bool Textures::load() {
    bool ok = loadArt(ship, "spacecraft.png");
    ok &= loadArt(bullet, "bullet.png");
    ok &= loadArt(drone, "ally/support_drone.png");
    ok &= loadArt(droneFiring, "ally/support_drone_firing.png");
    ok &= loadArt(rocket, "effects/ship_rocket.png");
    ok &= loadArt(mine, "effects/enemy_mine.png");

    const char* enemyFiles[] = {"basic", "weaver", "shooter", "kamikaze", "link_pair",
                                "sniper", "phantom", "miner", "repair"};
    for (std::size_t i = 0; i < enemies.size(); i++)
        ok &= loadArt(enemies[i], std::string("enemies/enemy_") + enemyFiles[i] + ".png");

    const char* bossFiles[] = {"boss", "boss_hive_queen", "boss_laser_guard", "boss_rammer"};
    for (std::size_t i = 0; i < bosses.size(); i++) {
        ok &= loadArt(bosses[i][0], std::string("bosses/") + bossFiles[i] + ".png");
        ok &= loadArt(bosses[i][1], std::string("bosses/") + bossFiles[i] + "_elite.png");
    }

    const char* bonusFiles[] = {"coin", "weapon", "life", "rage", "energy"};
    for (std::size_t i = 0; i < bonuses.size(); i++)
        ok &= loadArt(bonuses[i], std::string("bonuses/bonus_") + bonusFiles[i] + ".png");

    const char* levelFiles[] = {"level1_space.jpg", "level2_hive.png",
                                "level3_laser_frontier.png", "level4_scrapyard.png"};
    for (std::size_t i = 0; i < backgrounds.size(); i++)
        ok &= loadArt(backgrounds[i], std::string("backgrounds/") + levelFiles[i], false);

    const char* meteorFiles[] = {"cratered", "ore", "split"};
    const char* planetFiles[] = {"ice", "hive", "scrapyard"};
    const char* stationFiles[] = {"defense", "hive", "wreck"};
    for (int i = 0; i < 3; i++) {
        ok &= loadArt(meteors[i], std::string("decor/meteorite_") + meteorFiles[i] + ".png");
        ok &= loadArt(planets[i], std::string("decor/planet_") + planetFiles[i] + ".png");
        ok &= loadArt(stations[i], std::string("decor/station_") + stationFiles[i] + ".png");
    }
    if (!ok) {
        std::cout << "Не найдены текстуры в assets/textures\n";
        return false;
    }
    // картинка связки: дрон | луч | дрон
    const auto s = enemies[4].getSize();
    const int droneW = static_cast<int>(s.x * 0.315f);
    linkDrone = {{0, 0}, {droneW, (int)s.y}};
    linkBeam = {{static_cast<int>(s.x * 0.34f), static_cast<int>(s.y * 0.48f)},
                {static_cast<int>(s.x * 0.32f), static_cast<int>(s.y * 0.20f)}};
    return true;
}

void drawArt(sf::RenderWindow& window, const sf::Texture& art, V pos, float size,
             float degrees, sf::Color color, const sf::RenderStates& states) {
    sf::Sprite sprite(art);
    const V s(art.getSize());
    sprite.setOrigin(s / 2.f);
    const float scale = size / std::max(s.x, s.y);
    sprite.setScale({scale, scale});
    sprite.setPosition(pos);
    sprite.setRotation(sf::degrees(degrees));
    sprite.setColor(color);
    window.draw(sprite, states);
}
