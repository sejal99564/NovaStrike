#include "../include/Enemy.h"
#include "../include/Assets.h"

Enemy::Enemy(float x, EnemyType t)
{
    type = t;

    sprite.setTexture(Assets::enemy);
    sprite.setScale(0.45f, 0.45f);
    sprite.setPosition(x, -50);

    switch (type)
    {
    case NORMAL:
        speed = 120;
        sprite.setColor(sf::Color(200, 215, 255));       // cool white-blue
        break;
    case FAST:
        speed = 210;
        sprite.setColor(sf::Color(255, 140, 60));        // hot orange — danger
        break;
    case SHOOTER:
        speed = 95;
        sprite.setColor(sf::Color(80, 210, 255));        // neon cyan — ranged
        break;
    }
}

void Enemy::update(float dt)
{
    sprite.move(0, speed * dt);
}

void Enemy::draw(sf::RenderWindow &window)
{
    window.draw(sprite);
}

sf::FloatRect Enemy::getBounds()
{
    return sprite.getGlobalBounds();
}

sf::Vector2f Enemy::getPosition()
{
    return sprite.getPosition();
}
