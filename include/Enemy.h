#ifndef ENEMY_H
#define ENEMY_H

#include <SFML/Graphics.hpp>

enum EnemyType
{
    NORMAL,
    FAST,
    SHOOTER
};

class Enemy
{
private:

    sf::Sprite sprite;
    float speed;

public:

    EnemyType type;

    Enemy(float x, EnemyType t);

    void update(float dt);
    void draw(sf::RenderWindow &window);

    sf::FloatRect getBounds();
    sf::Vector2f getPosition();
};

#endif