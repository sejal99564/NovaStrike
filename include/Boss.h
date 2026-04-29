#ifndef BOSS_H
#define BOSS_H

#include <SFML/Graphics.hpp>
#include <string>

class Boss
{
private:
    sf::Sprite   sprite;
    int          health;
    int          maxHealth;
    float        speed;
    bool         isFinal;
    bool         isUltimate;

public:
    Boss(sf::Texture &texture, int hp, float spd = 120.0f,
         bool final_ = false, bool ultimate_ = false)
        : health(hp), maxHealth(hp), speed(spd),
          isFinal(final_), isUltimate(ultimate_)
    {
        sprite.setTexture(texture);
        float scale = ultimate_ ? 2.2f : (final_ ? 1.85f : 1.4f);
        sprite.setScale(scale, scale);
        sprite.setPosition(300, 45);
    }

    void update(float dt)
    {
        sprite.move(speed * dt, 0);
        float maxX = isFinal ? 570.0f : 640.0f;
        if (sprite.getPosition().x < 0 || sprite.getPosition().x > maxX)
            speed = -speed;
    }

    void draw(sf::RenderWindow &window) { window.draw(sprite); }

    void damage() { health--; }
    bool dead() const { return health <= 0; }

    float getHealthPercent() const { return (float)health / (float)maxHealth; }
    bool  getIsFinal()       const { return isFinal; }
    bool  getIsUltimate()    const { return isUltimate; }

    std::string getName(int level) const
    {
        if (isUltimate)  return "THE ULTIMATE DESTROYER";
        if (isFinal)
        {
            if (level == 15) return "GALACTIC OVERLORD";
            if (level == 10) return "SUPREME COMMANDER";
            return "GRAND WARLORD";
        }
        const char *names[] = {
            "RAVAGER","OBLITERATOR","ANNIHILATOR","EXECUTIONER",
            "DREADNOUGHT","DEVASTATOR","REAPER","WRAITH",
            "VOIDBRINGER","NIGHTHAWK","STORMBRINGER","PHANTOM",
            "NEMESIS","PREDATOR","INFERNO","HAVOC",
            "TEMPEST","HARBINGER","COLOSSUS","NIGHTMARE"
        };
        return names[(level - 1) % 20];
    }

    sf::FloatRect getBounds()  const { return sprite.getGlobalBounds(); }
    sf::Vector2f  getPosition() const { return sprite.getPosition(); }
};

#endif
