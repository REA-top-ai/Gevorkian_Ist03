#include "Drawing.h"
#include <algorithm>
#include <cmath>
#include <random>

using sf::Color;
const Color gold(241, 196, 120), white(249, 246, 232), muted(157, 181, 182);
const Color dark(12, 24, 31);

// Рисуем текстуры один раз при запуске. Файлы с картинками не нужны.
static sf::Texture texture(bool isWood) {
    sf::Image image(sf::Vector2u{1100, 600});
    std::mt19937 random(17); // Фиксированное начальное число даёт одинаковый узор.
    for (unsigned y = 0; y < 600; ++y) {
        for (unsigned x = 0; x < 1100; ++x) {
            int noise = int(random() % 11) - 5; // Мелкие ворсинки сукна.
            float dx = (float(x) - 550) / 550;
            float dy = (float(y) - 300) / 300;
            int light = noise - int(22 * (dx * dx + dy * dy)); // Затемнение краёв.
            Color pixel(14, 133 + light, 103 + light);
            if (isWood) {
                // Волнистые полоски имитируют волокна дерева.
                int grain = noise + int(9 * std::sin(y * 0.7f + 3 * std::sin(x * 0.024f)));
                pixel = Color(111 + grain, 57 + grain, 34 + grain);
            }
            image.setPixel({x, y}, pixel);
        }
    }
    return sf::Texture(image);
}

Drawing::Drawing(sf::RenderWindow& target)
    : window(target), cloth(texture(false)), wood(texture(true)) {
    // Системный шрифт macOS поддерживает кириллицу.
    if (!font.openFromFile("/System/Library/Fonts/Supplemental/Arial Bold.ttf"))
        throw std::runtime_error("Не найден шрифт Arial Bold");
}

void Drawing::circle(Vec center, float r, Color color) {
    sf::CircleShape shape(r, 48); // 48 сторон делают окружность гладкой.
    shape.setOrigin({r, r}); // Теперь положение фигуры задаётся её центром.
    shape.setPosition(center);
    shape.setFillColor(color);
    window.draw(shape);
}

void Drawing::rect(Vec corner, Vec size, Color color) {
    sf::RectangleShape shape(size);
    shape.setPosition(corner);
    shape.setFillColor(color);
    window.draw(shape);
}

void Drawing::label(std::string text, Vec center, unsigned size, Color color) {
    // Переводим русские строки из UTF-8 во внутренний формат SFML.
    sf::Text line(font, sf::String::fromUtf8(text.begin(), text.end()), size);
    line.setOrigin(line.getLocalBounds().getCenter()); // Центрируем надпись.
    line.setPosition(center);
    line.setFillColor(color);
    window.draw(line);
}

void Drawing::table() {
    // Контур сукна и физические границы используют одни и те же шесть точек.
    sf::ConvexShape hex(6);
    for (int i = 0; i < 6; ++i) hex.setPoint(i, pockets[i]);
    hex.setTexture(&cloth, true);
    for (auto layer : {36, 34, 17, 14}) {
        hex.setOutlineThickness(float(layer));
        if (layer == 36) hex.setOutlineColor(Color(214, 166, 94));
        if (layer == 34) hex.setOutlineColor(Color(101, 51, 30));
        if (layer == 17) hex.setOutlineColor(Color(45, 154, 121));
        if (layer == 14) hex.setOutlineColor(Color(9, 83, 68));
        window.draw(hex);
    }
    Color chalk(220, 255, 234, 58);
    rect({startSpot.x, 130}, {1, 640}, chalk);
    circle(startSpot, 4, chalk);
    circle({970, 450}, 4, chalk);
    for (int i = 0; i < 6; ++i) {
        Vec edge = pockets[(i + 1) % 6] - pockets[i];
        // Текстурированная деревянная вставка идёт вдоль каждой стороны.
        sf::RectangleShape rail({edge.length(), 16});
        rail.setTexture(&wood, true);
        rail.setPosition(pockets[i] - normals[i] * 34.f);
        rail.setRotation(edge.angle());
        window.draw(rail);
        int parts = edge.length() > 500 ? 8 : 4;
        for (int j = 1; j < parts; ++j)
            circle(pockets[i] + edge * (float(j) / parts) - normals[i] * 26.f, 3, gold);
    }
    for (Vec p : pockets) {
        circle(p, 32, Color(49, 29, 22));
        circle(p, 30, gold);
        circle(p, 27, Color(28, 36, 34));
        circle(p, 24, Color(4, 11, 15));
    }
}

// Порядок цветов совпадает с перечислением Kind в Game.h.
const Color paint[] = {white, {239, 58, 68}, {38, 213, 135}, {61, 143, 255},
                       {255, 202, 44}, {24, 21, 37}};
const char* symbol[] = {"", "20", "+", "Щ", "x2", "35"};

void Drawing::ball(Vec center, int number) {
    Kind type = kind[number];
    circle(center + Vec{2, 4}, radius, Color(0, 0, 0, 85));
    circle(center, radius, paint[type]);
    // Полупрозрачные окружности дают мягкую тень у нижнего края.
    for (int i = 0; i < 4; ++i) {
        sf::CircleShape ring(radius - i);
        ring.setPosition(center - Vec{radius - i, radius - i});
        ring.setFillColor(Color::Transparent);
        ring.setOutlineThickness(-1);
        ring.setOutlineColor(Color(0, 0, 0, 78 - i * 19));
        window.draw(ring);
    }
    if (number != 0) {
        circle(center, 7.5f, white);
        label(symbol[type], center, type == Heal ? 15 : 10, dark);
    }
    circle(center + Vec{-6, -7}, 3, Color(255, 255, 255, 165)); // Блик.
}

// Проверяем предполагаемый удар на копии партии. Настоящие шары остаются на месте.
void Drawing::guide(const Game& game, Vec dir, float length) {
    Game trial = game;
    // Пока силу не выбрали, показываем направление при полном замахе.
    trial.shoot(dir * (length < 5 ? maxPull : length));
    Vec center = game.balls[0].pos;
    Vec end = center;
    while (trial.moving && trial.firstHit == -1) {
        trial.update(nullptr, true);
        end = trial.balls[0].pos;
    }
    if (trial.firstHit >= 0) end = trial.contact;
    float distance = (end - center).length();
    for (float d = 22; d < distance - radius; d += 10)
        circle(center + dir * d, 1.6f, Color(255, 255, 255, 185));

    // Полупрозрачный круг отмечает позицию битка при контакте или остановке.
    sf::CircleShape ghost(radius);
    ghost.setOrigin({radius, radius});
    ghost.setPosition(end);
    ghost.setFillColor(Color(255, 255, 255, 36));
    ghost.setOutlineThickness(-1.5f);
    ghost.setOutlineColor(white);
    window.draw(ghost);
    if (trial.firstHit < 0) return;

    // Показываем только начало движения. До следующего препятствия линия прямая.
    auto path = [&](Vec from, Vec speed, Color color, int number) {
        float v = speed.length();
        if (v < 1) return;
        Vec direction = speed / v;
        float limit = std::min({125.f, v * 0.45f, v * v / (2 * friction)});
        for (float d = radius + 5; d <= limit; d += 7) {
            Vec p = from + direction * d;
            for (int k = 0; k < 6; ++k)
                if ((p - pockets[k]).dot(normals[k]) < radius) return;
            for (Vec pocket : pockets)
                if ((p - pocket).length() < pocketRadius) return;
            for (int i = 1; i < ballCount; ++i)
                if (i != number && game.balls[i].active &&
                    (p - game.balls[i].pos).length() < 2 * radius) return;
            circle(p, 2.2f, color);
        }
    };
    path(end, trial.outgoing, white, trial.firstHit);
    int hit = trial.firstHit;
    if (hit > 0) path(game.balls[hit].pos, trial.targetSpeed, gold, hit);
}

void Drawing::cue(const Game& game, Vec dir, float length) {
    Vec center = game.balls[0].pos;
    // Кончик кия отходит назад при увеличении силы.
    Vec tip = center - dir * (23 + 0.45f * std::min(length, maxPull));
    sf::RectangleShape stick({230, 7});
    stick.setOrigin({230, 3.5f});
    stick.setRotation(dir.angle());
    stick.setPosition(tip);
    stick.setFillColor(Color(233, 185, 116));
    window.draw(stick);
    stick.setSize({72, 7}); // Закрашиваем рукоятку поверх дерева.
    stick.setFillColor(Color(84, 40, 23));
    window.draw(stick);
    circle(tip, 4, Color(138, 202, 229));
}

// Возраст эффектов измеряем в секундах, чтобы анимация не зависела от частоты кадров.
void Drawing::advance(float dt) {
    for (Pot& e : effects) e.age += dt;
    effects.erase(std::remove_if(effects.begin(), effects.end(),
                  [](const Pot& e) { return e.age >= 1.1f; }), effects.end());
}

void Drawing::animate() {
    const char* names[] = {"Штраф −10", "Урон 20", "Лечение", "Щит", "Ещё ход", "Крит 35"};
    int rows[6] = {}; // Несколько попаданий в одну лузу показываем разными строками.
    for (const Pot& e : effects) {
        float t = std::min(1.f, e.age / 0.22f);
        Color color = e.type == Critical ? Color(214, 162, 255) : paint[e.type];
        // Шар уменьшается и уходит в центр лузы. Затем разлетаются цветные искры.
        if (t < 1) circle(e.from + (e.pocket - e.from) * t, radius * (1 - t), paint[e.type]);
        float burst = std::min(1.f, e.age / 0.55f);
        for (int j = 0; j < 14; ++j) {
            Vec ray = Vec{1, 0}.rotatedBy(sf::degrees(j * 360.f / 14));
            circle(e.pocket + ray * (22 + burst * (36 + j % 3 * 10)), 4 * (1 - burst), color);
        }
        // Текст сдвигается внутрь поля, иначе верхние лузы закрыли бы счёт.
        Vec offset = (middle - e.pocket).normalized() * (92 + 65 * e.age);
        color.a = static_cast<unsigned char>(255 * std::min(1.f, (1.1f - e.age) * 3));
        int index = 0;
        while (index < 5 && pockets[index] != e.pocket) ++index;
        Vec pos = e.pocket + offset;
        pos.y += (e.pocket.y > middle.y ? -38.f : 38.f) * rows[index]++;
        rect(pos - Vec{58, 15}, {116, 30}, Color(9, 21, 29, color.a));
        label(names[e.type], pos, 16, color);
    }
}

void Drawing::draw(const Game& game, Vec dir, float length, bool aiming, bool precise) {
    window.clear(dark);
    table();
    if (!game.moving && !game.finished) cue(game, dir, length);
    for (int i = 0; i < ballCount; ++i)
        if (game.balls[i].active) ball(game.balls[i].pos, i);

    if (!game.moving && !game.finished) guide(game, dir, length);

    animate();
    rect({0, 0}, {1440, 90}, dark);
    rect({0, 810}, {1440, 90}, dark);
    const Color team[] = {Color(85, 221, 255), Color(255, 163, 80)};
    Color current = game.finished ? gold : team[game.player];
    label("BATTLE  BILLIARDS    /    СТОЛ " + std::to_string(game.rack), {720, 19}, 14, muted);
    std::string turn = game.finished ? "КОНЕЦ МАТЧА" : "ХОД ИГРОКА " + std::to_string(game.player + 1);
    rect({542, 36}, {356, 45}, current);
    label(turn, {720, 58}, 25, dark);
    for (int i = 0; i < 2; ++i) {
        float x = 70 + i * 956.f;
        bool active = !game.finished && i == game.player;
        Color accent = active ? team[i] : muted;
        if (active) {
            rect({x - 18, 8}, {380, 81}, Color(26, 46, 58));
            rect({x - 18, 8}, {5, 81}, accent);
        }
        circle({x + 6, 32}, 5, accent);
        label("Игрок " + std::to_string(i + 1), {x + 64, 32}, 19, accent);
        label(std::to_string(game.hp[i]) + " HP", {x + 309, 32}, 18, white);
        // Длина цветной части полосы пропорциональна оставшемуся здоровью.
        rect({x, 52}, {344, 12}, Color(46, 63, 72));
        rect({x, 52}, {3.44f * game.hp[i], 12}, game.hp[i] > 30 ? paint[Heal] : paint[Attack]);
        for (int j = 1; j < 10; ++j) rect({x + j * 34.4f, 52}, {2, 12}, dark);
        label("Щит  " + std::to_string(game.armor[i]), {x + 30, 78}, 14, Color(129, 193, 255));
        rect({x + 66, 76}, {game.armor[i] * 4.f, 4}, paint[Shield]);
        int diff = game.change[i];
        if (diff != 0) {
            std::string sign = diff > 0 ? "+" : "";
            label(sign + std::to_string(diff) + " HP", {x + 200, 32}, 16,
                  diff > 0 ? paint[Heal] : Color(255, 121, 112));
        }
    }

    // Краткая памятка остаётся перед глазами во время прицеливания.
    const char* effects[] = {"Штраф −10 HP", "Урон 20", "Лечение +15", "Щит +15", "Ещё ход", "Крит 35"};
    const Kind order[] = {Attack, Critical, Heal, Shield, Extra, Cue};
    for (int i = 0; i < 6; ++i) {
        float x = 122 + 218.f * i;
        Kind type = order[i];
        circle({x, 831}, 9, muted);
        circle({x, 831}, 8, paint[type]);
        label(effects[type], {x + 76, 831}, 15, white);
    }
    label("СИЛА", {83, 874}, 13, muted);
    rect({125, 870}, {190, 8}, Color(45, 70, 76));
    rect({125, 870}, {length, 8}, gold);
    std::string hint = "ЛКМ и тяни назад для удара     /     Shift или стрелки — точный прицел";
    if (precise) hint = "ТОЧНО   /   Shift + мышь влево или вправо     /     ЛКМ — замах";
    if (aiming) hint = "Тяни назад для замаха     /     ПКМ — отмена";
    if (length >= 5) hint = "Удар " + std::to_string(int(length * 100 / maxPull)) +
                             "%     /     Отпусти ЛКМ     /     ПКМ — отмена";
    if (game.moving) hint = "Шары в движении";
    if (game.finished) {
        rect({460, 390}, {520, 120}, dark);
        std::string result = "Ничья";
        if (game.hp[0] != game.hp[1])
            result = game.hp[0] > 0 ? "Победил игрок 1" : "Победил игрок 2";
        label(result, {720, 429}, 30, gold);
        label("Нажми R для реванша", {720, 477}, 19, white);
        hint = "Партия завершена";
    }
    label(hint, {720, 874}, 16, white);
    label("R   /   Новая партия", {1290, 874}, 16, muted);
}
