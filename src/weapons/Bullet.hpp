// [weapons] Одна пуля (и игрока, и врага).
#pragma once
#include "../common/Common.hpp"
#include <vector>

struct Bullet {
    V p, v;             // позиция и скорость (пикселей в секунду)
    float dmg;          // урон
    bool enemy;         // true — пуля врага, false — пуля игрока
    bool dead = false;  // помечена на удаление
    bool grazed = false;          // уже засчитан "грейз" (пролетела впритирку)
    int pierce = 0;     // сколько ещё врагов пуля пройдёт насквозь
    int bounce = 0;     // сколько ещё раз перелетит на соседнего врага
    bool homing = false;          // самонаводящаяся ракета
    std::vector<unsigned> hit{};  // id уже задетых врагов, чтобы не бить дважды
};
