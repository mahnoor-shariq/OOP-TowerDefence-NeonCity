#pragma once
#include <SFML/Graphics.hpp>
#include <string>

class Entity
{
protected:
    int         id;
    float       x, y;
    int         hp;
    int         maxHp;
    bool        alive;

public:
    Entity(int id, float x, float y, int hp)
        : id(id), x(x), y(y), hp(hp), maxHp(hp), alive(true) {
    }

    virtual ~Entity() = default;

    // Pure virtual functions — every subclass must override these
    virtual void move() = 0;
    virtual void attack() = 0;
    virtual void takeDamage(int amount) = 0;
    virtual void render(sf::RenderWindow& window) = 0;
    virtual std::string getType() const = 0;

    // Operator overloading
    bool operator==(const Entity& other) const { return id == other.id; }
    bool operator<(const Entity& other)  const { return hp < other.hp; }

    // Getters
    int         getId()    const { return id; }
    float       getX()     const { return x; }
    float       getY()     const { return y; }
    int         getHp()    const { return hp; }
    int         getMaxHp() const { return maxHp; }
    bool        isAlive()  const { return alive; }

    // Setters
    void setPosition(float nx, float ny) { x = nx; y = ny; }
    void setAlive(bool val) { alive = val; }
};