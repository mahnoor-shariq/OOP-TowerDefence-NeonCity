#pragma once
#include "Enemy.h"
#include "Grid.h"
#include <SFML/Graphics.hpp>
#include <vector>
#include <queue>
#include <string>

// ─────────────────────────────────────────
//  Spawn entry — one enemy to be spawned
// ─────────────────────────────────────────
struct SpawnEntry
{
    std::string type;       // "basic", "fast", "tank", "flying", "splitter"
    int         lane;       // 0–4 (-1 for flying, assigned randomly)
    float       delay;      // seconds after wave start before this enemy spawns
};

// ─────────────────────────────────────────
//  WaveManager
//  Owns all active enemies.
//  Builds wave compositions, spawns enemies
//  on a timer, handles splitter children,
//  tracks wave completion.
// ─────────────────────────────────────────
class WaveManager
{
    friend class Game;   // Game::loadGame needs direct access to restore state

private:
    // ── Textures (loaded once, shared) ───
    sf::Texture texCrawler;
    sf::Texture texDasher;
    sf::Texture texBrute;
    sf::Texture texPhantom;
    sf::Texture texSplitter;
    sf::Texture texSplitterSplit;   // for children after split

    // ── State ────────────────────────────
    int     currentWave;            // 1–5
    bool    waveActive;             // true while enemies are spawning/alive
    bool    allWavesCleared;
    float   spawnTimer;             // counts up each frame
    int     nextEnemyId;            // auto-incremented ID for each enemy

    // ── Wave queue ───────────────────────
    std::queue<SpawnEntry> spawnQueue;  // enemies waiting to be spawned this wave

    // ── Pre-wave countdown ───────────────
    bool    countingDown;
    float   countdown;              // seconds remaining before wave starts
    static constexpr float COUNTDOWN_DURATION = 3.f;

    // ── Reference to grid (for lane Ys) ──
    Grid& grid;

public:
    // All active enemies — Game accesses this directly
    std::vector<Enemy*> enemies;

    WaveManager(Grid& grid);
    ~WaveManager();

    // Load all enemy textures — call once before game starts
    bool loadTextures();

    // Start the countdown for a given wave number
    void startWaveCountdown(int waveNumber);

    // Call every frame
    void update(float dt);

    // Getters
    int   getCurrentWave()    const { return currentWave; }
    bool  isWaveActive()      const { return waveActive; }
    bool  isCountingDown()    const { return countingDown; }
    float getCountdown()      const { return countdown; }
    bool  areAllWavesCleared()const { return allWavesCleared; }

    // True when all enemies in current wave are dead and queue is empty
    bool isWaveComplete() const;

private:
    // Build spawn queue for a given wave
    void buildWave(int waveNumber);

    // Spawn a single enemy from a SpawnEntry
    void spawnEnemy(const SpawnEntry& entry);

    // Check for dead splitters and spawn their children
    void handleSplits();

    // Remove dead enemies from the vector
    void cleanupDead();
};