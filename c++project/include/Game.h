#pragma once // Не подключать этот файл дважды в одном исходном файле.

#include <SFML/System/Vector2.hpp>
#include <array>
#include <vector>

// Вектор хранит два числа float. Для точки это x и y, для скорости — vx и vy.
using Vec = sf::Vector2f;

// Координаты отсчитываются от левого верхнего угла. Ось Y направлена вниз.
constexpr Vec middle{720, 450}, startSpot{470, 450};
constexpr int ballCount = 22; // Биток и шесть рядов по 1, 2, 3, 4, 5, 6 шаров.
constexpr float radius = 14;       // Радиус каждого шара в пикселях.
constexpr float pocketRadius = 29; // На таком расстоянии от центра лузы шар падает.
constexpr float maxPull = 190;     // Дальше тянуть мышь уже нет смысла.
constexpr float maxSpeed = 1380;    // Максимальная скорость битка, пикселей в секунду.
constexpr float friction = 145;    // Потеря скорости за секунду качения.
constexpr float slideFriction = 860; // Пока биток скользит, скорость падает быстрее.
constexpr float step = 1.f / 480;  // Длительность одного шага физики в секундах.

inline const std::array<Vec, 6> pockets = {{
    {260, 130}, {1180, 130}, {1380, 450},
    {1180, 770}, {260, 770}, {60, 450}
}};

// Вершины идут по часовой стрелке. Поворот стороны на 90° даёт нормаль внутрь стола.
inline Vec inward(int i) {
    Vec edge = pockets[(i + 1) % 6] - pockets[i];
    return Vec{-edge.y, edge.x}.normalized();
}
inline const std::array<Vec, 6> normals = {
    inward(0), inward(1), inward(2), inward(3), inward(4), inward(5)
};

// Индекс шара определяет его действие. Эту таблицу используют и игра, и графика.
enum Kind { Cue, Attack, Heal, Shield, Extra, Critical };
inline constexpr Kind kind[] = {
    Cue, Attack, Heal, Attack, Shield, Attack, Extra, Critical,
    Critical, Attack, Shield, Attack, Heal, Attack, Extra, Attack,
    Shield, Attack, Heal, Critical, Attack, Extra
};
constexpr int damage = 20, critical = 35, healing = 15, protection = 15, penalty = 10;

struct Ball {
    Vec pos{};          // Центр шара.
    Vec speed{};        // По умолчанию обе составляющие скорости равны нулю.
    bool active = true; // Забитый шар перестаём рисовать и двигать.
};

// Сохраняем попадание даже при нескольких забитых шарах за один кадр.
struct Pot {
    Vec from, pocket;
    Kind type;
    float age = 0;
};

class Game {
public:
    std::array<Ball, ballCount> balls; // Индекс 0 — биток, остальные индексы — номера шаров.
    int hp[2] = {100, 100};    // Здоровье каждого игрока.
    int armor[2] = {};         // Щит поглощает входящий урон.
    int change[2] = {};        // Изменение здоровья за последний ход.
    int rack = 1;              // Номер пирамиды в текущем поединке.
    int player = 0;            // Нумерация с нуля, на экране прибавляем единицу.
    bool moving = false;       // Пока шары движутся, второй удар запрещён.
    bool finished = false;

    Game();                    // Конструктор расставляет шары в начале партии.
    void shoot(Vec pull);
    void update(std::vector<Pot>* events = nullptr, bool preview = false);             // Один маленький шаг, а не целый кадр.
    int firstHit = -1;         // -1 — пока ничего, 0 — борт, 1..21 — номер шара.
    Vec contact{};             // Положение битка в момент первого контакта.
    Vec outgoing{}, targetSpeed{}; // Скорости сразу после контакта.

private:
    float rollSpeed = 0;       // Ниже этой скорости биток переходит к качению.
    bool extraTurn = false;    // Жёлтый шар даёт ещё один удар.
    int previousHP[2] = {};    // Запоминаем здоровье до удара.
    void apply(Kind effect);
    void finishTurn();
};
