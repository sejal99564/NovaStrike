#ifndef POWERUP_H
#define POWERUP_H

#include <SFML/Graphics.hpp>
#include <cmath>
#include <string>

enum PowerupType { HEALTH_UP, FIRE_RATE_UP, MULTI_SHOT_UP, SHIELD_UP };

class Powerup
{
private:
    sf::CircleShape core;
    sf::CircleShape glow;
    sf::CircleShape ring;
    float           speed;
    float           pulseTimer;
    PowerupType     pType;

public:
    Powerup(float x, float y, PowerupType type) : pType(type), pulseTimer(0)
    {
        speed = 105;

        sf::Color coreColor, glowColor;
        int       points;

        switch (type)
        {
        case HEALTH_UP:
            coreColor = sf::Color(255,  80, 115);
            glowColor = sf::Color(255,  50,  90,  75);
            points    = 4;    // diamond
            break;
        case FIRE_RATE_UP:
            coreColor = sf::Color(255, 215,  35);
            glowColor = sf::Color(255, 185,  20,  75);
            points    = 6;    // hexagon
            break;
        case MULTI_SHOT_UP:
            coreColor = sf::Color( 35, 215, 255);
            glowColor = sf::Color( 15, 185, 255,  75);
            points    = 8;    // octagon
            break;
        default: // SHIELD_UP
            coreColor = sf::Color(190,  50, 255);
            glowColor = sf::Color(170,  30, 255,  75);
            points    = 5;    // pentagon — distinct
            break;
        }

        core.setRadius(9.0f);
        core.setPointCount(points);
        core.setFillColor(coreColor);
        core.setOrigin(9, 9);
        core.setPosition(x, y);

        glow.setRadius(16.0f);
        glow.setPointCount(points);
        glow.setFillColor(glowColor);
        glow.setOrigin(16, 16);
        glow.setPosition(x, y);

        ring.setRadius(20.0f);
        ring.setPointCount(30);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(1.5f);
        ring.setOutlineColor(sf::Color(coreColor.r, coreColor.g, coreColor.b, 80));
        ring.setOrigin(20, 20);
        ring.setPosition(x, y);
    }

    void update(float dt)
    {
        pulseTimer += dt;
        float dy = speed * dt;
        core.move(0, dy);
        glow.move(0, dy);
        ring.move(0, dy);

        float deg = pulseTimer * 95.0f;
        core.setRotation(deg);
        glow.setRotation(deg * 0.5f);
        ring.setRotation(-deg * 0.3f);

        float alpha = 55.0f + 45.0f * std::sin(pulseTimer * 5.5f);
        auto gc = glow.getFillColor();
        glow.setFillColor(sf::Color(gc.r, gc.g, gc.b, (sf::Uint8)alpha));

        float ringAlpha = 60.0f + 50.0f * std::sin(pulseTimer * 4.0f);
        auto rc = ring.getOutlineColor();
        ring.setOutlineColor(sf::Color(rc.r, rc.g, rc.b, (sf::Uint8)ringAlpha));
    }

    void draw(sf::RenderWindow &window)
    {
        window.draw(ring);
        window.draw(glow);
        window.draw(core);
    }

    sf::FloatRect getBounds()    const { return core.getGlobalBounds(); }
    sf::Vector2f  getPosition()  const { return core.getPosition(); }
    PowerupType   getType()      const { return pType; }

    std::string getLabel() const
    {
        switch (pType)
        {
        case HEALTH_UP:    return "+HP";
        case FIRE_RATE_UP: return "+RATE";
        case MULTI_SHOT_UP: return "+SHOT";
        default:           return "+SHIELD";
        }
    }

    sf::Color getCoreColor() const { return core.getFillColor(); }
};

#endif
