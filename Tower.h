#pragma once
#include "Entity.h"
#include "Grid.h"
#include "Enemy.h"
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// ─────────────────────────────────────────
//  Abstract Tower base
// ─────────────────────────────────────────
class Tower : public Entity
{
protected:
    float       xRange;         // how far along X axis tower can see
    int         damage;
    float       fireRate;
    float       fireCooldown;
    int         cost;
    int         gridCol;
    int         gridLane;       // which lane (0-4) this tower is in

    sf::Texture texture;
    sf::Sprite  sprite;

public:
    Tower(int id, float x, float y, int hp,
        float xRange, int damage, float fireRate, int cost,
        int gridCol, int gridLane,
        const sf::Texture& tex)
        : Entity(id, x, y, hp),
        xRange(xRange), damage(damage),
        fireRate(fireRate), fireCooldown(0.f),
        cost(cost), gridCol(gridCol), gridLane(gridLane),
        texture(tex), sprite(texture)
    {
        sprite.setPosition({ x, y });
    }

    virtual ~Tower() = default;

    virtual void move() = 0;
    virtual void attack() = 0;
    virtual void takeDamage(int amount) = 0;
    virtual void render(sf::RenderWindow& window) = 0;
    virtual std::string getType() const = 0;

    // Pick best target from enemies across own lane ± 1
    // Picks lowest X (closest to core), tiebreak: own lane → above → below
    virtual Enemy* pickTarget(std::vector<Enemy*>& enemies,
        int laneAbove, int laneBelow) = 0;

    void tickCooldown(float dt) { if (fireCooldown > 0.f) fireCooldown -= dt; }
    bool canFire()         const { return fireCooldown <= 0.f; }
    void resetCooldown() { fireCooldown = 1.f / fireRate; }

    // Check if enemy is within X range and in a valid lane
    bool inXRange(Enemy* e) const;

    // Draw HP bar above the tower (like enemy HP bar)
    void drawHpBar(sf::RenderWindow& window) const
    {
        const float barW = 58.f;
        const float barH = 5.f;
        const float barX = x + 3.f;
        const float barY = y - 8.f;

        sf::RectangleShape bg({ barW, barH });
        bg.setFillColor(sf::Color(100, 0, 0));
        bg.setPosition({ barX, barY });

        float ratio = static_cast<float>(hp) / static_cast<float>(maxHp);
        sf::RectangleShape fg({ barW * ratio, barH });
        fg.setFillColor(sf::Color(0, 180, 255));   // cyan bar for towers
        fg.setPosition({ barX, barY });

        window.draw(bg);
        window.draw(fg);
    }

    // Draw range indicator when selected
    void drawRange(sf::RenderWindow& window) const
    {
        // Draw a horizontal line showing X range
        sf::RectangleShape line({ xRange, 2.f });
        line.setFillColor(sf::Color(0, 255, 200, 60));
        line.setPosition({ x - xRange, y + Grid::LANE_H / 2.f });
        window.draw(line);
    }

    int   getGridCol()  const { return gridCol; }
    int   getGridLane() const { return gridLane; }
    float getXRange()   const { return xRange; }
    int   getDamage()   const { return damage; }
    int   getCost()     const { return cost; }
};


// ─────────────────────────────────────────
//  Helper: standard pickTarget used by most towers
//  Finds enemy with lowest X in 3-lane strip
//  within xRange. Tiebreak: own → above → below
// ─────────────────────────────────────────
Enemy* standardPickTarget(Tower* tower, std::vector<Enemy*>& enemies,
    int laneAbove, int laneBelow);


// ─────────────────────────────────────────
//  1. CannonTower — Firewall Cannon
//     High damage, slow rate, range 400
// ─────────────────────────────────────────
class CannonTower : public Tower
{
public:
    CannonTower(int id, float x, float y, int col, int lane,
        const sf::Texture& tex)
        : Tower(id, x, y, 200, 400.f, 60, 0.5f, 150, col, lane, tex)
    {
        float s = 56.f / static_cast<float>(tex.getSize().y);
        sprite.setScale({ s, s });
    }

    void    move()                                               override {}
    void    attack()                                             override {}
    void    takeDamage(int amount)                               override;
    void    render(sf::RenderWindow& window)                     override;
    Enemy* pickTarget(std::vector<Enemy*>& enemies,
        int laneAbove, int laneBelow)             override;
    std::string getType() const                                  override { return "CannonTower"; }
};


// ─────────────────────────────────────────
//  2. SniperTower — Trace Protocol
//     Long range 900, targets highest HP
// ─────────────────────────────────────────
class SniperTower : public Tower
{
public:
    SniperTower(int id, float x, float y, int col, int lane,
        const sf::Texture& tex)
        : Tower(id, x, y, 150, 900.f, 40, 0.7f, 175, col, lane, tex)
    {
        float s = 56.f / static_cast<float>(tex.getSize().y);
        sprite.setScale({ s, s });
    }

    void    move()                                               override {}
    void    attack()                                             override {}
    void    takeDamage(int amount)                               override;
    void    render(sf::RenderWindow& window)                     override;
    Enemy* pickTarget(std::vector<Enemy*>& enemies,
        int laneAbove, int laneBelow)             override;
    std::string getType() const                                  override { return "SniperTower"; }
};


// ─────────────────────────────────────────
//  3. MachineGunTower — Spam Filter
//     Short range 250, rapid fire
// ─────────────────────────────────────────
class MachineGunTower : public Tower
{
public:
    MachineGunTower(int id, float x, float y, int col, int lane,
        const sf::Texture& tex)
        : Tower(id, x, y, 150, 250.f, 10, 5.f, 100, col, lane, tex)
    {
        float s = 56.f / static_cast<float>(tex.getSize().y);
        sprite.setScale({ s, s });
    }

    void    move()                                               override {}
    void    attack()                                             override {}
    void    takeDamage(int amount)                               override;
    void    render(sf::RenderWindow& window)                     override;
    Enemy* pickTarget(std::vector<Enemy*>& enemies,
        int laneAbove, int laneBelow)             override;
    std::string getType() const                                  override { return "MachineGunTower"; }
};


// ─────────────────────────────────────────
//  4. SlowTower — Lag Field
//     Aura range 200, slows all in range
// ─────────────────────────────────────────
class SlowTower : public Tower
{
private:
    float slowFactor;
    float slowDuration;

public:
    SlowTower(int id, float x, float y, int col, int lane,
        const sf::Texture& tex)
        : Tower(id, x, y, 150, 200.f, 0, 0.f, 125, col, lane, tex),
        slowFactor(0.4f), slowDuration(1.5f)
    {
        float s = 56.f / static_cast<float>(tex.getSize().y);
        sprite.setScale({ s, s });
    }

    void    move()                                               override {}
    void    attack()                                             override {}
    void    takeDamage(int amount)                               override;
    void    render(sf::RenderWindow& window)                     override;
    Enemy* pickTarget(std::vector<Enemy*>& enemies,
        int laneAbove, int laneBelow)             override {
        return nullptr;
    }
    std::string getType() const                                  override { return "SlowTower"; }

    void applySlowToAll(std::vector<Enemy*>& enemies,
        int laneAbove, int laneBelow);

    float getSlowFactor()   const { return slowFactor; }
    float getSlowDuration() const { return slowDuration; }
};


// ─────────────────────────────────────────
//  5. PulseTower — Reboot Pulse
//     Click once: freezes all enemies in
//     3-lane strip for 3s, shows snowflake
//     for 0.5s, then self-destructs.
// ─────────────────────────────────────────
class PulseTower : public Tower
{
private:
    bool  triggered;          // has been clicked
    float snowflakeTimer;     // counts down from 0.5 after trigger
    static constexpr float SNOWFLAKE_DURATION = 0.5f;
    static constexpr float FREEZE_DURATION = 6.f;

    sf::Texture snowflakeTex;
    sf::Sprite  snowflakeSprite;

public:
    PulseTower(int id, float x, float y, int col, int lane,
        const sf::Texture& tex)
        : Tower(id, x, y, 150, 300.f, 0, 0.f, 200, col, lane, tex),
        triggered(false), snowflakeTimer(0.f),
        snowflakeSprite(snowflakeTex)
    {
        float s = 56.f / static_cast<float>(tex.getSize().y);
        sprite.setScale({ s, s });
    }

    void    move()                                               override {}
    void    attack()                                             override {}
    void    takeDamage(int amount)                               override;
    void    render(sf::RenderWindow& window)                     override;
    Enemy* pickTarget(std::vector<Enemy*>& enemies,
        int laneAbove, int laneBelow)             override {
        return nullptr;
    }
    std::string getType() const                                  override { return "PulseTower"; }

    // Load snowflake texture — called once after construction
    bool loadSnowflake(const std::string& path)
    {
        if (!snowflakeTex.loadFromFile(path)) return false;
        snowflakeSprite = sf::Sprite(snowflakeTex);
        float s = 56.f / static_cast<float>(snowflakeTex.getSize().y);
        snowflakeSprite.setScale({ s, s });
        snowflakeSprite.setPosition({ x, y });
        return true;
    }

    // Called when player clicks the tower — freezes enemies and starts timer
    void trigger(std::vector<Enemy*>& enemies, int laneAbove, int laneBelow)
    {
        if (triggered) return;
        triggered = true;
        snowflakeTimer = SNOWFLAKE_DURATION;

        for (Enemy* e : enemies)
        {
            if (!e->isAlive()) continue;
            int eLane = e->getLane();
            if (eLane != gridLane && eLane != laneAbove && eLane != laneBelow)
                continue;
            e->applySlow(0.f, FREEZE_DURATION);
        }
    }

    // Tick snowflake timer — call every frame; sets alive=false when done
    void tickSnowflake(float dt)
    {
        if (!triggered) return;
        snowflakeTimer -= dt;
        if (snowflakeTimer <= 0.f)
        {
            snowflakeTimer = 0.f;
            alive = false;   // self-destruct
        }
    }

    bool isTriggered() const { return triggered; }
};