#include "Tower.h"
#include "Enemy.h"
#include <cmath>
#include <algorithm>

// ─────────────────────────────────────────
//  Base: X range check
//  Enemy is in range if it's to the right
//  of the tower and within xRange pixels
// ─────────────────────────────────────────
bool Tower::inXRange(Enemy* e) const
{
    float ex = e->getX();
    // Enemy must be to the right of tower and within xRange
    return (ex >= x && ex <= x + xRange);
}

// ─────────────────────────────────────────
//  Standard target picker (shared logic)
//  Scans own lane + laneAbove + laneBelow
//  Picks enemy with lowest X (closest to core)
//  Tiebreak: own lane → above → below
// ─────────────────────────────────────────
Enemy* standardPickTarget(Tower* tower, std::vector<Enemy*>& enemies,
    int laneAbove, int laneBelow)
{
    Enemy* best = nullptr;
    float  bestX = 1e9f;
    int    bestPriority = 99; // lower = higher priority

    for (Enemy* e : enemies)
    {
        if (!e->isAlive())       continue;
        if (!tower->inXRange(e)) continue;

        int eLane = e->getLane();
        int priority;

        if (eLane == tower->getGridLane()) priority = 0;  // own lane
        else if (eLane == laneAbove)            priority = 1;  // above
        else if (eLane == laneBelow)            priority = 2;  // below
        else continue;  // not in 3-lane strip

        float ex = e->getX();

        // Pick lowest X; on tie pick lowest priority number
        if (ex < bestX || (std::fabs(ex - bestX) < 1.f && priority < bestPriority))
        {
            bestX = ex;
            bestPriority = priority;
            best = e;
        }
    }
    return best;
}


// ─────────────────────────────────────────
//  CannonTower
// ─────────────────────────────────────────
void CannonTower::takeDamage(int amount)
{
    hp -= amount;
    if (hp <= 0) { hp = 0; alive = false; }
}

void CannonTower::render(sf::RenderWindow& window)
{
    if (!alive) return;
    window.draw(sprite);
    drawHpBar(window);
}

Enemy* CannonTower::pickTarget(std::vector<Enemy*>& enemies,
    int laneAbove, int laneBelow)
{
    return standardPickTarget(this, enemies, laneAbove, laneBelow);
}


// ─────────────────────────────────────────
//  SniperTower
//  Overrides to target highest HP instead
// ─────────────────────────────────────────
void SniperTower::takeDamage(int amount)
{
    hp -= amount;
    if (hp <= 0) { hp = 0; alive = false; }
}

void SniperTower::render(sf::RenderWindow& window)
{
    if (!alive) return;
    window.draw(sprite);
    drawHpBar(window);
}

Enemy* SniperTower::pickTarget(std::vector<Enemy*>& enemies,
    int laneAbove, int laneBelow)
{
    // Sniper targets highest HP in range (precision strike)
    Enemy* best = nullptr;
    int    bestHp = -1;

    for (Enemy* e : enemies)
    {
        if (!e->isAlive())       continue;
        if (!inXRange(e))        continue;

        int eLane = e->getLane();
        if (eLane != gridLane && eLane != laneAbove && eLane != laneBelow)
            continue;

        if (e->getHp() > bestHp)
        {
            bestHp = e->getHp();
            best = e;
        }
    }
    return best;
}


// ─────────────────────────────────────────
//  MachineGunTower
// ─────────────────────────────────────────
void MachineGunTower::takeDamage(int amount)
{
    hp -= amount;
    if (hp <= 0) { hp = 0; alive = false; }
}

void MachineGunTower::render(sf::RenderWindow& window)
{
    if (!alive) return;
    window.draw(sprite);
    drawHpBar(window);
}

Enemy* MachineGunTower::pickTarget(std::vector<Enemy*>& enemies,
    int laneAbove, int laneBelow)
{
    return standardPickTarget(this, enemies, laneAbove, laneBelow);
}


// ─────────────────────────────────────────
//  SlowTower
// ─────────────────────────────────────────
void SlowTower::takeDamage(int amount)
{
    hp -= amount;
    if (hp <= 0) { hp = 0; alive = false; }
}

void SlowTower::render(sf::RenderWindow& window)
{
    if (!alive) return;
    window.draw(sprite);
    drawHpBar(window);

    // Right-facing semi-circle showing the 3-cell slow range
    // Origin = centre of tower sprite; radius = xRange (200px)
    const float cx = x + 28.f;
    const float cy = y + 28.f;
    const float radius = xRange - 28.f;
    const int   segments = 40;   // smoothness

    // Triangle fan: centre + arc from -90° to +90° (right-facing D shape)
    sf::VertexArray fan(sf::PrimitiveType::TriangleFan, segments + 2);
    fan[0].position = { cx, cy };
    fan[0].color = sf::Color(0, 220, 255, 25);   // cyan fill, very faint

    for (int i = 0; i <= segments; ++i)
    {
        // -90° to +90° in radians = right half
        float angle = -90.f + (180.f / segments) * i;
        float rad = angle * 3.14159f / 180.f;
        fan[i + 1].position = {
            cx + radius * std::cos(rad),
            cy + radius * std::sin(rad)
        };
        fan[i + 1].color = sf::Color(0, 220, 255, 0);   // fade to transparent at edge
    }
    window.draw(fan);

    // Arc outline on the curved edge
    sf::VertexArray arc(sf::PrimitiveType::LineStrip, segments + 1);
    for (int i = 0; i <= segments; ++i)
    {
        float angle = -90.f + (180.f / segments) * i;
        float rad = angle * 3.14159f / 180.f;
        arc[i].position = {
            cx + radius * std::cos(rad),
            cy + radius * std::sin(rad)
        };
        arc[i].color = sf::Color(0, 220, 255, 90);
    }
    window.draw(arc);
}

void SlowTower::applySlowToAll(std::vector<Enemy*>& enemies,
    int laneAbove, int laneBelow)
{
    for (Enemy* e : enemies)
    {
        if (!e->isAlive()) continue;
        if (!inXRange(e))  continue;

        int eLane = e->getLane();
        if (eLane != gridLane && eLane != laneAbove && eLane != laneBelow)
            continue;

        e->applySlow(slowFactor, slowDuration);
    }
}


// ─────────────────────────────────────────
//  PulseTower
// ─────────────────────────────────────────
void PulseTower::takeDamage(int amount)
{
    hp -= amount;
    if (hp <= 0) { hp = 0; alive = false; }
}

void PulseTower::render(sf::RenderWindow& window)
{
    if (!alive) return;

    if (triggered)
    {
        // Show snowflake in place of tower sprite
        window.draw(snowflakeSprite);
    }
    else
    {
        window.draw(sprite);
        drawHpBar(window);
    }
}