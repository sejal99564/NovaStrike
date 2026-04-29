#ifndef ENEMYBULLET_H
#define ENEMYBULLET_H

#include <SFML/Graphics.hpp>

class EnemyBullet
{
private:
    sf::RectangleShape core;   // bright inner bolt
    sf::RectangleShape glow;   // soft outer glow
    float speed;

public:
    EnemyBullet(float x, float y)
    {
        speed = 270;

        // Inner core: thin, very bright
        core.setSize({5, 18});
        core.setFillColor(sf::Color(255, 230, 230));
        core.setPosition(x, y);

        // Outer glow: wider, translucent red
        glow.setSize({11, 22});
        glow.setFillColor(sf::Color(220, 30, 30, 90));
        glow.setPosition(x - 3, y - 2);
    }

    void update(float dt)
    {
        float dy = speed * dt;
        core.move(0, dy);
        glow.move(0, dy);
    }

    void draw(sf::RenderWindow &window)
    {
        window.draw(glow);
        window.draw(core);
    }

    sf::FloatRect getBounds()
    {
        return core.getGlobalBounds();
    }
};

#endif
