// [music]
#include "Music.hpp"
#include "../common/Common.hpp"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>

namespace {
// громкость 0..100; тема босса сведена громче остальных, поэтому тише
constexpr float kMenuVolume = 55.f;
constexpr float kLevelVolume = 35.f;
constexpr float kBossVolume = 47.f;
constexpr float kFadeIn = 1.2f, kFadeOut = 1.8f;   // секунды

bool isAudio(const std::filesystem::path& file) {
    auto ext = file.extension().u8string();
    for (auto& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    const std::string e(ext.begin(), ext.end());
    return e == ".mp3" || e == ".ogg" || e == ".wav" || e == ".flac";
}

// имя без расширения: регистр, пробелы и дефисы не важны ("Synth Rock" -> "synth_rock")
std::string key(const std::filesystem::path& file) {
    const auto stem = file.stem().u8string();
    std::string s(stem.begin(), stem.end());
    for (auto& c : s)
        c = (c == ' ' || c == '-') ? '_' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::filesystem::path find(const std::filesystem::path& folder, const std::string& name) {
    std::error_code ec;
    for (const auto& f : std::filesystem::directory_iterator(folder, ec))
        if (isAudio(f.path()) && key(f.path()) == name) return f.path();
    return folder / (name + ".mp3");   // не нашли: open() сообщит, чего не хватает
}

bool open(sf::Music& m, const std::filesystem::path& file, bool looping) {
    if (!m.openFromFile(file)) {
        std::cerr << "Нет музыки: " << file.filename().u8string().c_str() << '\n';
        return false;
    }
    m.setLooping(looping);
    return true;
}
}  // namespace

bool MusicPlayer::isTheme(const Path& file) {
    const auto k = key(file);
    return k == "synth_rock" || k == "boss_drop_loop" || k == "combat_loop";
}

void MusicPlayer::load(const Path& folder) {
    menuReady = open(menu, find(folder, "synth_rock"), true);
    dropReady = open(drop, find(folder, "boss_drop_loop"), false);
    loopReady = open(loop, find(folder, "combat_loop"), true);   // открыт заранее: переход без задержки
}

void MusicPlayer::loadPlaylist(const Path& folder) {
    list.clear();
    std::error_code ec;
    for (const auto& f : std::filesystem::directory_iterator(folder, ec)) {
        if (!isAudio(f.path())) continue;
        sf::Music probe;
        if (probe.openFromFile(f.path())) list.push_back(f.path());   // битые файлы пропускаем
    }
    std::shuffle(list.begin(), list.end(), rng);   // порядок выбирается при запуске игры
    next = 0;
}

void MusicPlayer::playLevelTrack() {
    if (list.empty()) return;
    const Path file = list[next];
    next = (next + 1) % list.size();               // после последнего снова первый
    if (!open(level, file, false)) return;
    applyVolumes();
    level.play();
}

void MusicPlayer::applyVolumes() {
    menu.setVolume(kMenuVolume * menuGain);
    level.setVolume(kLevelVolume * levelGain);
    drop.setVolume(kBossVolume * bossGain);
    loop.setVolume(kBossVolume * bossGain);
}

// новая музыка начинается с тишины; старая затухает в update()
void MusicPlayer::enter(Scene s) {
    scene = s;
    if (s == Scene::Menu && menuReady && menu.getStatus() != sf::SoundSource::Status::Playing) {
        menuGain = 0;
        applyVolumes();
        menu.play();
    }
    if (s == Scene::Level) {                       // каждый уровень — со следующего трека
        level.stop();
        levelGain = 0;
        playLevelTrack();
    }
    if (s == Scene::Boss) {
        drop.stop(); loop.stop();
        bossGain = 0;
        loopStarted = false;
        applyVolumes();
        if (dropReady) drop.play();
    }
}

void MusicPlayer::update(Scene s, float dt) {
    if (s != Scene::Keep && s != scene) enter(s);
    const auto stopped = sf::SoundSource::Status::Stopped;
    // трек кончился раньше уровня — следующий по очереди
    if (scene == Scene::Level && level.getStatus() == stopped) playLevelTrack();
    // вступление босса доиграло — дальше боевой цикл
    if (scene == Scene::Boss && !loopStarted && loopReady && drop.getStatus() == stopped) {
        loopStarted = true;
        loop.play();
    }
    // перекрёстное затухание: нужная музыка нарастает, остальная стихает и выключается
    auto fade = [dt](float& gain, bool on) {
        gain = std::clamp(gain + (on ? dt / kFadeIn : -dt / kFadeOut), 0.f, 1.f);
        return !on && gain <= 0.f;
    };
    if (fade(menuGain, scene == Scene::Menu)) menu.stop();
    if (fade(levelGain, scene == Scene::Level)) level.stop();
    if (fade(bossGain, scene == Scene::Boss)) { drop.stop(); loop.stop(); }
    applyVolumes();
}
