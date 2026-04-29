#include "../include/Bullet.h"
#include "../include/Assets.h"

Bullet::Bullet(float x, float y, float spd)
    : speed(spd)
{
    sprite.setTexture(Assets::bullet);
    sprite.setScale(1.0f, 1.0f);
    sprite.setPosition(x, y);
}

void Bullet::update(float dt)
{
    sprite.move(0, -speed * dt);
}

void Bullet::draw(sf::RenderWindow &window)
{
    window.draw(sprite);
}

sf::FloatRect Bullet::getBounds()
{
    return sprite.getGlobalBounds();
}

void Bullet::setColor(sf::Color c)
{
    sprite.setColor(c);
}
