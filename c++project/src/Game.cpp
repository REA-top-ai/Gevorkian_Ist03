#include "Game.h"
#include <cmath>
#include <algorithm> // std::min и std::clamp

Game::Game() {
    balls[0].pos = startSpot;
    // Номера читаются по столбцам слева направо. Последняя строка массива задаёт задний ряд.
    const int order[] = {1, 10, 3, 5, 8, 14, 12, 7, 9, 2, 6, 15, 4, 13, 11,
                         16, 17, 18, 19, 20, 21};
    int index = 0;
    for (int col = 0; col < 6; ++col) {
        for (int row = 0; row <= col; ++row) {
            // 0.866 — примерно cos(30°). Смещаем каждый столбец на половину
            // диаметра вверх относительно предыдущего, чтобы получить треугольник.
            float gap = 2 * radius + 0.2f;
            float x = 970 + col * gap * 0.8661f;
            float y = middle.y + (row - col / 2.f) * gap;
            balls[order[index]].pos = {x, y};
            ++index; // Берём следующий номер из массива.
        }
    }
}

void Game::shoot(Vec pull) {
    float length = pull.length(); // Длина вектора равна sqrt(x*x + y*y).
    if (moving || finished || length < 5) return; // Случайный клик игнорируем.

    Vec direction = pull / length; // Вектор длиной 1 задаёт только направление.
    float power = std::min(length, maxPull) / maxPull; // Доля от максимума.
    balls[0].speed = direction * (maxSpeed * power);
    // Игровое приближение без расчёта вращения: первые 15% скорости
    // теряются при скольжении. После контакта сразу переходим к качению.
    rollSpeed = 0.85f * maxSpeed * power;
    for (int i = 0; i < 2; ++i) {
        previousHP[i] = hp[i];
        change[i] = 0;
    }
    extraTurn = false;
    firstHit = -1;
    targetSpeed = {};
    moving = true;
}

// Передаём шары по ссылке (&), чтобы изменить их прямо в массиве игры.
static void collide(Ball& a, Ball& b) {
    Vec delta = b.pos - a.pos;
    float distance = delta.length();
    if (distance >= 2 * radius) return; // Между шарами ещё есть зазор.

    // Нормаль направлена от центра первого шара к центру второго.
    Vec normal = distance > 0 ? delta / distance : Vec{1, 0};
    // За один шаг шары могли немного наложиться. Раздвигаем их поровну.
    Vec shift = normal * ((2 * radius - distance) / 2.f);
    a.pos -= shift;
    b.pos += shift;

    // dot — скалярное произведение: x1*x2 + y1*y2.
    // Оно показывает, с какой скоростью шары сближаются вдоль нормали.
    float approach = (a.speed - b.speed).dot(normal);
    if (approach <= 0) return; // Уже расходятся, повторный удар не нужен.

    // При косом ударе ищем точку первого касания внутри пройденного шага.
    // Это убирает скачки прогноза при небольшом изменении угла или силы.
    Vec relative = a.speed - b.speed;
    Vec axis = relative.normalized();
    float along = delta.dot(axis);
    Vec side = delta - axis * along;
    float chord = std::sqrt(std::max(0.f, 4 * radius * radius - side.lengthSquared()));
    if (chord - along <= relative.length() * step + 0.001f) {
        normal = (side + axis * chord) / (2 * radius);
        approach = relative.dot(normal);
    }

    // Массы равны. Обмениваемся составляющими скорости вдоль нормали.
    // Движение поперёк линии удара при этом не меняется.
    Vec transfer = normal * approach;
    a.speed -= transfer;
    b.speed += transfer;
}

// Для наклонного борта отражаем только скорость поперёк него.
static void bounce(Ball& ball) {
    for (int i = 0; i < 6; ++i) {
        Vec n = normals[i];
        float distance = (ball.pos - pockets[i]).dot(n);
        if (distance >= radius) continue;
        ball.pos += n * (radius - distance); // Убираем пересечение с бортом.
        float toward = ball.speed.dot(n);
        if (toward < 0) ball.speed -= n * (1.85f * toward); // Сохраняем 85% после отскока.
    }
}

void Game::update(std::vector<Pot>* events, bool preview) {
    if (!moving) return;
    // Прогноз заканчивается на первом контакте. До него движется только биток.
    int count = preview ? 1 : ballCount;
    for (int i = 0; i < count; ++i) {
        Ball& ball = balls[i];
        if (!ball.active) continue;
        ball.pos += ball.speed * step; // Путь = скорость × время.

        // Сначала проверяем лузы, иначе борт отбил бы шар от отверстия.
        for (Vec pocket : pockets) {
            if ((ball.pos - pocket).length() < pocketRadius) {
                ball.active = false;
                ball.speed = {};
                if (events) events->push_back({ball.pos, pocket, kind[i]});
                apply(kind[i]); // Цвет забитого шара определяет эффект.
                break;
            }
        }
        if (!ball.active) continue;
        Vec before = ball.speed;
        bounce(ball);
        if (&ball == &balls[0] && firstHit == -1 && before != ball.speed) {
            firstHit = 0;
            contact = ball.pos;
            outgoing = ball.speed;
        }
    }

    // j начинается с i + 1, чтобы каждую пару проверить ровно один раз.
    for (int i = 0; i < count; ++i)
        for (int j = i + 1; j < ballCount; ++j) {
            if (!balls[i].active || !balls[j].active) continue;
            // Пока движется только биток, все пары неподвижных шаров можно пропустить.
            if (balls[i].speed == Vec{} && balls[j].speed == Vec{}) continue;
            Vec before = balls[i].speed;
            collide(balls[i], balls[j]);
            // Запоминаем первый удар до того, как движение передастся другим шарам.
            if (i == 0 && firstHit == -1 && before != balls[0].speed) {
                firstHit = j;
                contact = balls[0].pos;
                outgoing = balls[0].speed;
                targetSpeed = balls[j].speed;
            }
        }

    moving = false; // Ищем хотя бы один шар, который ещё катится.
    for (int i = 0; i < count; ++i) {
        Ball& ball = balls[i];
        if (!ball.active) continue;
        float speed = ball.speed.length();
        float loss = friction * step; // За один шаг теряем лишь долю скорости.
        if (&ball == &balls[0] && firstHit == -1 && speed > rollSpeed) {
            // На границе двух фаз часть шага может остаться на качение.
            float slidingTime = std::min(step, (speed - rollSpeed) / slideFriction);
            loss = slideFriction * slidingTime + friction * (step - slidingTime);
        }
        if (speed <= loss) {
            ball.speed = {}; // Останавливаем, чтобы трение не развернуло шар.
        } else {
            ball.speed *= (speed - loss) / speed; // Сохраняем направление.
            moving = true;
        }
    }
    if (!moving && !preview) finishTurn();
}

// Красный и чёрный бьют по сопернику. Остальные помогают игроку, который бил.
void Game::apply(Kind effect) {
    int enemy = 1 - player;
    if (effect == Attack || effect == Critical) {
        int hit = effect == Attack ? damage : critical;
        int blocked = std::min(hit, armor[enemy]); // Щит не может поглотить больше урона, чем получил.
        armor[enemy] -= blocked;
        hp[enemy] = std::max(0, hp[enemy] - (hit - blocked));
    } else if (effect == Heal) {
        hp[player] = std::min(100, hp[player] + healing);
    } else if (effect == Shield) {
        armor[player] = std::min(30, armor[player] + protection);
    } else if (effect == Extra) {
        extraTurn = true; // Несколько жёлтых за удар дают только один повтор.
    }
}

void Game::finishTurn() {
    bool foul = !balls[0].active;
    // Штраф применяем после всех бонусов. Он обходит щит и отменяет повтор.
    if (foul) hp[player] = std::max(0, hp[player] - penalty);
    for (int i = 0; i < 2; ++i) change[i] = hp[i] - previousHP[i];
    finished = hp[0] == 0 || hp[1] == 0;
    if (finished) return; // При одновременном падении здоровья до нуля будет ничья.
    if (!extraTurn || foul) player = 1 - player;

    // Если атаковать больше нечем, ставим новую пирамиду. Здоровье и щиты остаются.
    bool canAttack = false;
    for (int i = 1; i < ballCount; ++i)
        if (balls[i].active && (kind[i] == Attack || kind[i] == Critical))
            canAttack = true;
    if (!canAttack) {
        balls = Game().balls;
        ++rack;
        return;
    }
    if (!foul) return;

    // Ищем свободное место для битка, начиная с его исходной точки.
    for (float x = startSpot.x; x <= 1300; x += 32) {
        Vec spot{x, middle.y};
        bool free = true;
        for (const Ball& other : balls)
            if (other.active && (other.pos - spot).length() < 2 * radius)
                free = false;
        if (free) {
            balls[0] = Ball{spot}; // Новый биток неподвижен и снова виден.
            return;
        }
    }
}
