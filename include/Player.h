#ifndef PLAYER_H
#define PLAYER_H

#include <SFML/Graphics.hpp>

class Player
{
private:
    sf::Sprite sprite;
    float speed;
    float iFrameTimer;   // invincibility seconds remaining
    bool  blinkVisible;  // toggled for blink animation

public:
    Player();

    void update(float dt);
    void draw(sf::RenderWindow &window);

    // Call once when the player takes a hit — starts 1.5s of invincibility
    void startInvincibility();
    bool isInvincible() const;

    sf::Vector2f getPosition();
    sf::FloatRect getBounds();
};

#endif
