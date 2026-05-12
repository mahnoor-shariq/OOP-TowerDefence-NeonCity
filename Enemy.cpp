#include "Enemy.h"

// ─────────────────────────────────────────
//  BasicEnemy
// ─────────────────────────────────────────
void BasicEnemy::move()
{
    if (blocked) return;
    x -= speed * (1.f / 60.f);
    sprite.setPosition({ x, y });
}

void BasicEnemy::takeDamage(int amount)
{
    hp -= amount;
    if (hp <= 0) { hp = 0; alive = false; }
}

void BasicEnemy::render(sf::RenderWindow& window)
{
    if (!alive) return;
    window.draw(sprite);
    drawHpBar(window);
}


// ─────────────────────────────────────────
//  FastEnemy
// ─────────────────────────────────────────
void FastEnemy::move()
{
    if (blocked) return;
    x -= speed * (1.f / 60.f);
    sprite.setPosition({ x, y });
}

void FastEnemy::takeDamage(int amount)
{
    hp -= amount;
    if (hp <= 0) { hp = 0; alive = false; }
}

void FastEnemy::render(sf::RenderWindow& window)
{
    if (!alive) return;
    window.draw(sprite);
    drawHpBar(window);
}


// ─────────────────────────────────────────
//  TankEnemy
// ─────────────────────────────────────────
void TankEnemy::move()
{
    if (blocked) return;
    x -= speed * (1.f / 60.f);
    sprite.setPosition({ x, y });
}

void TankEnemy::takeDamage(int amount)
{
    hp -= amount;
    if (hp <= 0) { hp = 0; alive = false; }
}

void TankEnemy::render(sf::RenderWindow& window)
{
    if (!alive) return;
    window.draw(sprite);
    drawHpBar(window);
}


// ─────────────────────────────────────────
//  FlyingEnemy
//  Never checks blocked — always moves
// ─────────────────────────────────────────
void FlyingEnemy::move()
{
    // No blocked check — flies over towers
    x -= speed * (1.f / 60.f);
    sprite.setPosition({ x, y });
}

void FlyingEnemy::takeDamage(int amount)
{
    hp -= amount;
    if (hp <= 0) { hp = 0; alive = false; }
}

void FlyingEnemy::render(sf::RenderWindow& window)
{
    if (!alive) return;
    window.draw(sprite);
    drawHpBar(window);
}


// ─────────────────────────────────────────
//  SplitterEnemy
// ─────────────────────────────────────────
void SplitterEnemy::move()
{
    if (blocked) return;
    x -= speed * (1.f / 60.f);
    sprite.setPosition({ x, y });
}

void SplitterEnemy::takeDamage(int amount)
{
    hp -= amount;
    if (hp <= 0)
    {
        hp = 0;
        alive = false;
        triggerSplit();
    }
}

void SplitterEnemy::render(sf::RenderWindow& window)
{
    if (!alive) return;
    window.draw(sprite);
    drawHpBar(window);
}