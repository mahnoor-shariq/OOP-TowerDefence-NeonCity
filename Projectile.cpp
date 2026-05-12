#include "Projectile.h"
#include <cmath>

void Projectile::move()
{
    // Basic movement — called internally by update()
    x += velocityX * (1.f / 60.f);
    y += velocityY * (1.f / 60.f);
    sprite.setPosition({ x, y });
}

void Projectile::render(sf::RenderWindow& window)
{
    if (!alive) return;
    window.draw(sprite);
}

bool Projectile::update(float dt, float targetX, float targetY)
{
    // Recalculate direction each frame so projectile tracks moving enemy
    float dx = targetX - x;
    float dy = targetY - y;
    float dist = std::sqrt(dx * dx + dy * dy);

    if (dist > 0.f)
    {
        velocityX = (dx / dist) * speed;
        velocityY = (dy / dist) * speed;
    }

    // Move
    x += velocityX * dt;
    y += velocityY * dt;
    sprite.setPosition({ x, y });

    // Hit check — if close enough to target center, counts as hit
    if (dist < 20.f)
    {
        hitTarget = true;
        alive = false;
        return true;
    }

    // Off screen check
    if (x < -50.f || x > 1330.f || y < -50.f || y > 770.f)
    {
        alive = false;
        return true;
    }

    return false;
}