#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// ─────────────────────────────────────────
//  ShopSlot
//  iconSprite built as pointer after
//  texture loads — avoids default-ctor issue
// ─────────────────────────────────────────
struct ShopSlot
{
    std::string     towerType;
    std::string     name;
    int             cost = 0;
    sf::Texture     iconTexture;
    sf::FloatRect   bounds;
    // No sprite stored here — texture moves when vector resizes,
    // which invalidates any sprite pointing to it.
    // Sprite is built on the fly in renderShopBar instead.

    ShopSlot() = default;
    ShopSlot(const ShopSlot&) = delete;
    ShopSlot& operator=(const ShopSlot&) = delete;
    ShopSlot(ShopSlot&&) = default;
    ShopSlot& operator=(ShopSlot&&) = default;
};

// ─────────────────────────────────────────
//  HUD
// ─────────────────────────────────────────
class HUD
{
private:
    sf::Font    font;

    sf::Texture texHeart;
    sf::Texture texCoin;

    // mutable: render functions are const but need to reposition sprites
    mutable sf::Sprite* heartSprite;
    mutable sf::Sprite* coinSprite;

    std::vector<ShopSlot> slots;
    int selectedSlotIndex;

    static constexpr float WINDOW_W = 1280.f;
    static constexpr float HUD_H = 60.f;
    static constexpr float SHOP_Y = 620.f;
    static constexpr float SHOP_H = 100.f;
    static constexpr float SLOT_W = 200.f;
    static constexpr float ICON_SIZE = 48.f;

public:
    HUD();
    ~HUD();

    HUD(const HUD&) = delete;
    HUD& operator=(const HUD&) = delete;

    bool loadAssets();

    bool loadShopIcons(const std::string& cannonPath,
        const std::string& sniperPath,
        const std::string& machinegunPath,
        const std::string& slowPath,
        const std::string& freezePath);

    // Returns selected tower type string, or "" if click was outside shop
    std::string handleShopClick(sf::Vector2i mousePos);
    void        clearSelection();

    void renderTopBar(sf::RenderWindow& window,
        int wave, int maxWave,
        int GOLD, int lives,
        bool countingDown, float countdown) const;

    void renderShopBar(sf::RenderWindow& window, int GOLD) const;

    // waveNumber passed in so label shows correct wave
    void renderCountdown(sf::RenderWindow& window,
        float countdown, int waveNumber) const;

    std::string getSelectedType() const;
    int         getSelectedCost() const;
    bool        hasSelection()    const { return selectedSlotIndex >= 0; }
};