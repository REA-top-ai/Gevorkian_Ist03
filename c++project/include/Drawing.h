#pragma once
#include "Game.h"
#include <SFML/Graphics.hpp>

// Храним шрифт и текстуры между кадрами, чтобы не создавать их заново.
class Drawing {
    sf::RenderWindow& window;
    sf::Font font;
    sf::Texture cloth, wood;

    void circle(Vec center, float r, sf::Color color);
    void rect(Vec corner, Vec size, sf::Color color);
    void label(std::string text, Vec center, unsigned size, sf::Color color);
    void table();
    void ball(Vec center, int number);
    void guide(const Game& game, Vec dir, float length);
    void cue(const Game& game, Vec dir, float length);
    void animate();
public:
    std::vector<Pot> effects;
    void advance(float dt);
    Drawing(sf::RenderWindow& target);
    void draw(const Game& game, Vec dir, float length, bool aiming, bool precise = false);
};
