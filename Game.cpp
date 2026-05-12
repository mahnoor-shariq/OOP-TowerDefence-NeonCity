#include "Game.h"
#include "Enemy.h"
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <fstream>
#include <filesystem>

static void getAdjacentLanes(int lane, int& above, int& below);

// ─────────────────────────────────────────
//  Constructor / Destructor
// ─────────────────────────────────────────
Game::Game()
    : window(sf::VideoMode({ 1280u, 720u }), "Neon City: System Defense"),
    state(GameState::MAIN_MENU),
    grid(), hud(), waveManager(grid),
    bgSprite(nullptr), coreSprite(nullptr),
    menuBgSprite(nullptr), gameOverBgSprite(nullptr), winBgSprite(nullptr),
    pauseBgSprite(nullptr), pauseBtnSprite(nullptr),
    howToPlaySprite(nullptr),
    GOLD(200), coreHp(MAX_CORE_HP),
    towerIdCounter(1), nextProjectileId(1),
    enemiesKilled(0), waveReached(1),
    menuSelection(0), pauseSelection(0), gameOverSelection(0), winSelection(0),
    confirmReason(ConfirmReason::NEW_GAME_FROM_MENU),
    previousState(GameState::WIN)
{
    window.setFramerateLimit(60);
    std::srand(static_cast<unsigned>(std::time(nullptr)));
}

Game::~Game()
{
    delete bgSprite; delete coreSprite;
    delete menuBgSprite; delete gameOverBgSprite; delete winBgSprite;
    delete pauseBgSprite; delete pauseBtnSprite;
    delete howToPlaySprite;
    for (Tower* t : towers)      delete t;
    for (Projectile* p : projectiles) delete p;
}

// ─────────────────────────────────────────
//  Load assets
// ─────────────────────────────────────────
bool Game::loadAssets()
{
    if (!font.openFromFile("assets/fonts/neon.ttf"))                           return false;
    if (!hud.loadAssets())                                                     return false;
    if (!hud.loadShopIcons(
        "assets/images/towers/cannon.png",
        "assets/images/towers/sniper.png",
        "assets/images/towers/machinegun.png",
        "assets/images/towers/slow.png",
        "assets/images/towers/freeze.png"))                                 return false;

    if (!texCannon.loadFromFile("assets/images/towers/cannon.png"))            return false;
    if (!texSniper.loadFromFile("assets/images/towers/sniper.png"))            return false;
    if (!texMachineGun.loadFromFile("assets/images/towers/machinegun.png"))    return false;
    if (!texSlow.loadFromFile("assets/images/towers/slow.png"))                return false;
    if (!texPulse.loadFromFile("assets/images/towers/freeze.png"))              return false;

    if (!texBullet.loadFromFile("assets/images/projectiles/bullet.png"))       return false;
    if (!texShell.loadFromFile("assets/images/projectiles/shell.png"))         return false;
    if (!texSnowflake.loadFromFile("assets/images/projectiles/snowflake.png")) return false;
 

    if (!texBackground.loadFromFile("assets/images/background.png"))           return false;
    if (!texCore.loadFromFile("assets/images/ui/core.png"))                    return false;
    if (!texMenuBg.loadFromFile("assets/images/menu_bg.png"))                  return false;
    if (!texGameOverBg.loadFromFile("assets/images/gameover_bg.png"))          return false;
    if (!texWinBg.loadFromFile("assets/images/win_bg.png"))                    return false;
    if (!texPauseBg.loadFromFile("assets/images/pause_bg.png"))                return false;
    if (!texPauseBtn.loadFromFile("assets/images/ui/pause.png"))               return false;
    if (!menuMusic.openFromFile("assets/audios/menu.ogg"))         return false;
    if (!gameMusic.openFromFile("assets/audios/game.ogg"))         return false;
    if (!winMusic.openFromFile("assets/audios/win.ogg"))           return false;
    if (!gameOverMusic.openFromFile("assets/audios/gameover.ogg")) return false;

    menuMusic.setLooping(true);
    gameMusic.setLooping(true);

    winMusic.setLooping(false);
    gameOverMusic.setLooping(false);

    // How To Play screen — non-fatal if missing, we'll draw a fallback
    texHowToPlay.loadFromFile("assets/images/howtoplay.png");

    bgSprite = new sf::Sprite(texBackground);
    coreSprite = new sf::Sprite(texCore);
    menuBgSprite = new sf::Sprite(texMenuBg);
    gameOverBgSprite = new sf::Sprite(texGameOverBg);
    winBgSprite = new sf::Sprite(texWinBg);
    pauseBgSprite = new sf::Sprite(texPauseBg);
    pauseBtnSprite = new sf::Sprite(texPauseBtn);

    // Only create howToPlaySprite if texture loaded successfully
    if (texHowToPlay.getSize().x > 0)
    {
        howToPlaySprite = new sf::Sprite(texHowToPlay);
        // Scale to fill the window
        howToPlaySprite->setScale({
            1280.f / static_cast<float>(texHowToPlay.getSize().x),
            720.f / static_cast<float>(texHowToPlay.getSize().y)
            });
        howToPlaySprite->setPosition({ 0.f, 0.f });
    }

    auto scaleSprite = [](sf::Sprite* s, const sf::Texture& t, float w, float h) {
        s->setScale({ w / t.getSize().x, h / t.getSize().y });
        };

    scaleSprite(bgSprite, texBackground, 1280.f, 560.f);
    bgSprite->setPosition({ 0.f, Grid::getHudH() });

    scaleSprite(coreSprite, texCore, 120.f, 560.f);
    coreSprite->setPosition({ 0.f, Grid::getHudH() });

    scaleSprite(menuBgSprite, texMenuBg, 1280.f, 720.f);
    scaleSprite(gameOverBgSprite, texGameOverBg, 1280.f, 720.f);
    scaleSprite(winBgSprite, texWinBg, 1280.f, 720.f);
    scaleSprite(pauseBgSprite, texPauseBg, 1280.f, 720.f);

    float pbs = 32.f / static_cast<float>(texPauseBtn.getSize().y);
    pauseBtnSprite->setScale({ pbs, pbs });
    const float PBTN_X = 1138.f;
    const float PBTN_Y = (Grid::getHudH() - 32.f) / 2.f;
    pauseBtnSprite->setPosition({ PBTN_X, PBTN_Y });
    pauseBtnRect = sf::FloatRect({ PBTN_X, PBTN_Y }, { 32.f, 32.f });

    // "Return to Menu" button — matches the box visible in howtoplay.png
    // Centred horizontally, near the bottom of the screen
    const float btnW = 260.f;
    const float btnH = 52.f;
    const float btnX = (1280.f - btnW) / 2.f;   // 510
    const float btnY = 720.f - 72.f;             // 648
    howToPlayReturnBtnRect = sf::FloatRect({ btnX, btnY }, { btnW, btnH });

    if (!waveManager.loadTextures()) return false;
    return true;
}

// ─────────────────────────────────────────
//  Start new game
// ─────────────────────────────────────────
void Game::startNewGame()
{
    std::remove(SAVE_FILE);
    GOLD = 200; coreHp = MAX_CORE_HP;
    enemiesKilled = 0; waveReached = 1;
    towerIdCounter = 1; nextProjectileId = 1;

    for (Tower* t : towers)      delete t;
    for (Projectile* p : projectiles) delete p;
    for (Enemy* e : waveManager.enemies) delete e;
    towers.clear();
    projectiles.clear();
    waveManager.enemies.clear();

    for (int c = 0; c < Grid::NUM_COLS; ++c)
        for (int l = 0; l < Grid::NUM_LANES; ++l)
            grid.vacate(c, l);

    hud.clearSelection();
    waveManager.allWavesCleared = false;
    waveManager.startWaveCountdown(1);
    state = GameState::PLAYING;
}

// ─────────────────────────────────────────
//  Save / Load
// ─────────────────────────────────────────
bool Game::hasSaveFile() const
{
    std::ifstream f(SAVE_FILE);
    return f.good();
}

void Game::saveGame()
{
    std::ofstream f(SAVE_FILE);
    if (!f) return;

    f << GOLD << "\n" << coreHp << "\n"
        << enemiesKilled << "\n" << waveReached << "\n";
    f << waveManager.getCurrentWave() << "\n";
    f << (waveManager.isCountingDown() ? 1 : 0) << "\n";
    f << waveManager.getCountdown() << "\n";
    f << waveManager.spawnTimer << "\n";

    f << towers.size() << "\n";
    for (Tower* t : towers)
    {
        f << t->getType() << " "
            << t->getGridCol() << " "
            << t->getGridLane() << " "
            << t->getX() << " "
            << t->getY() << " "
            << t->getHp() << "\n";
    }

    int aliveCount = 0;
    for (Enemy* e : waveManager.enemies) if (e->isAlive()) ++aliveCount;
    f << aliveCount << "\n";
    for (Enemy* e : waveManager.enemies)
    {
        if (!e->isAlive()) continue;
        f << e->getType() << " "
            << e->getX() << " "
            << e->getY() << " "
            << e->getLane() << " "
            << e->getHp() << "\n";
    }

    // Save remaining spawn queue
    // Copy queue to temp to iterate it (std::queue has no iterator)
    std::queue<SpawnEntry> tempQueue = waveManager.spawnQueue;
    f << tempQueue.size() << "\n";
    while (!tempQueue.empty())
    {
        const SpawnEntry& entry = tempQueue.front();
        f << entry.type << " " << entry.lane << " " << entry.delay << "\n";
        tempQueue.pop();
    }
}

bool Game::loadGame()
{
    std::ifstream f(SAVE_FILE);
    if (!f) return false;

    int   loadGold, loadCoreHp, loadKills, loadWaveReached;
    int   loadWave, loadCountingDown;
    float loadCountdown, loadSpawnTimer;

    f >> loadGold >> loadCoreHp >> loadKills >> loadWaveReached;
    f >> loadWave >> loadCountingDown >> loadCountdown >> loadSpawnTimer;
    if (f.fail()) return false;

    for (Tower* t : towers)              delete t;
    for (Projectile* p : projectiles)    delete p;
    for (Enemy* e : waveManager.enemies) delete e;
    towers.clear(); projectiles.clear(); waveManager.enemies.clear();

    for (int c = 0; c < Grid::NUM_COLS; ++c)
        for (int l = 0; l < Grid::NUM_LANES; ++l)
            grid.vacate(c, l);

    GOLD = loadGold; coreHp = loadCoreHp;
    enemiesKilled = loadKills; waveReached = loadWaveReached;
    towerIdCounter = 1; nextProjectileId = 1;

    int towerCount = 0;
    f >> towerCount;
    if (f.fail()) return false;

    for (int i = 0; i < towerCount; ++i)
    {
        std::string type; int col, lane, hp; float tx, ty;
        f >> type >> col >> lane >> tx >> ty >> hp;
        if (f.fail()) return false;

        Tower* t = createTower(type, tx, ty, col, lane);
        if (t)
        {
            int dmg = t->getMaxHp() - hp;
            if (dmg > 0) t->takeDamage(dmg);
            grid.occupy(col, lane);
            towers.push_back(t);
        }
    }

    int enemyCount = 0;
    f >> enemyCount;
    if (f.fail()) return false;

    for (int i = 0; i < enemyCount; ++i)
    {
        std::string type; float ex, ey; int lane, hp;
        f >> type >> ex >> ey >> lane >> hp;
        if (f.fail()) return false;

        int eid = waveManager.nextEnemyId++;
        Enemy* e = nullptr;

        if (type == "BasicEnemy")         e = new BasicEnemy(eid, ex, ey, lane, waveManager.texCrawler);
        else if (type == "FastEnemy")     e = new FastEnemy(eid, ex, ey, lane, waveManager.texDasher);
        else if (type == "TankEnemy")     e = new TankEnemy(eid, ex, ey, lane, waveManager.texBrute);
        else if (type == "FlyingEnemy")   e = new FlyingEnemy(eid, ex, ey, lane, waveManager.texPhantom);
        else if (type == "SplitterEnemy") e = new SplitterEnemy(eid, ex, ey, lane, waveManager.texSplitter);

        if (e)
        {
            int dmg = e->getMaxHp() - hp;
            if (dmg > 0) e->takeDamage(dmg);
            waveManager.enemies.push_back(e);
        }
    }

    // Restore spawn queue
    int queueCount = 0;
    f >> queueCount;
    while (!waveManager.spawnQueue.empty()) waveManager.spawnQueue.pop();
    for (int i = 0; i < queueCount; ++i)
    {
        SpawnEntry entry;
        f >> entry.type >> entry.lane >> entry.delay;
        if (f.fail()) break;
        waveManager.spawnQueue.push(entry);
    }

    waveManager.currentWave = loadWave;
    waveManager.waveActive = true;
    waveManager.countingDown = false;
    waveManager.allWavesCleared = false;
    waveManager.spawnTimer = loadSpawnTimer;
    waveManager.countdown = 0.f;

    hud.clearSelection();
    state = GameState::PLAYING;
    return true;
}

   

// ─────────────────────────────────────────
//  Main loop
// ─────────────────────────────────────────
void Game::run()
{
    if (!loadAssets()) return;

    updateMusic();

    sf::View view(sf::FloatRect({ 0.f, 0.f }, { 1280.f, 720.f }));
    window.setView(view);

    while (window.isOpen())
    {
        float dt = clock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;
        processEvents();
        update(dt);
        updateMusic();
        render();
    }
}

// ─────────────────────────────────────────
//  Events
// ─────────────────────────────────────────
void Game::processEvents()
{
    while (auto event = window.pollEvent())
    {

        // Start music after first user interaction
        static bool audioStarted = false;

        if (!audioStarted)
        {
            if (event->is<sf::Event::KeyPressed>() ||
                event->is<sf::Event::MouseButtonPressed>())
            {
                updateMusic();
                audioStarted = true;
            }
        }


        if (event->is<sf::Event::Closed>())
        {
            if (state == GameState::PLAYING || state == GameState::PAUSED)
                saveGame();
            window.close();
            return;
        }

        switch (state)
        {
        case GameState::MAIN_MENU:   handleMenuEvent(*event);       break;
        case GameState::HOW_TO_PLAY: handleHowToPlayEvent(*event);  break;
        case GameState::PLAYING:     handlePlayingEvent(*event);    break;
        case GameState::PAUSED:      handlePausedEvent(*event);     break;
        case GameState::CONFIRM:     handleConfirmEvent(*event);    break;
        case GameState::GAME_OVER:   handleGameOverEvent(*event);   break;
        case GameState::WIN:         handleWinEvent(*event);        break;
        }
    }
}

// ─────────────────────────────────────────
//  Menu event
// ─────────────────────────────────────────
void Game::handleMenuEvent(const sf::Event& event)
{
    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Up)
            menuSelection = (menuSelection - 1 + 4) % 4;
        if (key->code == sf::Keyboard::Key::Down)
            menuSelection = (menuSelection + 1) % 4;
        if (key->code == sf::Keyboard::Key::Enter ||
            key->code == sf::Keyboard::Key::Space)
        {
            if (menuSelection == 0)
            {
                if (hasSaveFile()) { confirmReason = ConfirmReason::NEW_GAME_FROM_MENU; state = GameState::CONFIRM; }
                else startNewGame();
            }
            if (menuSelection == 1) { if (hasSaveFile()) loadGame(); }
            if (menuSelection == 2) { state = GameState::HOW_TO_PLAY; }
            if (menuSelection == 3) window.close();
        }
    }

    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (click->button == sf::Mouse::Button::Left)
        {
            sf::Vector2f mf = window.mapPixelToCoords(click->position);
            float my = mf.y;
            float startY = 330.f * 0.7031f;
            float spacing = 130.f * 0.7031f;
            float halfH = 45.f * 0.7031f;

            if (my >= startY - halfH && my <= startY + halfH)
            {
                if (hasSaveFile()) { confirmReason = ConfirmReason::NEW_GAME_FROM_MENU; state = GameState::CONFIRM; }
                else startNewGame();
            }
            else if (my >= startY + spacing - halfH && my <= startY + spacing + halfH)
            {
                if (hasSaveFile()) loadGame();
            }
            else if (my >= startY + spacing * 2 - halfH && my <= startY + spacing * 2 + halfH)
            {
                state = GameState::HOW_TO_PLAY;
            }
            else if (my >= startY + spacing * 3 - halfH && my <= startY + spacing * 3 + halfH)
            {
                window.close();
            }
        }
    }
}

// ─────────────────────────────────────────
//  How To Play event
// ─────────────────────────────────────────
void Game::handleHowToPlayEvent(const sf::Event& event)
{
    // Keyboard: Escape or Backspace returns to menu
    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Escape ||
            key->code == sf::Keyboard::Key::Backspace ||
            key->code == sf::Keyboard::Key::Enter)
        {
            state = GameState::MAIN_MENU;
            menuSelection = 0;
            return;
        }
    }

    // Mouse click: check the "Return to Menu" button at bottom-centre
    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (click->button == sf::Mouse::Button::Left)
        {
            sf::Vector2f mf = window.mapPixelToCoords(click->position);
            if (howToPlayReturnBtnRect.contains(mf))
            {
                state = GameState::MAIN_MENU;
                menuSelection = 0;
            }
        }
    }
}

// ─────────────────────────────────────────
//  Playing / Paused / Confirm events
// ─────────────────────────────────────────
void Game::handlePlayingEvent(const sf::Event& event)
{
    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::P)
        {
            pauseSelection = 0;
            state = GameState::PAUSED;
            return;
        }
    }

    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (click->button == sf::Mouse::Button::Left)
        {
            sf::Vector2f mf = window.mapPixelToCoords(click->position);
            sf::Vector2i mp = { static_cast<int>(mf.x), static_cast<int>(mf.y) };
            float my = mf.y;

            if (pauseBtnRect.contains(mf))
            {
                pauseSelection = 0;
                state = GameState::PAUSED;
                return;
            }

            if (my >= Grid::getShopY())
                hud.handleShopClick(mp);
            else if (my >= Grid::getHudH())
            {
                bool clickedPulse = false;
                for (Tower* t : towers)
                {
                    if (t->getType() != "PulseTower") continue;
                    PulseTower* pt = static_cast<PulseTower*>(t);
                    if (pt->isTriggered()) continue;
                    sf::FloatRect bounds({ pt->getX(), pt->getY() }, { 56.f, 56.f });
                    if (bounds.contains(mf))
                    {
                        int laneAbove, laneBelow;
                        getAdjacentLanes(pt->getGridLane(), laneAbove, laneBelow);
                        pt->trigger(waveManager.enemies, laneAbove, laneBelow);
                        hud.clearSelection();
                        clickedPulse = true;
                        break;
                    }
                }
                if (!clickedPulse && hud.hasSelection())
                    tryPlaceTower(mp);
            }
        }
        if (click->button == sf::Mouse::Button::Right)
            hud.clearSelection();
    }

    if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
    {
        sf::Vector2f mf = window.mapPixelToCoords(moved->position);
        grid.updateHover({ static_cast<int>(mf.x), static_cast<int>(mf.y) });
    }
}

void Game::handlePausedEvent(const sf::Event& event)
{
    const float btnY[] = { 385.f, 471.f, 555.f };
    const float halfH = 38.f;

    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::P ||
            key->code == sf::Keyboard::Key::Escape)
        {
            state = GameState::PLAYING; return;
        }

        if (key->code == sf::Keyboard::Key::Up)
            pauseSelection = (pauseSelection - 1 + 3) % 3;
        if (key->code == sf::Keyboard::Key::Down)
            pauseSelection = (pauseSelection + 1) % 3;

        if (key->code == sf::Keyboard::Key::Enter ||
            key->code == sf::Keyboard::Key::Space)
        {
            if (pauseSelection == 0) { state = GameState::PLAYING; }
            if (pauseSelection == 1) { confirmReason = ConfirmReason::RESTART_FROM_PAUSE; state = GameState::CONFIRM; }
            if (pauseSelection == 2) { saveGame(); state = GameState::MAIN_MENU; menuSelection = 0; }
        }
    }

    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (click->button == sf::Mouse::Button::Left)
        {
            sf::Vector2f mf = window.mapPixelToCoords(click->position);
            float my = mf.y;

            if (my >= btnY[0] - halfH && my <= btnY[0] + halfH) { state = GameState::PLAYING; }
            else if (my >= btnY[1] - halfH && my <= btnY[1] + halfH) { confirmReason = ConfirmReason::RESTART_FROM_PAUSE; state = GameState::CONFIRM; }
            else if (my >= btnY[2] - halfH && my <= btnY[2] + halfH) { saveGame(); state = GameState::MAIN_MENU; menuSelection = 0; }
        }
    }
}

// ─────────────────────────────────────────
//  Update
// ─────────────────────────────────────────
void Game::update(float dt)
{
    if (state == GameState::PLAYING)
        updatePlaying(dt);
}

void Game::updatePlaying(float dt)
{
    checkEnemiesReachedCore();
    checkDeadEnemies();
    waveManager.update(dt);

    for (Enemy* e : waveManager.enemies)
    {
        if (!e->isAlive()) continue;
        e->update(dt);
    }

    updateBlocking(dt);

    for (Enemy* e : waveManager.enemies)
    {
        if (!e->isAlive()) continue;
        e->move();
    }

    updateTowers(dt);
    updateProjectiles(dt);
    checkWaveTransition();
}

// ─────────────────────────────────────────
//  Tower placement
// ─────────────────────────────────────────
void Game::tryPlaceTower(sf::Vector2i mousePos)
{
    int col = 0, lane = 0;
    if (!grid.mouseToCell(mousePos, col, lane)) return;
    int cost = hud.getSelectedCost();
    if (GOLD < cost) return;

    sf::Vector2f pos = grid.cellToPixel(col, lane);
    Tower* t = createTower(hud.getSelectedType(), pos.x, pos.y + 14.f, col, lane);
    if (!t) return;

    GOLD -= cost;
    grid.occupy(col, lane);
    towers.push_back(t);
    hud.clearSelection();
}

Tower* Game::createTower(const std::string& type, float x, float y, int col, int lane)
{
    int id = towerIdCounter++;
    if (type == "CannonTower")     return new CannonTower(id, x, y, col, lane, texCannon);
    if (type == "SniperTower")     return new SniperTower(id, x, y, col, lane, texSniper);
    if (type == "MachineGunTower") return new MachineGunTower(id, x, y, col, lane, texMachineGun);
    if (type == "SlowTower")       return new SlowTower(id, x, y, col, lane, texSlow);
    if (type == "PulseTower")
    {
        PulseTower* pt = new PulseTower(id, x + 3.f, y, col, lane, texPulse);
        pt->loadSnowflake("assets/images/projectiles/snowflake.png");
        return pt;
    }
    return nullptr;
}

// ─────────────────────────────────────────
//  Adjacent lanes helper
// ─────────────────────────────────────────
static void getAdjacentLanes(int lane, int& above, int& below)
{
    above = (lane > 0) ? lane - 1 : -1;
    below = (lane < Grid::NUM_LANES - 1) ? lane + 1 : -1;
}

// ─────────────────────────────────────────
//  Blocking
// ─────────────────────────────────────────
void Game::updateBlocking(float dt)
{
    for (Enemy* e : waveManager.enemies)
    {
        if (e->ignoresBlocks()) continue;
        e->setBlocked(false);
    }

    for (Tower* t : towers)
    {
        if (!t->isAlive()) continue;

        float tX = t->getX();
        float tXEnd = tX + Grid::CELL_W;
        int   tLane = t->getGridLane();

        Enemy* blocker = nullptr;
        float  closestX = 1e9f;

        for (Enemy* e : waveManager.enemies)
        {
            if (!e->isAlive())         continue;
            if (e->ignoresBlocks())    continue;
            if (e->getLane() != tLane) continue;

            float ex = e->getX();
            float eRight = ex + 56.f;

            if (ex <= tXEnd + 10.f && eRight >= tX - 10.f)
            {
                if (ex < closestX) { closestX = ex; blocker = e; }
            }
        }

        if (blocker)
        {
            blocker->setBlocked(true);
            if (blocker->shouldDealBlockDamage())
            {
                t->takeDamage(25);
                if (!t->isAlive()) blocker->resetBlockTimer();
            }
        }
    }
}

// ─────────────────────────────────────────
//  Tower update
// ─────────────────────────────────────────
void Game::updateTowers(float dt)
{
    for (int i = static_cast<int>(towers.size()) - 1; i >= 0; --i)
    {
        Tower* t = towers[i];

        if (!t->isAlive())
        {
            grid.vacate(t->getGridCol(), t->getGridLane());
            delete towers[i];
            towers.erase(towers.begin() + i);
            continue;
        }

        t->tickCooldown(dt);

        int above, below;
        getAdjacentLanes(t->getGridLane(), above, below);

        if (t->getType() == "SlowTower")
        {
            static_cast<SlowTower*>(t)->applySlowToAll(waveManager.enemies, above, below);
            continue;
        }

        if (t->getType() == "PulseTower")
        {
            static_cast<PulseTower*>(t)->tickSnowflake(dt);
            continue;
        }

        if (!t->canFire()) continue;
        Enemy* target = t->pickTarget(waveManager.enemies, above, below);
        if (!target) continue;
        fireProjectile(t, target);
        t->resetCooldown();
    }
}

// ─────────────────────────────────────────
//  Fire projectile
// ─────────────────────────────────────────
void Game::fireProjectile(Tower* tower, Enemy* target)
{
    sf::Texture* tex = (tower->getType() == "CannonTower") ? &texShell : &texBullet;
    projectiles.push_back(new Projectile(
        nextProjectileId++,
        tower->getX() + 32.f, tower->getY() + 27.f,
        target->getX() + 32.f, target->getY() + 32.f,
        target->getId(), tower->getDamage(), 400.f, *tex));
}

// ─────────────────────────────────────────
//  Projectile update
// ─────────────────────────────────────────
void Game::updateProjectiles(float dt)
{
    for (int i = static_cast<int>(projectiles.size()) - 1; i >= 0; --i)
    {
        Projectile* p = projectiles[i];
        float tx = -999.f, ty = -999.f;

        for (Enemy* e : waveManager.enemies)
        {
            if (e->getId() == p->getTargetId() && e->isAlive())
            {
                tx = e->getX() + 32.f; ty = e->getY() + 32.f; break;
            }
        }

        if (tx < -998.f)
        {
            delete projectiles[i];
            projectiles.erase(projectiles.begin() + i);
            continue;
        }

        bool done = p->update(dt, tx, ty);

        if (done)
        {
            if (p->hasHit())
            {
                for (Enemy* e : waveManager.enemies)
                {
                    if (e->getId() == p->getTargetId() && e->isAlive())
                    {
                        e->takeDamage(p->getDamage()); break;
                    }
                }
            }
            delete projectiles[i];
            projectiles.erase(projectiles.begin() + i);
        }
    }
}

// ─────────────────────────────────────────
//  Core damage + GOLD rewards
// ─────────────────────────────────────────
void Game::checkEnemiesReachedCore()
{
    for (Enemy* e : waveManager.enemies)
    {
        if (!e->isAlive()) continue;
        if (e->getX() <= grid.getCoreRightEdge())
        {
            coreHp--;
            e->setAlive(false);
            if (coreHp <= 0)
            {
                coreHp = 0;
                waveReached = waveManager.getCurrentWave();
                std::remove(SAVE_FILE);
                gameOverSelection = 0;
                state = GameState::GAME_OVER;
                return;
            }
        }
    }
}

void Game::checkDeadEnemies()
{
    for (Enemy* e : waveManager.enemies)
    {
        if (!e->isAlive() && e->getX() > grid.getCoreRightEdge())
        {
            GOLD += e->getReward();
            enemiesKilled++;
        }
    }
}

// ─────────────────────────────────────────
//  Wave transition
// ─────────────────────────────────────────
void Game::checkWaveTransition()
{
    if (waveManager.areAllWavesCleared())
    {
        waveReached = MAX_WAVES;
        std::remove(SAVE_FILE);
        winSelection = 0;
        state = GameState::WIN;
        return;
    }

    if (!waveManager.isWaveActive() &&
        !waveManager.isCountingDown() &&
        !waveManager.areAllWavesCleared())
    {
        int next = waveManager.getCurrentWave() + 1;
        if (next <= MAX_WAVES)
        {
            GOLD += 25;
            waveManager.startWaveCountdown(next);
            saveGame();
        }
    }
}

void Game::updateMusic()
{
    if (state == previousState)
        return;

    // Menu-related states
    bool oldMenu =
        previousState == GameState::MAIN_MENU ||
        previousState == GameState::HOW_TO_PLAY ||
        previousState == GameState::CONFIRM;

    bool newMenu =
        state == GameState::MAIN_MENU ||
        state == GameState::HOW_TO_PLAY ||
        state == GameState::CONFIRM;

    // Gameplay-related states
    bool oldGame =
        previousState == GameState::PLAYING ||
        previousState == GameState::PAUSED;

    bool newGame =
        state == GameState::PLAYING ||
        state == GameState::PAUSED;

    // Don't restart music if staying within same group
    if ((oldMenu && newMenu) || (oldGame && newGame))
    {
        previousState = state;
        return;
    }

    previousState = state;

    menuMusic.stop();
    gameMusic.stop();
    winMusic.stop();
    gameOverMusic.stop();

    if (newMenu)
    {
        menuMusic.play();
    }
    else if (newGame)
    {
        gameMusic.play();
    }
    else if (state == GameState::WIN)
    {
        winMusic.play();
    }
    else if (state == GameState::GAME_OVER)
    {
        gameOverMusic.play();
    }
}

// ─────────────────────────────────────────
//  Render dispatcher
// ─────────────────────────────────────────
void Game::render()
{
    window.clear(sf::Color(5, 10, 25));
    switch (state)
    {
    case GameState::MAIN_MENU:   renderMainMenu();   break;
    case GameState::HOW_TO_PLAY: renderHowToPlay();  break;
    case GameState::PLAYING:     renderPlaying();    break;
    case GameState::PAUSED:      renderPaused();     break;
    case GameState::CONFIRM:     renderConfirm();    break;
    case GameState::GAME_OVER:   renderGameOver();   break;
    case GameState::WIN:         renderWin();        break;
    }
    window.display();
}

// ─────────────────────────────────────────
//  Render: Main Menu
// ─────────────────────────────────────────
void Game::renderMainMenu()
{
    if (menuBgSprite) window.draw(*menuBgSprite);

    const char* options[] = { "NEW GAME", "LOAD GAME", "HOW TO PLAY", "EXIT" };
    float centerX = 626.f;
    float startY = 330.f * 0.7031f;
    float spacing = 130.f * 0.7031f;
    float offsets[] = { 6.f, 6.f, 2.f, 0.f };
    bool  saveExists = hasSaveFile();

    for (int i = 0; i < 4; ++i)
    {
        sf::Text opt(font, options[i], 22);
        bool disabled = (i == 1 && !saveExists);
        opt.setFillColor(disabled ? sf::Color(80, 80, 80, 180) :
            i == menuSelection ? sf::Color(0, 255, 200) :
            sf::Color(200, 200, 200, 200));
        sf::FloatRect b = opt.getLocalBounds();
        opt.setOrigin({ b.position.x + b.size.x / 2.f,
                        b.position.y + b.size.y / 2.f });
        opt.setPosition({ centerX, startY + i * spacing + offsets[i] });
        window.draw(opt);
    }
}

// ─────────────────────────────────────────
//  Render: How To Play
// ─────────────────────────────────────────
void Game::renderHowToPlay()
{
    // Draw the full-screen how-to-play image
    if (howToPlaySprite)
    {
        window.draw(*howToPlaySprite);
    }
    else
    {
        // Fallback dark background if image failed to load
        sf::RectangleShape bg({ 1280.f, 720.f });
        bg.setFillColor(sf::Color(5, 10, 25));
        window.draw(bg);

        sf::Text title(font, "HOW TO PLAY", 40);
        title.setFillColor(sf::Color(0, 255, 200));
        sf::FloatRect tb = title.getLocalBounds();
        title.setOrigin({ tb.position.x + tb.size.x / 2.f,
                          tb.position.y + tb.size.y / 2.f });
        title.setPosition({ 640.f, 80.f });
        window.draw(title);

        sf::Text note(font, "howtoplay.png not found in assets/images/", 18);
        note.setFillColor(sf::Color(200, 80, 80));
        sf::FloatRect nb = note.getLocalBounds();
        note.setOrigin({ nb.position.x + nb.size.x / 2.f,
                         nb.position.y + nb.size.y / 2.f });
        note.setPosition({ 640.f, 360.f });
        window.draw(note);
    }

    // ── "RETURN TO MENU" button drawn on top of the image ──
    // Matches the empty box visible at the bottom-centre of howtoplay.png
    const float btnW = 260.f;
    const float btnH = 52.f;
    const float btnX = (1280.f - btnW) / 2.f;   // 510
    const float btnY = 720.f - 72.f;             // 648

    // Filled box with neon border (sits inside / over the pre-drawn box in the PNG)
    sf::RectangleShape btnBox({ btnW, btnH });
    btnBox.setFillColor(sf::Color(0, 20, 40, 220));
    btnBox.setOutlineColor(sf::Color(0, 255, 200, 230));
    btnBox.setOutlineThickness(2.f);
    btnBox.setPosition({ btnX, btnY });
    window.draw(btnBox);

    sf::Text btnLabel(font, "RETURN TO MENU", 20);
    btnLabel.setFillColor(sf::Color(0, 255, 200));
    sf::FloatRect lb = btnLabel.getLocalBounds();
    btnLabel.setOrigin({ lb.position.x + lb.size.x / 2.f,
                         lb.position.y + lb.size.y / 2.f });
    btnLabel.setPosition({ btnX + btnW / 2.f, btnY + btnH / 2.f });
    window.draw(btnLabel);

    // Keyboard hint (small, bottom-right area)
    sf::Text hint(font, "ESC / ENTER", 13);
    hint.setFillColor(sf::Color(120, 120, 120, 180));
    sf::FloatRect hb = hint.getLocalBounds();
    hint.setOrigin({ hb.position.x + hb.size.x / 2.f,
                     hb.position.y + hb.size.y / 2.f });
    hint.setPosition({ btnX + btnW / 2.f, btnY + btnH + 14.f });
    window.draw(hint);
}

// ─────────────────────────────────────────
//  Render: Playing
// ─────────────────────────────────────────
void Game::renderPlaying()
{
    if (bgSprite)   window.draw(*bgSprite);
    grid.render(window);
    if (coreSprite) window.draw(*coreSprite);

    for (Tower* t : towers)              t->render(window);
    for (Enemy* e : waveManager.enemies) e->render(window);
    for (Projectile* p : projectiles)    p->render(window);

    if (pauseBtnSprite) window.draw(*pauseBtnSprite);

    hud.renderTopBar(window,
        waveManager.getCurrentWave(), MAX_WAVES,
        GOLD, coreHp,
        waveManager.isCountingDown(),
        waveManager.getCountdown());

    hud.renderShopBar(window, GOLD);

    if (waveManager.isCountingDown())
        hud.renderCountdown(window,
            waveManager.getCountdown(),
            waveManager.getCurrentWave());
}

// ─────────────────────────────────────────
//  Render: Paused
// ─────────────────────────────────────────

void Game::renderPaused()
{
    // Draw frozen gameplay behind popup
    if (bgSprite)   window.draw(*bgSprite);
    grid.render(window);
    if (coreSprite) window.draw(*coreSprite);

    for (Tower* t : towers)              t->render(window);
    for (Enemy* e : waveManager.enemies) e->render(window);
    for (Projectile* p : projectiles)    p->render(window);

    // Dark overlay
    sf::RectangleShape dim({ 1280.f, 720.f });
    dim.setFillColor(sf::Color(0, 0, 0, 170));
    window.draw(dim);

    // Popup box
    const float boxW = 520.f;
    const float boxH = 340.f;
    const float boxX = (1280.f - boxW) / 2.f;
    const float boxY = (720.f - boxH) / 2.f;

    sf::RectangleShape box({ boxW, boxH });
    box.setFillColor(sf::Color(5, 15, 30, 245));
    box.setOutlineColor(sf::Color(0, 255, 200, 220));
    box.setOutlineThickness(2.f);
    box.setPosition({ boxX, boxY });
    window.draw(box);

    // Title
    sf::Text title(font, "PAUSED", 32);
    title.setFillColor(sf::Color(0, 255, 200));

    sf::FloatRect tb = title.getLocalBounds();
    title.setOrigin({
        tb.position.x + tb.size.x / 2.f,
        tb.position.y + tb.size.y / 2.f
        });

    title.setPosition({ 640.f, boxY + 55.f });
    window.draw(title);

    // Options
    const char* options[] =
    {
        "RESUME GAME",
        "RESTART GAME",
        "MAIN MENU"
    };

    const float optionY[] =
    {
        boxY + 145.f,
        boxY + 205.f,
        boxY + 265.f
    };

    for (int i = 0; i < 3; ++i)
    {
        sf::Text opt(font, options[i], 24);

        opt.setFillColor(
            i == pauseSelection
            ? sf::Color(255, 80, 200)
            : sf::Color(200, 200, 200, 220)
        );

        sf::FloatRect b = opt.getLocalBounds();

        opt.setOrigin({
            b.position.x + b.size.x / 2.f,
            b.position.y + b.size.y / 2.f
            });

        opt.setPosition({ 640.f, optionY[i] });

        window.draw(opt);
    }

    // Small controls hint
    sf::Text hint(font, "ENTER TO SELECT  -  ESC TO RESUME", 14);

    hint.setFillColor(sf::Color(120, 120, 120, 200));

    sf::FloatRect hb = hint.getLocalBounds();

    hint.setOrigin({
        hb.position.x + hb.size.x / 2.f,
        hb.position.y + hb.size.y / 2.f
        });

    hint.setPosition({ 640.f, boxY + boxH - 28.f });

    window.draw(hint);
}

// ─────────────────────────────────────────
//  Confirm event + render
// ─────────────────────────────────────────
void Game::handleConfirmEvent(const sf::Event& event)
{
    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Y)
        {
            startNewGame();
        }
        else if (key->code == sf::Keyboard::Key::N ||
            key->code == sf::Keyboard::Key::Escape)
        {
            state = (confirmReason == ConfirmReason::NEW_GAME_FROM_MENU)
                ? GameState::MAIN_MENU
                : GameState::PAUSED;
        }
    }
}

void Game::renderConfirm()
{
    if (confirmReason == ConfirmReason::NEW_GAME_FROM_MENU)
        renderMainMenu();
    else
        renderPaused();

    sf::RectangleShape dim({ 1280.f, 720.f });
    dim.setFillColor(sf::Color(0, 0, 0, 160));
    window.draw(dim);

    const float boxW = 560.f, boxH = 220.f;
    const float boxX = (1280.f - boxW) / 2.f;
    const float boxY = (720.f - boxH) / 2.f;

    sf::RectangleShape box({ boxW, boxH });
    box.setFillColor(sf::Color(5, 15, 30, 245));
    box.setOutlineColor(sf::Color(0, 255, 200, 200));
    box.setOutlineThickness(2.f);
    box.setPosition({ boxX, boxY });
    window.draw(box);

    sf::Text title(font, "CONFIRM NEW GAME", 24);
    title.setFillColor(sf::Color(255, 80, 80));
    sf::FloatRect tb = title.getLocalBounds();
    title.setOrigin({ tb.position.x + tb.size.x / 2.f,
                      tb.position.y + tb.size.y / 2.f });
    title.setPosition({ 640.f, boxY + 45.f });
    window.draw(title);

    sf::Text warn(font, "Are you sure? Progress will be lost.", 18);
    warn.setFillColor(sf::Color(200, 200, 200));
    sf::FloatRect wb2 = warn.getLocalBounds();
    warn.setOrigin({ wb2.position.x + wb2.size.x / 2.f,
                     wb2.position.y + wb2.size.y / 2.f });
    warn.setPosition({ 640.f, boxY + 100.f });
    window.draw(warn);

    sf::Text yes(font, "[Y]  YES", 22);
    yes.setFillColor(sf::Color(0, 255, 200));
    sf::FloatRect yb = yes.getLocalBounds();
    yes.setOrigin({ yb.position.x + yb.size.x / 2.f,
                    yb.position.y + yb.size.y / 2.f });
    yes.setPosition({ 640.f - 90.f, boxY + 162.f });
    window.draw(yes);

    sf::Text no(font, "[N]  NO", 22);
    no.setFillColor(sf::Color(255, 80, 80));
    sf::FloatRect nb = no.getLocalBounds();
    no.setOrigin({ nb.position.x + nb.size.x / 2.f,
                   nb.position.y + nb.size.y / 2.f });
    no.setPosition({ 640.f + 90.f, boxY + 162.f });
    window.draw(no);
}

// ─────────────────────────────────────────
//  Game Over
// ─────────────────────────────────────────
void Game::handleGameOverEvent(const sf::Event& event)
{
    const float btnY[] = { 518.f, 597.f };
    const float halfH = 38.f;

    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Up)
            gameOverSelection = (gameOverSelection - 1 + 2) % 2;
        if (key->code == sf::Keyboard::Key::Down)
            gameOverSelection = (gameOverSelection + 1) % 2;
        if (key->code == sf::Keyboard::Key::Enter ||
            key->code == sf::Keyboard::Key::Space)
        {
            if (gameOverSelection == 0) startNewGame();
            if (gameOverSelection == 1) { state = GameState::MAIN_MENU; menuSelection = 0; }
        }
    }

    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (click->button == sf::Mouse::Button::Left)
        {
            sf::Vector2f mf = window.mapPixelToCoords(click->position);
            float my = mf.y;
            if (my >= btnY[0] - halfH && my <= btnY[0] + halfH) startNewGame();
            else if (my >= btnY[1] - halfH && my <= btnY[1] + halfH) { state = GameState::MAIN_MENU; menuSelection = 0; }
        }
    }
}

void Game::renderGameOver()
{
    if (gameOverBgSprite) window.draw(*gameOverBgSprite);

    auto drawText = [&](const std::string& str, unsigned sz,
        sf::Color col, float x, float y)
        {
            sf::Text t(font, str, sz);
            t.setFillColor(col);
            sf::FloatRect b = t.getLocalBounds();
            t.setOrigin({ b.position.x + b.size.x / 2.f,
                          b.position.y + b.size.y / 2.f });
            t.setPosition({ x, y });
            window.draw(t);
        };

    drawText("WAVE", 16, sf::Color(0, 220, 180, 200), 564.f, 406.f);
    drawText(std::to_string(waveReached) + " / " + std::to_string(MAX_WAVES),
        28, sf::Color(0, 255, 200), 564.f, 436.f);
    drawText("COINS", 16, sf::Color(0, 220, 180, 200), 824.f, 406.f);
    drawText(std::to_string(GOLD), 28, sf::Color(0, 255, 200), 824.f, 436.f);

    const char* opts[] = { "RESTART GAME", "MAIN MENU" };
    const float btnY[] = { 518.f, 597.f };

    for (int i = 0; i < 2; ++i)
    {
        sf::Text t(font, opts[i], 24);
        t.setFillColor(i == gameOverSelection
            ? sf::Color(255, 80, 200)
            : sf::Color(200, 200, 200, 200));
        sf::FloatRect b = t.getLocalBounds();
        t.setOrigin({ b.position.x + b.size.x / 2.f,
                      b.position.y + b.size.y / 2.f });
        t.setPosition({ 672.f, btnY[i] });
        window.draw(t);
    }
}

// ─────────────────────────────────────────
//  Win
// ─────────────────────────────────────────
void Game::handleWinEvent(const sf::Event& event)
{
    const float btnY[] = { 530.f, 604.f };
    const float halfH = 38.f;

    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Up)
            winSelection = (winSelection - 1 + 2) % 2;
        if (key->code == sf::Keyboard::Key::Down)
            winSelection = (winSelection + 1) % 2;
        if (key->code == sf::Keyboard::Key::Enter ||
            key->code == sf::Keyboard::Key::Space)
        {
            if (winSelection == 0) startNewGame();
            if (winSelection == 1) { state = GameState::MAIN_MENU; menuSelection = 0; }
        }
    }

    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (click->button == sf::Mouse::Button::Left)
        {
            sf::Vector2f mf = window.mapPixelToCoords(click->position);
            float my = mf.y;
            if (my >= btnY[0] - halfH && my <= btnY[0] + halfH) startNewGame();
            else if (my >= btnY[1] - halfH && my <= btnY[1] + halfH) { state = GameState::MAIN_MENU; menuSelection = 0; }
        }
    }
}

void Game::renderWin()
{
    if (winBgSprite) window.draw(*winBgSprite);

    auto drawText = [&](const std::string& str, unsigned sz,
        sf::Color col, float x, float y)
        {
            sf::Text t(font, str, sz);
            t.setFillColor(col);
            sf::FloatRect b = t.getLocalBounds();
            t.setOrigin({ b.position.x + b.size.x / 2.f,
                          b.position.y + b.size.y / 2.f });
            t.setPosition({ x, y });
            window.draw(t);
        };

    drawText("COINS", 16, sf::Color(0, 220, 180, 200), 806.f, 436.f);
    drawText(std::to_string(GOLD), 28, sf::Color(0, 255, 200), 806.f, 466.f);

    const char* opts[] = { "RESTART GAME", "MAIN MENU" };
    const float btnY[] = { 530.f, 604.f };

    for (int i = 0; i < 2; ++i)
    {
        sf::Text t(font, opts[i], 24);
        t.setFillColor(i == winSelection
            ? sf::Color(255, 80, 200)
            : sf::Color(200, 200, 200, 200));
        sf::FloatRect b = t.getLocalBounds();
        t.setOrigin({ b.position.x + b.size.x / 2.f,
                      b.position.y + b.size.y / 2.f });
        t.setPosition({ 672.f, btnY[i] });
        window.draw(t);
    }
}