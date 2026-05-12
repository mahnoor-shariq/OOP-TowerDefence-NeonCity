#include "WaveManager.h"
#include <cstdlib>
#include <cmath>

// ─────────────────────────────────────────
//  Constructor / Destructor
// ─────────────────────────────────────────
WaveManager::WaveManager(Grid& grid)
    : grid(grid),
    currentWave(0),
    waveActive(false),
    allWavesCleared(false),
    spawnTimer(0.f),
    nextEnemyId(1),
    countingDown(false),
    countdown(0.f)
{
}

WaveManager::~WaveManager()
{
    for (Enemy* e : enemies)
        delete e;
    enemies.clear();
}

// ─────────────────────────────────────────
//  Load textures
// ─────────────────────────────────────────
bool WaveManager::loadTextures()
{
    if (!texCrawler.loadFromFile("assets/images/enemies/crawler.png"))         return false;
    if (!texDasher.loadFromFile("assets/images/enemies/dasher.png"))           return false;
    if (!texBrute.loadFromFile("assets/images/enemies/brute.png"))             return false;
    if (!texPhantom.loadFromFile("assets/images/enemies/phantom.png"))         return false;
    if (!texSplitter.loadFromFile("assets/images/enemies/splitter.png"))       return false;
    if (!texSplitterSplit.loadFromFile("assets/images/enemies/splitter_split.png")) return false;
    return true;
}

// ─────────────────────────────────────────
//  Wave compositions
//  Each wave builds a queue of SpawnEntries
//  with staggered delay values so enemies
//  don't all spawn at once
// ─────────────────────────────────────────
void WaveManager::buildWave(int waveNumber)
{
    // Clear any leftover queue
    while (!spawnQueue.empty()) spawnQueue.pop();
    spawnTimer = 0.f;

    // Helper lambda — push entry with auto-incrementing delay
    float delay = 0.f;
    const float GAP = 1.5f;   // seconds between each spawn

    switch (waveNumber)
    {
        // ── Wave 1: 8 Crawlers ───────────────
    case 1:
        for (int i = 0; i < 8; ++i)
        {
            spawnQueue.push({ "basic", i % 5, delay });
            delay += GAP;
        }
        break;

        // ── Wave 2: Crawlers + Dashers ───────
    case 2:
        for (int i = 0; i < 6; ++i)
        {
            spawnQueue.push({ "basic", i % 5, delay });
            delay += GAP;
        }
        delay = 0.5f;   // offset dashers slightly
        for (int i = 0; i < 5; ++i)
        {
            spawnQueue.push({ "fast", i % 5, delay });
            delay += GAP * 0.8f;
        }
        break;

        // ── Wave 3: Crawlers + Brutes + Dashers
    case 3:
        for (int i = 0; i < 5; ++i)
        {
            spawnQueue.push({ "basic", i % 5, delay });
            delay += GAP;
        }
        delay = 1.0f;
        for (int i = 0; i < 3; ++i)
        {
            spawnQueue.push({ "tank", i % 5, delay });
            delay += GAP * 1.5f;   // tanks space out more
        }
        delay = 0.5f;
        for (int i = 0; i < 4; ++i)
        {
            spawnQueue.push({ "fast", i % 5, delay });
            delay += GAP * 0.7f;
        }
        break;

        // ── Wave 4: Flying + Splitters + Crawlers
    case 4:
        for (int i = 0; i < 4; ++i)
        {
            spawnQueue.push({ "flying", -1, delay });
            delay += GAP * 0.9f;
        }
        delay = 1.0f;
        for (int i = 0; i < 4; ++i)
        {
            spawnQueue.push({ "splitter", i % 5, delay });
            delay += GAP * 1.2f;
        }
        delay = 2.0f;
        for (int i = 0; i < 5; ++i)
        {
            spawnQueue.push({ "basic", i % 5, delay });
            delay += GAP;
        }
        break;

        // ── Wave 5: All types, high density ──
    case 5:
        for (int i = 0; i < 4; ++i)
        {
            spawnQueue.push({ "tank", i % 5, delay });
            delay += GAP * 1.2f;
        }
        delay = 0.5f;
        for (int i = 0; i < 6; ++i)
        {
            spawnQueue.push({ "fast", i % 5, delay });
            delay += GAP * 0.5f;
        }
        delay = 1.0f;
        for (int i = 0; i < 4; ++i)
        {
            spawnQueue.push({ "flying", -1, delay });
            delay += GAP * 0.8f;
        }
        delay = 2.0f;
        for (int i = 0; i < 3; ++i)
        {
            spawnQueue.push({ "splitter", i % 5, delay });
            delay += GAP * 1.5f;
        }
        delay = 3.0f;
        for (int i = 0; i < 5; ++i)
        {
            spawnQueue.push({ "basic", i % 5, delay });
            delay += GAP * 0.8f;
        }
        break;

    default:
        break;
    }
}

// ─────────────────────────────────────────
//  Start countdown before a wave
// ─────────────────────────────────────────
void WaveManager::startWaveCountdown(int waveNumber)
{
    currentWave = waveNumber;
    countingDown = true;
    countdown = COUNTDOWN_DURATION;
    waveActive = false;
    buildWave(waveNumber);
}

// ─────────────────────────────────────────
//  Spawn one enemy
// ─────────────────────────────────────────
void WaveManager::spawnEnemy(const SpawnEntry& entry)
{
    float spawnX = grid.getSpawnX();
    float laneY;

    if (entry.lane == -1)
        laneY = grid.getRandomFlyY();
    else
        laneY = grid.getLaneY(entry.lane);  // lane 0-4 maps directly

    Enemy* e = nullptr;

    if (entry.type == "basic")
        e = new BasicEnemy(nextEnemyId++, spawnX, laneY, entry.lane, texCrawler);
    else if (entry.type == "fast")
        e = new FastEnemy(nextEnemyId++, spawnX, laneY, entry.lane, texDasher);
    else if (entry.type == "tank")
        e = new TankEnemy(nextEnemyId++, spawnX, laneY, entry.lane, texBrute);
    else if (entry.type == "flying")
    {
        int flyLane = std::rand() % grid.getNumLanes();
        laneY = grid.getLaneY(flyLane);
        e = new FlyingEnemy(nextEnemyId++, spawnX, laneY, flyLane, texPhantom);
    }
    else if (entry.type == "splitter")
        e = new SplitterEnemy(nextEnemyId++, spawnX, laneY, entry.lane, texSplitter);

    if (e) enemies.push_back(e);
}

// ─────────────────────────────────────────
//  Handle splitter deaths
//  Spawns 2 BasicEnemy children at the
//  dead splitter's last position
// ─────────────────────────────────────────
void WaveManager::handleSplits()
{
    std::vector<Enemy*> toAdd;

    for (Enemy* e : enemies)
    {
        if (e->getType() != "SplitterEnemy") continue;

        SplitterEnemy* s = static_cast<SplitterEnemy*>(e);
        if (!s->isAlive() && s->getHasSplit())
        {
            float cx = s->getX();
            float cy = s->getY();
            int   ln = s->getLane();

            // Spawn two smaller crawlers offset slightly so they don't stack
            BasicEnemy* child1 = new BasicEnemy(nextEnemyId++, cx, cy, ln, texSplitterSplit);
            BasicEnemy* child2 = new BasicEnemy(nextEnemyId++, cx + 20.f, cy, ln, texSplitterSplit);

            // Children are weaker — half HP
            child1->takeDamage(30);
            child2->takeDamage(30);

            toAdd.push_back(child1);
            toAdd.push_back(child2);

            // Clear split flag so we don't spawn again
            s->triggerSplit();   // calling again resets — see note below *
        }
    }

    for (Enemy* child : toAdd)
        enemies.push_back(child);
}

// ─────────────────────────────────────────
//  Remove dead enemies from vector
// ─────────────────────────────────────────
void WaveManager::cleanupDead()
{
    for (int i = static_cast<int>(enemies.size()) - 1; i >= 0; --i)
    {
        if (!enemies[i]->isAlive())
        {
            delete enemies[i];
            enemies.erase(enemies.begin() + i);
        }
    }
}

// ─────────────────────────────────────────
//  Wave complete check
// ─────────────────────────────────────────
bool WaveManager::isWaveComplete() const
{
    if (!spawnQueue.empty()) return false;
    for (Enemy* e : enemies)
        if (e->isAlive()) return false;
    return true;
}

// ─────────────────────────────────────────
//  Update — called every frame
// ─────────────────────────────────────────
void WaveManager::update(float dt)
{
    // ── Countdown phase ──────────────────
    if (countingDown)
    {
        countdown -= dt;
        if (countdown <= 0.f)
        {
            countdown = 0.f;
            countingDown = false;
            waveActive = true;
            spawnTimer = 0.f;
        }
        return;
    }

    if (!waveActive) return;

    // ── Spawn phase ──────────────────────
    spawnTimer += dt;

    while (!spawnQueue.empty() && spawnTimer >= spawnQueue.front().delay)
    {
        spawnEnemy(spawnQueue.front());
        spawnQueue.pop();
    }

    // ── Update all enemies ───────────────
    // NOTE: enemy update(dt) and move() are called by Game::updatePlaying
    // after blocking is resolved, so Game controls the exact order.

    // ── Handle splitter deaths ───────────
    handleSplits();

    // ── Check wave complete ───────────────
    if (isWaveComplete())
    {
        waveActive = false;
        if (currentWave >= 5)
            allWavesCleared = true;
    }

    // ── Remove dead enemies ───────────────
    // Called last so Game can read dead enemies first (rewards, core damage)
    cleanupDead();
}