#include "Grid.h"
#include <cstdlib>
#include <cmath>

Grid::Grid() : hoverCol(-1), hoverLane(-1)
{
    for (int c = 0; c < NUM_COLS; ++c)
        for (int l = 0; l < NUM_LANES; ++l)
            occupied[c][l] = false;
}

// ─────────────────────────────────────────
//  Lane Y calculations
//  5 lanes fill the 560px gameplay area
//  with a small gap between each lane
//
//  Lane 0 top: GAMEPLAY_TOP + 0*(LANE_H+LANE_GAP)  = 60
//  Lane 1 top: 60 + 112 = 172  ... etc
// ─────────────────────────────────────────
float Grid::getLaneTopY(int lane) const
{
    return GAMEPLAY_TOP + lane * (LANE_H + LANE_GAP);
}

float Grid::getLaneY(int lane) const
{
    // Centre Y of lane
    return getLaneTopY(lane) + LANE_H / 2.f - 32.f;  // -32 to align sprite top
}

int Grid::pixelToLane(float y) const
{
    for (int l = 0; l < NUM_LANES; ++l)
    {
        float top = getLaneTopY(l);
        if (y >= top && y < top + LANE_H)
            return l;
    }
    return -1;
}

// ─────────────────────────────────────────
//  Placement helpers
// ─────────────────────────────────────────
bool Grid::canPlace(int col, int lane) const
{
    if (col < 0 || col >= NUM_COLS)  return false;
    if (lane < 0 || lane >= NUM_LANES) return false;
    return !occupied[col][lane];
}

void Grid::occupy(int col, int lane)
{
    if (col >= 0 && col < NUM_COLS && lane >= 0 && lane < NUM_LANES)
        occupied[col][lane] = true;
}

void Grid::vacate(int col, int lane)
{
    if (col >= 0 && col < NUM_COLS && lane >= 0 && lane < NUM_LANES)
        occupied[col][lane] = false;
}

bool Grid::mouseToCell(sf::Vector2i mousePos, int& outCol, int& outLane) const
{
    float mx = static_cast<float>(mousePos.x);
    float my = static_cast<float>(mousePos.y);

    if (mx < CORE_W || mx > WINDOW_W - CELL_W) return false;
    if (my < GAMEPLAY_TOP || my >= GAMEPLAY_BOT) return false;

    int lane = pixelToLane(my);
    if (lane < 0) return false;

    int col = static_cast<int>((mx - CORE_W) / CELL_W);
    if (col < 0 || col >= NUM_COLS) return false;
    if (occupied[col][lane]) return false;

    outCol = col;
    outLane = lane;
    return true;
}

sf::Vector2f Grid::cellToPixel(int col, int lane) const
{
    float px = CORE_W + col * CELL_W;
    float py = getLaneTopY(lane);
    return { px, py };
}

float Grid::getRandomFlyY() const
{
    int lane = std::rand() % NUM_LANES;
    return getLaneY(lane);
}

// ─────────────────────────────────────────
//  Hover
// ─────────────────────────────────────────
void Grid::updateHover(sf::Vector2i mousePos)
{
    hoverCol = -1;
    hoverLane = -1;

    int col = -1, lane = -1;
    // Don't care about occupied for hover — show highlight even on occupied
    float mx = static_cast<float>(mousePos.x);
    float my = static_cast<float>(mousePos.y);

    if (mx < CORE_W || mx > WINDOW_W - CELL_W) return;
    if (my < GAMEPLAY_TOP || my >= GAMEPLAY_BOT) return;

    lane = pixelToLane(my);
    if (lane < 0) return;

    col = static_cast<int>((mx - CORE_W) / CELL_W);
    if (col < 0 || col >= NUM_COLS) return;

    hoverCol = col;
    hoverLane = lane;
}

// ─────────────────────────────────────────
//  Render
// ─────────────────────────────────────────
void Grid::render(sf::RenderWindow& window) const
{
    // Draw lanes
    for (int l = 0; l < NUM_LANES; ++l)
    {
        float top = getLaneTopY(l);

        // Lane background
        sf::RectangleShape lane({ WINDOW_W, LANE_H });
        lane.setPosition({ 0.f, top });
        lane.setFillColor(sf::Color(0, 25, 40, 210));
        window.draw(lane);

        // Cell outlines within this lane
        for (int c = 0; c < NUM_COLS; ++c)
        {
            sf::RectangleShape cell({ CELL_W - 2.f, LANE_H - 2.f });
            cell.setPosition({ CORE_W + c * CELL_W + 1.f, top + 1.f });
            cell.setFillColor(sf::Color::Transparent);
            cell.setOutlineThickness(1.f);
            cell.setOutlineColor(occupied[c][l]
                ? sf::Color(255, 80, 80, 40)
                : sf::Color(0, 255, 200, 25));
            window.draw(cell);
        }
    }

    // Gap strips between lanes (dark separators)
    for (int l = 0; l < NUM_LANES - 1; ++l)
    {
        float gapY = getLaneTopY(l) + LANE_H;
        sf::RectangleShape gap({ WINDOW_W, LANE_GAP });
        gap.setPosition({ 0.f, gapY });
        gap.setFillColor(sf::Color(0, 5, 15, 255));
        window.draw(gap);
    }

    // Hover highlight
    if (hoverCol >= 0 && hoverLane >= 0)
    {
        float top = getLaneTopY(hoverLane);
        sf::RectangleShape hover({ CELL_W - 2.f, LANE_H - 2.f });
        hover.setPosition({ CORE_W + hoverCol * CELL_W + 1.f, top + 1.f });
        hover.setFillColor(sf::Color(0, 255, 200, 50));
        hover.setOutlineColor(sf::Color(0, 255, 200, 200));
        hover.setOutlineThickness(1.f);
        window.draw(hover);
    }
}