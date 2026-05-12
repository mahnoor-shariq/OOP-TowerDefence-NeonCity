#pragma once
#include <SFML/Graphics.hpp>

// ─────────────────────────────────────────
//  Grid
//  5 uniform lanes. Towers and enemies
//  share the same rows. No separate
//  placeable/lane distinction.
// ─────────────────────────────────────────
class Grid
{
public:
    // ── Layout constants (all public so Game/HUD can read them) ──
    static constexpr float WINDOW_W = 1280.f;
    static constexpr float HUD_H = 60.f;
    static constexpr float SHOP_H = 100.f;
    static constexpr float GAMEPLAY_TOP = 60.f;
    static constexpr float GAMEPLAY_BOT = 620.f;   // HUD_H + 5*LANE_H + padding
    static constexpr float LANE_H = 104.f;   // 560px / 5 lanes = 112, use 104 + 4px gap
    static constexpr float LANE_GAP = 8.f;   // visual gap between lanes
    static constexpr float CELL_W = 64.f;
    static constexpr float CORE_W = 120.f;
    static constexpr float SPAWN_X = 1220.f;

    static constexpr int   NUM_LANES = 5;
    static constexpr int   NUM_COLS = 17;   // (1280 - 120 core - 64 right margin) / 64

private:
    // occupied[col][lane] = true if tower placed there
    bool occupied[NUM_COLS][NUM_LANES];

    int hoverCol;
    int hoverLane;

public:
    Grid();

    void updateHover(sf::Vector2i mousePos);

    bool canPlace(int col, int lane)  const;
    void occupy(int col, int lane);
    void vacate(int col, int lane);   // called when tower dies

    // Mouse → grid cell. Returns false if invalid or occupied
    bool mouseToCell(sf::Vector2i mousePos, int& outCol, int& outLane) const;

    // Grid cell → pixel top-left
    sf::Vector2f cellToPixel(int col, int lane) const;

    // Pixel → lane index (-1 if outside gameplay area)
    int pixelToLane(float y) const;

    // Lane index → center Y of that lane
    float getLaneY(int lane) const;

    // Lane index → top Y of that lane
    float getLaneTopY(int lane) const;

    // Flying enemy spawns at a random lane Y
    float getRandomFlyY() const;

    void render(sf::RenderWindow& window) const;

    float getSpawnX()       const { return SPAWN_X; }
    float getCoreRightEdge()const { return CORE_W; }
    int   getNumLanes()     const { return NUM_LANES; }
    static constexpr float getHudH() { return HUD_H; }
    static constexpr float getShopY() { return GAMEPLAY_BOT; }
};