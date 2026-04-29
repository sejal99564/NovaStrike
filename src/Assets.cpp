#include "../include/Assets.h"

sf::Texture Assets::player;
sf::Texture Assets::enemy;
sf::Texture Assets::bullet;
sf::Texture Assets::background;

sf::Texture Assets::boss1;
sf::Texture Assets::boss2;
sf::Texture Assets::boss3;
sf::Texture Assets::finalBoss;

void Assets::load()
{
    player.loadFromFile("assets/player.png");
    enemy.loadFromFile("assets/enemy.png");
    bullet.loadFromFile("assets/bullet.png");

    background.loadFromFile("assets/space.png");

    boss1.loadFromFile("assets/boss1.png");
    boss2.loadFromFile("assets/boss2.png");
    boss3.loadFromFile("assets/boss3.png");
    finalBoss.loadFromFile("assets/finalboss.png");
}