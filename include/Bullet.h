#ifndef BULLET_H
#define BULLET_H

#include <SFML/Graphics.hpp>

class Bullet
{
private:
    sf::Sprite sprite;
    float      speed;

public:
    Bullet(float x, float y, float spd = 620.0f);

    void update(float dt);
    void draw(sf::RenderWindow &window);

    sf::FloatRect getBounds();
    void          setColor(sf::Color c);
};

#endif
