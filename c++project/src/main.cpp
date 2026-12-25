#include "Drawing.h"
#include "Aim.h"
#include <algorithm>

// При растягивании окна сохраняем пропорции стола и круглую форму шаров.
void resize(sf::RenderWindow& window) {
    Vec size(window.getSize());
    if (size.x == 0 || size.y == 0) return;
    float scale = std::min(size.x / 1440, size.y / 900);
    sf::View view(middle, size / scale);
    window.setView(view);
}

int main() {
    Vec screen(sf::VideoMode::getDesktopMode().size);
    float scale = std::min(screen.x * 0.97f / 1440, screen.y * 0.88f / 900);
    sf::RenderWindow window(sf::VideoMode(sf::Vector2u(Vec{1440, 900} * scale)), "Battle Billiards");
    resize(window);
    window.setFramerateLimit(120);
    Game game;
    Drawing drawing(window);
    window.requestFocus();
    sf::Clock clock;
    float elapsed = 0;
    bool aiming = false;
    bool leftShift = false, rightShift = false;
    using Key = sf::Keyboard::Scancode;
    Vec start{};
    Aim aim;
    // Координаты мыши переводим из пикселей окна в координаты стола.
    Vec mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
    auto pullBack = [&](Vec mouse) {
        return std::clamp((start - mouse).dot(aim.direction), 0.f, maxPull);
    };

    while (window.isOpen()) {
        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) { window.close(); break; }
            if (event->is<sf::Event::Resized>()) { resize(window); aiming = false; }
            if (event->is<sf::Event::FocusLost>()) aiming = leftShift = rightShift = false;
            // Используем координаты самого события, включая движение с зажатой кнопкой.
            if (auto move = event->getIf<sf::Event::MouseMoved>())
                mouse = window.mapPixelToCoords(move->position);
            if (auto key = event->getIf<sf::Event::KeyReleased>()) {
                if (key->scancode == Key::LShift) leftShift = false;
                if (key->scancode == Key::RShift) rightShift = false;
            }

            if (auto key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->scancode == Key::LShift) leftShift = true;
                if (key->scancode == Key::RShift) rightShift = true;
                if (key->scancode == Key::Escape) aiming = false;
                if (key->scancode == Key::R) {
                    game = Game();
                    aim = Aim();
                    drawing.effects.clear();
                    aiming = false;
                }
                // Стрелки работают и при уже натянутом кие.
                if (!game.moving && !game.finished) {
                    if (key->scancode == Key::Left) aim.adjust(-0.0005f, mouse);
                    if (key->scancode == Key::Right) aim.adjust(0.0005f, mouse);
                }
            }
            if (auto press = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (press->button == sf::Mouse::Button::Right) aiming = false;
                if (press->button == sf::Mouse::Button::Left && !game.moving && !game.finished) {
                    mouse = start = window.mapPixelToCoords(press->position);
                    aiming = true; // Сохраняем именно тот угол, который игрок видел на экране.
                }
            }
            if (auto release = event->getIf<sf::Event::MouseButtonReleased>()) {
                if (aiming && release->button == sf::Mouse::Button::Left) {
                    mouse = window.mapPixelToCoords(release->position);
                    game.shoot(aim.direction * pullBack(mouse));
                    aiming = false;
                    if (game.moving) aim.precise = false;
                }
            }
        }
        if (!window.isOpen()) break;

        float dt = std::min(clock.restart().asSeconds(), 0.1f);
        drawing.advance(dt); // Анимации продолжаются и после остановки шаров.
        elapsed += dt;
        while (elapsed >= step) {
            game.update(&drawing.effects);
            elapsed -= step;
        }

        bool shift = leftShift || rightShift;
        if (!aiming && !game.moving && !game.finished)
            aim.update(mouse, game.balls[0].pos, dt, shift);
        else aim.previous = mouse;

        drawing.draw(game, aim.direction, aiming ? pullBack(mouse) : 0.f, aiming, aim.precise);
        window.display();
    }
}
