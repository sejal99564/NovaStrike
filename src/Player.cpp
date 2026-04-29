#include "../include/Player.h"
#include "../include/Assets.h"

Player::Player()
{
    sprite.setTexture(Assets::player);
    sprite.setScale(0.5f, 0.5f);
    sprite.setPosition(380, 520);
    speed        = 400;
    iFrameTimer  = 0;
    blinkVisible = true;
}

void Player::update(float dt)
{
    // Movement (arrow keys + WASD)
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left)  || sf::Keyboard::isKeyPressed(sf::Keyboard::A))
        sprite.move(-speed * dt, 0);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right) || sf::Keyboard::isKeyPressed(sf::Keyboard::D))
        sprite.move( speed * dt, 0);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up)    || sf::Keyboard::isKeyPressed(sf::Keyboard::W))
        sprite.move(0, -speed * dt);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down)  || sf::Keyboard::isKeyPressed(sf::Keyboard::S))
        sprite.move(0,  speed * dt);

    // Screen boundaries
    auto pos = sprite.getPosition();
    if (pos.x < 0)   sprite.setPosition(0,   pos.y);
    if (pos.x > 760) sprite.setPosition(760, pos.y);
    if (pos.y < 0)   sprite.setPosition(pos.x, 0);
    if (pos.y > 540) sprite.setPosition(pos.x, 540);

    // Invincibility blink (10 Hz)
    if (iFrameTimer > 0)
    {
        iFrameTimer -= dt;
        blinkVisible = ((int)(iFrameTimer * 10) % 2 == 0);
        if (iFrameTimer <= 0)
        {
            iFrameTimer  = 0;
            blinkVisible = true;
            sprite.setColor(sf::Color::White);
        }
        else
        {
            // Tint blue-white while invincible and visible
            sprite.setColor(blinkVisible ? sf::Color(160, 220, 255) : sf::Color::White);
        }
    }
}

void Player::draw(sf::RenderWindow &window)
{
    if (blinkVisible)
        window.draw(sprite);
}

void Player::startInvincibility()
{
    iFrameTimer  = 1.5f;
    blinkVisible = true;
}

bool Player::isInvincible() const
{
    return iFrameTimer > 0;
}

sf::Vector2f Player::getPosition()
{
    return sprite.getPosition();
}

sf::FloatRect Player::getBounds()
{
    return sprite.getGlobalBounds();
}
