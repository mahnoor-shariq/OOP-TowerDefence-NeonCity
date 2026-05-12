#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <string>

#include "Grid.h"
#include "HUD.h"
#include "WaveManager.h"
#include "Tower.h"
#include "Projectile.h"

enum class ConfirmReason { NEW_GAME_FROM_MENU, RESTART_FROM_PAUSE };

enum class GameState { MAIN_MENU, HOW_TO_PLAY, PLAYING, PAUSED, CONFIRM, GAME_OVER, WIN };

class Game
{
private:
    sf::RenderWindow    window;
    sf::Clock           clock;
    GameState           state;

    Grid                grid;
    HUD                 hud;
    WaveManager         waveManager;

    // Towers
    std::vector<Tower*>      towers;
    sf::Texture texCannon, texSniper, texMachineGun, texSlow, texPulse;

    // Projectiles
    std::vector<Projectile*> projectiles;
    sf::Texture texBullet, texShell, texPulseRing, texSnowflake;
    int         nextProjectileId;

    // Background / UI textures
    sf::Texture texBackground, texCore;
    sf::Texture texMenuBg, texGameOverBg, texWinBg, texPauseBg, texPauseBtn;
    sf::Texture texHowToPlay;

    sf::Sprite* bgSprite;
    sf::Sprite* coreSprite;
    sf::Sprite* menuBgSprite;
    sf::Sprite* gameOverBgSprite;
    sf::Sprite* winBgSprite;
    sf::Sprite* pauseBgSprite;
    sf::Sprite* pauseBtnSprite;
    sf::Sprite* howToPlaySprite;

    sf::FloatRect pauseBtnRect;
    sf::FloatRect howToPlayReturnBtnRect;

    sf::Font    font;

    // Audio
    sf::Music menuMusic;
    sf::Music gameMusic;
    sf::Music winMusic;
    sf::Music gameOverMusic;

    GameState previousState;

    void updateMusic();

    int         GOLD;
    int         coreHp;
    static constexpr int MAX_CORE_HP = 10;
    static constexpr int MAX_WAVES = 5;

    int         towerIdCounter;
    int         enemiesKilled;
    int         waveReached;

    int         menuSelection;
    int         pauseSelection;
    int         gameOverSelection;
    int         winSelection;
    ConfirmReason confirmReason;

    static constexpr const char* SAVE_FILE = "savegame.txt";

public:
    Game();
    ~Game();
    void run();

private:
    bool loadAssets();
    void startNewGame();

    void saveGame();
    bool loadGame();
    bool hasSaveFile() const;

    void processEvents();
    void update(float dt);
    void render();

    void handleMenuEvent(const sf::Event& event);
    void handleHowToPlayEvent(const sf::Event& event);
    void handlePlayingEvent(const sf::Event& event);
    void handlePausedEvent(const sf::Event& event);
    void handleConfirmEvent(const sf::Event& event);
    void handleGameOverEvent(const sf::Event& event);
    void handleWinEvent(const sf::Event& event);

    void updatePlaying(float dt);
    void updateBlocking(float dt);
    void updateTowers(float dt);
    void updateProjectiles(float dt);
    void fireProjectile(Tower* tower, Enemy* target);
    void checkEnemiesReachedCore();
    void checkDeadEnemies();
    void checkWaveTransition();

    void tryPlaceTower(sf::Vector2i mousePos);
    Tower* createTower(const std::string& type, float x, float y, int col, int lane);

    void renderMainMenu();
    void renderHowToPlay();
    void renderPlaying();
    void renderPaused();
    void renderConfirm();
    void renderGameOver();
    void renderWin();
};