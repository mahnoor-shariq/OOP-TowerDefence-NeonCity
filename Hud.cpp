#include "HUD.h"
#include <cmath>
#include <string>

// ─────────────────────────────────────────
//  Constructor / Destructor
// ─────────────────────────────────────────
HUD::HUD()
    : heartSprite(nullptr), coinSprite(nullptr),
    selectedSlotIndex(-1)
{
}

HUD::~HUD()
{
    delete heartSprite;
    delete coinSprite;
}

// ─────────────────────────────────────────
//  Load font + icon textures
// ─────────────────────────────────────────
bool HUD::loadAssets()
{
    if (!font.openFromFile("assets/fonts/neon.ttf"))         return false;
    if (!texHeart.loadFromFile("assets/images/ui/heart.png")) return false;
    if (!texCoin.loadFromFile("assets/images/ui/coin.png"))   return false;

    heartSprite = new sf::Sprite(texHeart);
    coinSprite = new sf::Sprite(texCoin);

    // Scale icons to exactly 32x32 regardless of source image size
    float heartScale = 32.f / static_cast<float>(texHeart.getSize().y);
    float coinScale = 32.f / static_cast<float>(texCoin.getSize().y);
    heartSprite->setScale({ heartScale, heartScale });
    coinSprite->setScale({ coinScale, coinScale });
}

// ─────────────────────────────────────────
//  Build shop slots
// ─────────────────────────────────────────
bool HUD::loadShopIcons(const std::string& cannonPath,
    const std::string& sniperPath,
    const std::string& machinegunPath,
    const std::string& slowPath,
    const std::string& freezePath)
{
    // Parallel arrays instead of local struct vector (MSVC limitation)
    std::vector<std::string> types = { "CannonTower", "SniperTower", "MachineGunTower", "SlowTower", "PulseTower" };
    std::vector<std::string> names = { "Cannon", "Sniper", "Machine Gun", "Lag Tower", "Freeze Tower" };
    std::vector<int>         costs = { 150, 175, 100, 125, 200 };
    std::vector<std::string> paths = { cannonPath, sniperPath, machinegunPath, slowPath, freezePath };

    float startX = (WINDOW_W - (static_cast<float>(types.size()) * SLOT_W)) / 2.f;

    for (int i = 0; i < static_cast<int>(types.size()); ++i)
    {
        ShopSlot slot;
        slot.towerType = types[i];
        slot.name = names[i];
        slot.cost = costs[i];

        if (!slot.iconTexture.loadFromFile(paths[i]))
            return false;

        float slotX = startX + i * SLOT_W;
        slot.bounds = sf::FloatRect({ slotX, SHOP_Y }, { SLOT_W, SHOP_H });

        slots.push_back(std::move(slot));
    }
    return true;
}

// ─────────────────────────────────────────
//  Shop click
// ─────────────────────────────────────────
std::string HUD::handleShopClick(sf::Vector2i mousePos)
{
    sf::Vector2f mf = { static_cast<float>(mousePos.x),
                        static_cast<float>(mousePos.y) };

    for (int i = 0; i < static_cast<int>(slots.size()); ++i)
    {
        if (slots[i].bounds.contains(mf))
        {
            if (selectedSlotIndex == i)
            {
                selectedSlotIndex = -1;
                return "";
            }
            selectedSlotIndex = i;
            return slots[i].towerType;
        }
    }
    selectedSlotIndex = -1;
    return "";
}

void HUD::clearSelection()
{
    selectedSlotIndex = -1;
}

std::string HUD::getSelectedType() const
{
    if (selectedSlotIndex < 0) return "";
    return slots[selectedSlotIndex].towerType;
}

int HUD::getSelectedCost() const
{
    if (selectedSlotIndex < 0) return 0;
    return slots[selectedSlotIndex].cost;
}

// ─────────────────────────────────────────
//  Render top HUD bar
// ─────────────────────────────────────────
void HUD::renderTopBar(sf::RenderWindow& window,
    int wave, int maxWave,
    int GOLD, int lives,
    bool countingDown, float countdown) const
{
    // Background
    sf::RectangleShape bar({ WINDOW_W, HUD_H });
    bar.setFillColor(sf::Color(5, 10, 25, 230));
    bar.setPosition({ 0.f, 0.f });
    window.draw(bar);

    // Bottom glow line
    sf::RectangleShape glow({ WINDOW_W, 2.f });
    glow.setFillColor(sf::Color(0, 255, 200, 120));
    glow.setPosition({ 0.f, HUD_H - 2.f });
    window.draw(glow);

    // Wave counter — left
    sf::Text waveText(font, "WAVE  " + std::to_string(wave) +
        " / " + std::to_string(maxWave), 20);
    waveText.setFillColor(sf::Color(0, 255, 200));
    waveText.setPosition({ 20.f, 18.f });
    window.draw(waveText);

    // GOLD currency — centre
    if (coinSprite)
    {
        coinSprite->setPosition({ 600.f, 14.f });
        window.draw(*coinSprite);
    }
    sf::Text GOLDText(font, std::to_string(GOLD), 20);
    GOLDText.setFillColor(sf::Color(255, 210, 0));
    GOLDText.setPosition({ 638.f, 18.f });
    window.draw(GOLDText);

    // Lives — right
    if (heartSprite)
    {
        heartSprite->setPosition({ 1200.f, 14.f });
        window.draw(*heartSprite);
    }
    sf::Text livesText(font, std::to_string(lives), 20);
    livesText.setFillColor(sf::Color(255, 80, 80));
    livesText.setPosition({ 1238.f, 18.f });
    window.draw(livesText);

    // Countdown notice — top bar right area
    if (countingDown)
    {
        int secs = static_cast<int>(std::ceil(countdown));
        sf::Text cdText(font, "NEXT WAVE IN  " + std::to_string(secs), 18);
        cdText.setFillColor(sf::Color(255, 180, 0));
        cdText.setPosition({ 820.f, 20.f });
        window.draw(cdText);
    }
}

// ─────────────────────────────────────────
//  Render bottom shop bar
// ─────────────────────────────────────────
void HUD::renderShopBar(sf::RenderWindow& window, int GOLD) const
{
    // Background — fully opaque so lanes don't show through
    sf::RectangleShape bar({ WINDOW_W, SHOP_H });
    bar.setFillColor(sf::Color(5, 10, 25, 255));
    bar.setPosition({ 0.f, SHOP_Y });
    window.draw(bar);

    // Top glow line
    sf::RectangleShape glow({ WINDOW_W, 2.f });
    glow.setFillColor(sf::Color(0, 255, 200, 180));
    glow.setPosition({ 0.f, SHOP_Y });
    window.draw(glow);

    for (int i = 0; i < static_cast<int>(slots.size()); ++i)
    {
        const ShopSlot& slot = slots[i];
        bool affordable = (GOLD >= slot.cost);
        bool isSelected = (i == selectedSlotIndex);

        // Slot background box — fully opaque
        sf::RectangleShape bg({ SLOT_W - 4.f, SHOP_H - 4.f });
        bg.setPosition({ slot.bounds.position.x + 2.f, SHOP_Y + 2.f });
        bg.setFillColor(isSelected ? sf::Color(0, 60, 50, 255) :
            affordable ? sf::Color(10, 20, 35, 255) :
            sf::Color(15, 15, 15, 255));
        bg.setOutlineThickness(1.f);
        bg.setOutlineColor(isSelected ? sf::Color(0, 255, 200, 255) :
            affordable ? sf::Color(0, 255, 200, 80) :
            sf::Color(60, 60, 60, 80));
        window.draw(bg);

        // Tower icon — scaled to ICON_SIZE, centered in slot
        sf::Sprite icon(slot.iconTexture);
        float texW = static_cast<float>(slot.iconTexture.getSize().x);
        float texH = static_cast<float>(slot.iconTexture.getSize().y);
        float scaleX = ICON_SIZE / texW;
        float scaleY = ICON_SIZE / texH;
        icon.setScale({ scaleX, scaleY });

        // Centre icon horizontally and vertically in top portion of slot
        float iconX = slot.bounds.position.x + (SLOT_W - ICON_SIZE) / 2.f;
        float iconY = SHOP_Y + 6.f;
        icon.setPosition({ iconX, iconY });

        if (!affordable)
            icon.setColor(sf::Color(100, 100, 100, 180));
        window.draw(icon);

        // Tower name — centred below icon
        sf::Text nameText(font, slot.name, 11);
        nameText.setFillColor(affordable ? sf::Color(180, 230, 255)
            : sf::Color(90, 90, 90));
        float nameX = slot.bounds.position.x + (SLOT_W / 2.f) -
            (nameText.getLocalBounds().size.x / 2.f);
        nameText.setPosition({ nameX, SHOP_Y + 58.f });
        window.draw(nameText);

        // Cost — centred at bottom of slot
        sf::Text costText(font, std::to_string(slot.cost) + " GOLD", 13);
        costText.setFillColor(affordable ? sf::Color(255, 210, 0)
            : sf::Color(120, 120, 120));
        float costX = slot.bounds.position.x + (SLOT_W / 2.f) -
            (costText.getLocalBounds().size.x / 2.f);
        costText.setPosition({ costX, SHOP_Y + 76.f });
        window.draw(costText);
    }
}

// ─────────────────────────────────────────
//  Render big centered countdown
// ─────────────────────────────────────────
void HUD::renderCountdown(sf::RenderWindow& window,
    float countdown, int waveNumber) const
{
    int secs = static_cast<int>(std::ceil(countdown));

    sf::Text label(font, "WAVE " + std::to_string(waveNumber) + "  INCOMING", 24);
    label.setFillColor(sf::Color(0, 255, 200, 200));
    sf::FloatRect lb = label.getLocalBounds();
    label.setOrigin({ lb.position.x + lb.size.x / 2.f,
                      lb.position.y + lb.size.y / 2.f });
    label.setPosition({ WINDOW_W / 2.f, 310.f });
    window.draw(label);

    sf::Text bigNum(font, std::to_string(secs), 80);
    bigNum.setFillColor(sf::Color(255, 80, 200, 220));
    sf::FloatRect nb = bigNum.getLocalBounds();
    bigNum.setOrigin({ nb.position.x + nb.size.x / 2.f,
                       nb.position.y + nb.size.y / 2.f });
    bigNum.setPosition({ WINDOW_W / 2.f, 370.f });
    window.draw(bigNum);
}