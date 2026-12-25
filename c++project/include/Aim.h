#pragma once
#include "Game.h"
#include <cmath>

// Отделяем наведение от силы удара. Кнопка мыши фиксирует видимое направление.
struct Aim {
    Vec direction{1, 0}, target{1, 0}, previous{}, anchor{};
    bool precise = false;

    void adjust(float radians, Vec mouse) {
        direction = direction.rotatedBy(sf::radians(radians));
        target = direction;
        anchor = mouse;
        precise = true;
    }

    void update(Vec mouse, Vec cue, float dt, bool shift) {
        if (shift) {
            // Один пиксель по горизонтали смещает дальнюю цель на долю пикселя.
            adjust((mouse.x - previous.x) * 0.00025f, mouse);
        } else if (!precise || (mouse - anchor).length() > 8) {
            precise = false;
            Vec delta = mouse - cue;
            if (delta.length() > 40) target = delta.normalized();
            // Поворачиваемся по кратчайшей дуге. Скорость сглаживания учитывает время кадра.
            float angle = std::atan2(direction.cross(target), direction.dot(target));
            float fraction = 1.f - std::exp(-32.f * dt);
            direction = direction.rotatedBy(sf::radians(angle * fraction)).normalized();
        }
        previous = mouse;
    }
};
