#ifndef EXPLOSION_H
#define EXPLOSION_H

#include <SFML/Graphics.hpp>
#include <vector>
#include <cstdlib>

class Explosion
{
private:
    struct Particle
    {
        sf::CircleShape  shape;
        sf::Vector2f     velocity;
        float            life;
        float            maxLife;
        bool             isSmoke;   // smoke fades grey; fire fades orange->black
    };

    std::vector<Particle> particles;
    float timer;

public:
    Explosion(float x, float y)
    {
        timer = 0;

        // 20 fire particles
        for (int i = 0; i < 20; i++)
        {
            Particle p;
            p.isSmoke    = false;
            p.maxLife    = 0.25f + (rand() % 20) / 100.0f;
            p.life       = p.maxLife;

            float r = 2.5f + rand() % 4;
            p.shape.setRadius(r);

            // Fire gradient: white core → orange → red
            int tier = rand() % 3;
            if (tier == 0)      p.shape.setFillColor(sf::Color(255, 255, 200));
            else if (tier == 1) p.shape.setFillColor(sf::Color(255, 160,  20));
            else                p.shape.setFillColor(sf::Color(230,  50,  10));

            p.shape.setPosition(x, y);

            float angle = (rand() % 360) * 3.14159f / 180.0f;
            float spd   = 80.0f + rand() % 200;
            p.velocity  = sf::Vector2f(std::cos(angle) * spd, std::sin(angle) * spd);

            particles.push_back(p);
        }

        // 10 smoke particles (slower, grey, linger longer)
        for (int i = 0; i < 10; i++)
        {
            Particle p;
            p.isSmoke = true;
            p.maxLife = 0.35f + (rand() % 25) / 100.0f;
            p.life    = p.maxLife;

            p.shape.setRadius(3.5f + rand() % 4);
            int shade = 90 + rand() % 80;
            p.shape.setFillColor(sf::Color(shade, shade, shade, 180));
            p.shape.setPosition(x, y);

            float angle = (rand() % 360) * 3.14159f / 180.0f;
            float spd   = 30.0f + rand() % 80;
            p.velocity  = sf::Vector2f(std::cos(angle) * spd, std::sin(angle) * spd - 40.0f);  // drift upward

            particles.push_back(p);
        }
    }

    void update(float dt)
    {
        timer += dt;

        for (auto &p : particles)
        {
            p.life -= dt;
            p.shape.move(p.velocity * dt);

            // Shrink over time
            float ratio = p.life / p.maxLife;
            float r     = p.shape.getRadius();
            if (r > 0.2f) p.shape.setRadius(r - dt * 6.0f);

            // Fade alpha
            auto c = p.shape.getFillColor();
            sf::Uint8 a = (sf::Uint8)(ratio * (p.isSmoke ? 180 : 255));
            p.shape.setFillColor(sf::Color(c.r, c.g, c.b, a));
        }
    }

    void draw(sf::RenderWindow &window)
    {
        for (auto &p : particles)
            if (p.life > 0) window.draw(p.shape);
    }

    bool finished() const
    {
        return timer > 0.5f;
    }
};

#endif
