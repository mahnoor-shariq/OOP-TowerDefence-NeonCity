#pragma once
#include "Entity.h"
#include <SFML/Graphics.hpp>
#include <string>

// ─────────────────────────────────────────
//  Abstract Enemy base
// ─────────────────────────────────────────
class Enemy : public Entity
{
protected:
    float       speed;
    float       originalSpeed;
    int         reward;
    int         lane;           // 0-4, -1 for flying

    bool        slowed;
    float       slowTimer;

    // Blocking state — set by Game when enemy hits a tower
    bool        blocked;
    float       blockAttackTimer;   // how often blocked enemy deals damage
    static constexpr float BLOCK_ATTACK_RATE = 0.3f; // damage every 0.3s

    sf::Texture texture;
    sf::Sprite  sprite;

public:
    Enemy(int id, float x, float y, int hp, float speed,
        int reward, int lane, const sf::Texture& tex)
        : Entity(id, x, y, hp),
        speed(speed), originalSpeed(speed),
        reward(reward), lane(lane),
        slowed(false), slowTimer(0.f),
        blocked(false), blockAttackTimer(0.f),
        texture(tex), sprite(texture)
    {
        sprite.setPosition({ x, y });
    }

    virtual ~Enemy() = default;

    virtual void move() = 0;
    virtual void attack() = 0;
    virtual void takeDamage(int amount) = 0;
    virtual void render(sf::RenderWindow& window) = 0;
    virtual std::string getType() const = 0;

    // Returns true if this enemy type ignores tower blocks
    virtual bool ignoresBlocks() const { return false; }

    void update(float dt)
    {
        // Slow timer
        if (slowed)
        {
            slowTimer -= dt;
            if (slowTimer <= 0.f)
            {
                slowed = false;
                speed = originalSpeed;
            }
        }

        // Block attack timer always increments — checked in updateBlocking
        blockAttackTimer += dt;
    }

    void applySlow(float factor, float duration)
    {
        speed = originalSpeed * factor;
        slowed = true;
        slowTimer = duration;
    }

    void setBlocked(bool val) { blocked = val; }
    bool isBlocked()    const { return blocked; }

    void resetBlockTimer() { blockAttackTimer = 0.f; }

    // Returns true and resets timer if it's time to deal block damage
    bool shouldDealBlockDamage()
    {
        if (blockAttackTimer >= BLOCK_ATTACK_RATE)
        {
            blockAttackTimer = 0.f;
            return true;
        }
        return false;
    }

    // HP bar drawn above sprite
    void drawHpBar(sf::RenderWindow& window) const
    {
        float spriteW = sprite.getGlobalBounds().size.x;
        const float barH = 5.f;
        const float barX = x + (spriteW - 50.f) / 2.f;
        const float barY = y - 10.f;

        sf::RectangleShape bg({ 50.f, barH });
        bg.setFillColor(sf::Color(160, 0, 0));
        bg.setPosition({ barX, barY });

        float ratio = static_cast<float>(hp) / static_cast<float>(maxHp);
        sf::RectangleShape fg({ 50.f * ratio, barH });
        fg.setFillColor(sf::Color(0, 220, 0));
        fg.setPosition({ barX, barY });

        window.draw(bg);
        window.draw(fg);
    }

    int   getReward()   const { return reward; }
    int   getLane()     const { return lane; }
    float getSpeed()    const { return speed; }
    bool  isSlowed()    const { return slowed; }
};


// ─────────────────────────────────────────
//  1. BasicEnemy — Crawler Virus
// ─────────────────────────────────────────
class BasicEnemy : public Enemy
{
public:
    BasicEnemy(int id, float x, float y, int lane, const sf::Texture& tex)
        : Enemy(id, x, y, 60, 80.f, 10, lane, tex)
    {
        float s = 56.f / static_cast<float>(tex.getSize().y);
        sprite.setScale({ s, s });
    }

    void move()                           override;
    void attack()                         override {}
    void takeDamage(int amount)           override;
    void render(sf::RenderWindow& window) override;
    std::string getType() const           override { return "BasicEnemy"; }
};


// ─────────────────────────────────────────
//  2. FastEnemy — Packet Dasher
// ─────────────────────────────────────────
class FastEnemy : public Enemy
{
public:
    FastEnemy(int id, float x, float y, int lane, const sf::Texture& tex)
        : Enemy(id, x, y, 20, 200.f, 15, lane, tex)
    {
        float s = 56.f / static_cast<float>(tex.getSize().y);
        sprite.setScale({ s, s });
    }

    void move()                           override;
    void attack()                         override {}
    void takeDamage(int amount)           override;
    void render(sf::RenderWindow& window) override;
    std::string getType() const           override { return "FastEnemy"; }
};


// ─────────────────────────────────────────
//  3. TankEnemy — Bloatware Brute
// ─────────────────────────────────────────
class TankEnemy : public Enemy
{
public:
    TankEnemy(int id, float x, float y, int lane, const sf::Texture& tex)
        : Enemy(id, x, y, 300, 30.f, 30, lane, tex)
    {
        float s = 56.f / static_cast<float>(tex.getSize().y);
        sprite.setScale({ s, s });
    }

    void move()                           override;
    void attack()                         override {}
    void takeDamage(int amount)           override;
    void render(sf::RenderWindow& window) override;
    std::string getType() const           override { return "TankEnemy"; }
};


// ─────────────────────────────────────────
//  4. FlyingEnemy — Phantom Thread
//     ignoresBlocks() returns true —
//     never stops for towers
// ─────────────────────────────────────────
class FlyingEnemy : public Enemy
{
public:
    FlyingEnemy(int id, float x, float y, int lane, const sf::Texture& tex)
        : Enemy(id, x, y, 80, 120.f, 20, lane, tex)
    {
        float s = 56.f / static_cast<float>(tex.getSize().y);
        sprite.setScale({ s, s });
    }

    void move()                           override;
    void attack()                         override {}
    void takeDamage(int amount)           override;
    void render(sf::RenderWindow& window) override;
    std::string getType() const           override { return "FlyingEnemy"; }

    // Key distinction — flies over towers
    bool ignoresBlocks() const            override { return true; }
};


// ─────────────────────────────────────────
//  5. SplitterEnemy — Splitter Worm
// ─────────────────────────────────────────
class SplitterEnemy : public Enemy
{
private:
    bool hasSplit;

public:
    SplitterEnemy(int id, float x, float y, int lane, const sf::Texture& tex)
        : Enemy(id, x, y, 100, 80.f, 25, lane, tex),
        hasSplit(false)
    {
        float s = 56.f / static_cast<float>(tex.getSize().y);
        sprite.setScale({ s, s });
    }

    void move()                           override;
    void attack()                         override {}
    void takeDamage(int amount)           override;
    void render(sf::RenderWindow& window) override;
    std::string getType() const           override { return "SplitterEnemy"; }

    bool getHasSplit()  const { return hasSplit; }
    void triggerSplit() { hasSplit = true; }
    void clearSplit() { hasSplit = false; }
};