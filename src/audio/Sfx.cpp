// [sfx]
#include "Sfx.hpp"

bool Sfx::load(const std::string& name, const std::string& file) {
    return buffers[name].loadFromFile(file);
}

void Sfx::play(const std::string& name, float volume) {
    auto it = buffers.find(name);
    if (it == buffers.end()) return;
    // убираем уже доигравшие звуки
    playing.remove_if([](const sf::Sound& s) { return s.getStatus() == sf::SoundSource::Status::Stopped; });
    if (playing.size() >= kMaxVoices) playing.pop_front();   // в плотном бою глушим самый старый
    playing.emplace_back(it->second);
    playing.back().setVolume(volume * master / 100.f);
    playing.back().play();
}
