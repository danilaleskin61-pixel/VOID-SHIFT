// [music] Музыка: трек меню, перемешанный плейлист уровней и тема босса.
#pragma once
#include <SFML/Audio.hpp>
#include <filesystem>
#include <vector>

// Что сейчас должно звучать. Keep — оставить как есть (пауза).
enum class Scene { Menu, Level, Boss, Silence, Keep };

class MusicPlayer {
public:
    using Path = std::filesystem::path;

    // Ищет в папке synth rock (по кругу), boss_drop_loop (один раз) и combat_loop (по кругу после него).
    void load(const Path& folder);
    // true, если это файл музыки из load(), а не короткий звук
    static bool isTheme(const Path& file);
    void loadPlaylist(const Path& folder);   // все треки из папки в случайном порядке
    void update(Scene scene, float dt);      // звать каждый кадр; смена музыки плавная

private:
    void enter(Scene next);
    void playLevelTrack();                   // следующий по очереди трек плейлиста
    void applyVolumes();

    sf::Music menu, level, drop, loop;
    std::vector<Path> list;
    std::size_t next = 0;                    // какой трек плейлиста играть следующим
    Scene scene = Scene::Silence;
    bool menuReady = false, dropReady = false, loopReady = false, loopStarted = false;
    float menuGain = 0, levelGain = 0, bossGain = 0;   // 0..1: плавное появление и затухание
};
