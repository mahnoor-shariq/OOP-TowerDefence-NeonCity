#pragma once
#include "Entity.h"
#include <SFML/Graphics.hpp>
#include <string>

// ─────────────────────────────────────────
//  Projectile
//  Moves toward a target enemy each frame.
//  Destroyed when it hits target or goes
//  off screen.
//  Not abstract — one concrete class covers
//  all projectile types, differentiated by
//  damage and sprite only.
// ─────────────────────────────────────────
class Projectile : public Entity
{
private:
    float       velocityX;
    float       velocityY;
    float       speed;
    int         damage;
    int         targetId;       // ID of the enemy this is chasing
    bool        hitTarget;

    sf::Texture texture;
    sf::Sprite  sprite;

public:
    Projectile(int id, float startX, float startY,
        float targetX, float targetY,
        int targetId, int damage, float speed,
        const sf::Texture& tex)
        : Entity(id, startX, startY, 1),
        speed(speed), damage(damage),
        targetId(targetId), hitTarget(false),
        texture(tex),
        sprite(texture)
    {
        sprite.setPosition({ startX, startY });
        float texH = static_cast<float>(tex.getSize().y);
        float scale = (texH > 0.f) ? (20.f / texH) : 0.3f;
        sprite.setScale({ scale, scale });

        // Calculate direction vector toward target
        float dx = targetX - startX;
        float dy = targetY - startY;
        float dist = std::sqrt(dx * dx + dy * dy);

        if (dist > 0.f)
        {
            velocityX = (dx / dist) * speed;
            velocityY = (dy / dist) * speed;
        }
        else
        {
            velocityX = -speed;   // fallback: move left
            velocityY = 0.f;
        }
    }

    ~Projectile() = default;

    void move()                           override;
    void attack()                         override {}   // not used
    void takeDamage(int amount)           override {}   // projectiles don't take damage
    void render(sf::RenderWindow& window) override;
    std::string getType() const           override { return "Projectile"; }

    // Call each frame — moves projectile and checks if close enough to hit
    // Returns true if this projectile has hit or gone off screen (should be removed)
    bool update(float dt, float targetX, float targetY);

    // Getters
    int  getDamage()   const { return damage; }
    int  getTargetId() const { return targetId; }
    bool hasHit()      const { return hitTarget; }
};