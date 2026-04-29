#ifndef ASSETS_H
#define ASSETS_H

#include <SFML/Graphics.hpp>

class Assets
{
public:

    static sf::Texture player;
    static sf::Texture enemy;
    static sf::Texture bullet;
    static sf::Texture background;

    static sf::Texture boss1;
    static sf::Texture boss2;
    static sf::Texture boss3;
    static sf::Texture finalBoss;

    static void load();
};

#endif