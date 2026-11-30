// [sfx] Короткие звуки: выстрел, взрыв, монетка, апгрейд, клик кнопки, конец уровня.
#pragma once
#include <SFML/Audio.hpp>
#include <list>
#include <map>
#include <string>

class Sfx {
public:
    bool load(const std::string& name, const std::string& file);   // например load("coin", "assets/sfx/coin.wav")
    void play(const std::string& name, float volume = 100.f);      // проиграть по имени
    void setMasterVolume(float v) { master = v; }                  // общий ползунок громкости 0..100

private:
    static constexpr std::size_t kMaxVoices = 48;

    std::map<std::string, sf::SoundBuffer> buffers;
    std::list<sf::Sound> playing;    // list, чтобы звуки не перемещались в памяти
    float master = 100.f;
};
