#include "Shop.hpp"
#include "Util.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

using util::PI;
using Item = ShopScreen::Item;

namespace {

    // ---- Prices (coins). Edit these to rebalance the shop. ----
    const int kLineCost[kMaxUpgradeLevel] = { 40, 80, 140, 220, 320 };
    const int kRodCost[kMaxUpgradeLevel] = { 60, 120, 200, 300, 420 };
    const int kBaitCost[kMaxUpgradeLevel] = { 50, 100, 170, 260, 380 };
    const int kBeerCost = 15;
    const int kCigaretteCost = 20;

    // ---- Clickable areas ----
    const sf::FloatRect kLineRow(70.f, 118.f, 500.f, 70.f);
    const sf::FloatRect kRodRow(70.f, 198.f, 500.f, 70.f);
    const sf::FloatRect kBaitRow(70.f, 278.f, 500.f, 70.f);
    const sf::FloatRect kBeerSlot(90.f, 368.f, 160.f, 86.f);
    const sf::FloatRect kCigaretteSlot(350.f, 362.f, 150.f, 92.f);

    const float kKeeperX = 765.f;

    bool isUpgrade(Item item) {
        return item == Item::Line || item == Item::Rod || item == Item::Bait;
    }

    int levelOf(const Player& p, Item item) {
        switch (item) {
        case Item::Line: return p.lineLevel;
        case Item::Rod:  return p.rodLevel;
        case Item::Bait: return p.baitLevel;
        default:         return 0;
        }
    }

    int& levelRef(Player& p, Item item) {
        switch (item) {
        case Item::Rod:  return p.rodLevel;
        case Item::Bait: return p.baitLevel;
        default:         return p.lineLevel;
        }
    }

    int upgradeCost(Item item, int level) {
        const int i = std::min(std::max(level, 0), kMaxUpgradeLevel - 1);
        switch (item) {
        case Item::Line: return kLineCost[i];
        case Item::Rod:  return kRodCost[i];
        default:         return kBaitCost[i];
        }
    }

    const char* nameOf(Item item) {
        switch (item) {
        case Item::Line:      return "Stronger Line";
        case Item::Rod:       return "Better Rod";
        case Item::Bait:      return "Better Bait";
        case Item::Beer:      return "Beer";
        case Item::Cigarette: return "Cigarette";
        default:              return "";
        }
    }

    const char* descriptionOf(Item item) {
        switch (item) {
        case Item::Line:      return "Stronger line: fish pull the meter back slower, so they escape less.";
        case Item::Rod:       return "Better rod: you reel faster and the fish's runs are shorter.";
        case Item::Bait:      return "Better bait: bigger, more valuable fish take the hook.";
        case Item::Beer:      return "Beer: reel much faster on your next catch. Press 1 while fishing.";
        case Item::Cigarette: return "Cigarette: the fish escapes slower and the circle is bigger on your next catch. Press 2 while fishing.";
        default:              return "";
        }
    }

    const char* thanksFor(Item item) {
        switch (item) {
        case Item::Line:      return "Stronger line! Nothing's getting away now.";
        case Item::Rod:       return "A fine rod. Reel 'em in!";
        case Item::Bait:      return "Fresh bait! The big ones will come.";
        case Item::Beer:      return "Cheers! Press 1 while fishing to use it.";
        case Item::Cigarette: return "Steady hands. Press 2 while fishing to use it.";
        default:              return "";
        }
    }

    // Breaks text onto several lines for the speech bubble.
    std::string wrapText(const std::string& text, std::size_t width) {
        std::istringstream words(text);
        std::string word;
        std::string out;
        std::size_t lineLen = 0;
        while (words >> word) {
            if (lineLen > 0 && lineLen + 1 + word.size() > width) {
                out += '\n';
                lineLen = 0;
            }
            else if (lineLen > 0) {
                out += ' ';
                ++lineLen;
            }
            out += word;
            lineLen += word.size();
        }
        return out;
    }

    int countLines(const std::string& s) {
        return 1 + static_cast<int>(std::count(s.begin(), s.end(), '\n'));
    }

    void drawRect(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color fill,
        sf::Color outline = sf::Color::Transparent, float thickness = 0.f) {
        sf::RectangleShape r(sf::Vector2f(w, h));
        r.setPosition(x, y);
        r.setFillColor(fill);
        if (thickness > 0.f) {
            r.setOutlineColor(outline);
            r.setOutlineThickness(thickness);
        }
        t.draw(r);
    }

    void drawDisc(sf::RenderTarget& t, sf::Vector2f c, float radius, sf::Color fill,
        sf::Color outline = sf::Color::Transparent, float thickness = 0.f) {
        sf::CircleShape d(radius);
        d.setOrigin(radius, radius);
        d.setPosition(c);
        d.setFillColor(fill);
        if (thickness > 0.f) {
            d.setOutlineColor(outline);
            d.setOutlineThickness(thickness);
        }
        t.draw(d);
    }

    // Text helper. Does nothing when no font could be loaded.
    void drawTextAt(sf::RenderTarget& target, const sf::Font* font, const std::string& str, float x, float y,
        unsigned size, sf::Color fill = sf::Color::White,
        sf::Color outline = sf::Color(0, 0, 0, 0), bool centred = false) {
        if (!font) return;
        sf::Text text(str, *font, size);
        text.setFillColor(fill);
        if (outline.a > 0) {
            text.setOutlineColor(outline);
            text.setOutlineThickness(2.f);
        }
        float px = x;
        if (centred) {
            const sf::FloatRect b = text.getLocalBounds();
            px = std::floor(x - b.width * 0.5f - b.left);
        }
        text.setPosition(px, y);
        target.draw(text);
    }

    void drawBottle(sf::RenderTarget& t, float x) {
        drawRect(t, x, 402.f, 30.f, 48.f, sf::Color(125, 70, 20), sf::Color(60, 30, 10), 2.f);
        drawRect(t, x + 10.f, 380.f, 10.f, 24.f, sf::Color(125, 70, 20), sf::Color(60, 30, 10), 2.f);
        drawRect(t, x + 8.f, 375.f, 14.f, 6.f, sf::Color(230, 200, 60));
        drawRect(t, x + 4.f, 416.f, 22.f, 16.f, sf::Color(235, 225, 190));
    }

    void drawCigarettePack(sf::RenderTarget& t, float x) {
        for (int i = 0; i < 3; ++i) { // sticks poking out of the top
            const float h = 22.f + static_cast<float>(i % 2) * 6.f;
            const float sx = x + 8.f + static_cast<float>(i) * 16.f;
            drawRect(t, sx, 396.f - h, 8.f, h, sf::Color(245, 245, 240), sf::Color(150, 150, 140), 1.f);
            drawRect(t, sx, 396.f - h, 8.f, 5.f, sf::Color(230, 120, 40));
        }
        drawRect(t, x, 396.f, 60.f, 54.f, sf::Color(200, 40, 40), sf::Color(90, 15, 15), 2.f);
        drawRect(t, x, 396.f, 60.f, 16.f, sf::Color(240, 240, 240));
        drawDisc(t, sf::Vector2f(x + 30.f, 432.f), 8.f, sf::Color(240, 200, 60));
        // one loose cigarette lying on the table
        drawRect(t, x + 76.f, 443.f, 44.f, 7.f, sf::Color(245, 245, 240), sf::Color(150, 150, 140), 1.f);
        drawRect(t, x + 76.f, 443.f, 8.f, 7.f, sf::Color(230, 120, 40));
    }

} // namespace

// ------------------------------------------------------------------ ShopScreen

void ShopScreen::enter() {
    message_.clear();
    messageTimer_ = 0.f;
    hopTimer_ = 0.f;
    hover_ = Item::None;
}

void ShopScreen::say(const std::string& text) {
    message_ = text;
    messageTimer_ = 3.5f;
}

Item ShopScreen::itemAt(sf::Vector2f p) const {
    if (kLineRow.contains(p)) return Item::Line;
    if (kRodRow.contains(p)) return Item::Rod;
    if (kBaitRow.contains(p)) return Item::Bait;
    if (kBeerSlot.contains(p)) return Item::Beer;
    if (kCigaretteSlot.contains(p)) return Item::Cigarette;
    return Item::None;
}

void ShopScreen::update(float dt, sf::Vector2f mouse) {
    time_ += dt;
    if (messageTimer_ > 0.f) messageTimer_ -= dt;
    if (hopTimer_ > 0.f) hopTimer_ = std::max(0.f, hopTimer_ - dt);
    hover_ = itemAt(mouse);
}

void ShopScreen::click(sf::Vector2f p, Player& player) {
    const Item item = itemAt(p);
    if (item == Item::None) return;

    if (isUpgrade(item)) {
        int& level = levelRef(player, item);
        if (level >= kMaxUpgradeLevel) {
            say("That one's already maxed out!");
            return;
        }
        const int cost = upgradeCost(item, level);
        if (player.coins < cost) {
            say("Come back when you've got more coins.");
            return;
        }
        player.coins -= cost;
        ++level;
        say(thanksFor(item));
        hopTimer_ = 0.45f;
    }
    else {
        const int cost = item == Item::Beer ? kBeerCost : kCigaretteCost;
        if (player.coins < cost) {
            say("Come back when you've got more coins.");
            return;
        }
        player.coins -= cost;
        if (item == Item::Beer) ++player.beer; else ++player.cigarettes;
        say(thanksFor(item));
        hopTimer_ = 0.45f;
    }
}

std::string ShopScreen::bubbleText() const {
    if (messageTimer_ > 0.f) return message_;
    if (hover_ != Item::None) return descriptionOf(hover_);
    return "Welcome, friend! Take a look around.";
}

void ShopScreen::draw(sf::RenderTarget& target, const sf::Font* font, const Player& player) const {
    // ---- Wall and floor ----
    drawRect(target, 0.f, 0.f, 900.f, 650.f, sf::Color(150, 112, 72));
    for (int x = 0; x <= 900; x += 60) {
        drawRect(target, static_cast<float>(x), 0.f, 2.f, 600.f, sf::Color(122, 88, 55));
    }
    drawRect(target, 0.f, 600.f, 900.f, 50.f, sf::Color(95, 68, 42));

    // ---- Hanging board ----
    const sf::Color rope(200, 170, 115);
    util::drawThickLine(target, sf::Vector2f(130.f, 0.f), sf::Vector2f(130.f, 62.f), 4.f, rope);
    util::drawThickLine(target, sf::Vector2f(510.f, 0.f), sf::Vector2f(510.f, 62.f), 4.f, rope);
    drawRect(target, 50.f, 56.f, 540.f, 320.f, sf::Color(170, 125, 75), sf::Color(80, 50, 25), 6.f);
    drawDisc(target, sf::Vector2f(66.f, 72.f), 4.f, sf::Color(70, 70, 75));
    drawDisc(target, sf::Vector2f(574.f, 72.f), 4.f, sf::Color(70, 70, 75));
    drawDisc(target, sf::Vector2f(66.f, 360.f), 4.f, sf::Color(70, 70, 75));
    drawDisc(target, sf::Vector2f(574.f, 360.f), 4.f, sf::Color(70, 70, 75));
    drawTextAt(target, font, "UPGRADES", 320.f, 64.f, 28, sf::Color(255, 240, 200), sf::Color(60, 35, 15), true);

    struct Row {
        Item item;
        sf::FloatRect rect;
        const char* blurb;
    };
    const Row rows[] = {
        { Item::Line, kLineRow, "Fish pull the meter back slower" },
        { Item::Rod, kRodRow, "Reel faster, shorter fish runs" },
        { Item::Bait, kBaitRow, "Bigger, more valuable fish" },
    };
    for (const Row& row : rows) {
        const bool hovered = hover_ == row.item;
        drawRect(target, row.rect.left, row.rect.top, row.rect.width, row.rect.height,
            hovered ? sf::Color(95, 72, 50, 235) : sf::Color(55, 42, 32, 225),
            hovered ? sf::Color(255, 230, 120) : sf::Color(30, 22, 16), 3.f);
        drawTextAt(target, font, nameOf(row.item), row.rect.left + 14.f, row.rect.top + 6.f, 24,
            sf::Color(255, 240, 200));
        drawTextAt(target, font, row.blurb, row.rect.left + 14.f, row.rect.top + 40.f, 15,
            sf::Color(215, 200, 165));

        const int level = levelOf(player, row.item);
        for (int i = 0; i < kMaxUpgradeLevel; ++i) {
            drawDisc(target, sf::Vector2f(row.rect.left + 340.f + static_cast<float>(i) * 26.f, row.rect.top + 20.f),
                8.f, i < level ? sf::Color(250, 200, 60) : sf::Color(25, 20, 16),
                sf::Color(120, 95, 40), 2.f);
        }
        if (level >= kMaxUpgradeLevel) {
            drawTextAt(target, font, "MAXED", row.rect.left + 336.f, row.rect.top + 38.f, 17,
                sf::Color(250, 200, 60));
        }
        else {
            const int cost = upgradeCost(row.item, level);
            drawTextAt(target, font, "Cost: " + std::to_string(cost) + " coins", row.rect.left + 336.f,
                row.rect.top + 38.f, 17,
                player.coins >= cost ? sf::Color(140, 230, 140) : sf::Color(235, 110, 110));
        }
    }

    // ---- Table with beer and cigarettes ----
    drawRect(target, 50.f, 538.f, 22.f, 62.f, sf::Color(95, 65, 35), sf::Color(55, 35, 15), 2.f); // legs
    drawRect(target, 568.f, 538.f, 22.f, 62.f, sf::Color(95, 65, 35), sf::Color(55, 35, 15), 2.f);
    drawRect(target, 40.f, 474.f, 560.f, 64.f, sf::Color(125, 88, 50), sf::Color(60, 40, 20), 3.f);  // apron
    drawRect(target, 30.f, 450.f, 580.f, 24.f, sf::Color(160, 115, 65), sf::Color(60, 40, 20), 3.f); // top

    if (hover_ == Item::Beer) {
        drawRect(target, kBeerSlot.left, kBeerSlot.top, kBeerSlot.width, kBeerSlot.height, sf::Color(255, 255, 255, 45));
    }
    if (hover_ == Item::Cigarette) {
        drawRect(target, kCigaretteSlot.left, kCigaretteSlot.top, kCigaretteSlot.width, kCigaretteSlot.height,
            sf::Color(255, 255, 255, 45));
    }
    for (int i = 0; i < 3; ++i) drawBottle(target, 110.f + static_cast<float>(i) * 44.f);
    drawCigarettePack(target, 372.f);

    drawTextAt(target, font, "Beer  -  " + std::to_string(kBeerCost) + " coins", 170.f, 480.f, 18,
        player.coins >= kBeerCost ? sf::Color(250, 235, 200) : sf::Color(235, 130, 130),
        sf::Color(40, 25, 10), true);
    drawTextAt(target, font, "You have " + std::to_string(player.beer), 170.f, 504.f, 15,
        sf::Color(235, 220, 185), sf::Color(40, 25, 10), true);
    drawTextAt(target, font, "Cigarette  -  " + std::to_string(kCigaretteCost) + " coins", 430.f, 480.f, 18,
        player.coins >= kCigaretteCost ? sf::Color(250, 235, 200) : sf::Color(235, 130, 130),
        sf::Color(40, 25, 10), true);
    drawTextAt(target, font, "You have " + std::to_string(player.cigarettes), 430.f, 504.f, 15,
        sf::Color(235, 220, 185), sf::Color(40, 25, 10), true);

    // ---- Shopkeeper (behind the counter) ----
    const float cx = kKeeperX;
    const float dy = hopTimer_ > 0.f ? -12.f * std::sin((1.f - hopTimer_ / 0.45f) * PI) : 0.f;

    sf::ConvexShape torso(4);
    torso.setPoint(0, sf::Vector2f(cx - 46.f, 456.f + dy));
    torso.setPoint(1, sf::Vector2f(cx + 46.f, 456.f + dy));
    torso.setPoint(2, sf::Vector2f(cx + 36.f, 392.f + dy));
    torso.setPoint(3, sf::Vector2f(cx - 36.f, 392.f + dy));
    torso.setFillColor(sf::Color(70, 120, 90));
    torso.setOutlineColor(sf::Color(30, 60, 40));
    torso.setOutlineThickness(2.f);
    target.draw(torso);
    drawRect(target, cx - 26.f, 404.f + dy, 52.f, 52.f, sf::Color(235, 230, 215), sf::Color(170, 160, 140), 2.f); // apron

    // arms: one resting, one waving
    util::drawThickLine(target, sf::Vector2f(cx - 38.f, 404.f + dy), sf::Vector2f(cx - 52.f, 450.f + dy), 12.f,
        sf::Color(70, 120, 90));
    const sf::Vector2f shoulder(cx + 38.f, 404.f + dy);
    const sf::Vector2f hand(cx + 66.f, 378.f + dy + 8.f * std::sin(time_ * 6.f));
    util::drawThickLine(target, shoulder, hand, 12.f, sf::Color(70, 120, 90));
    drawDisc(target, hand, 7.f, sf::Color(240, 200, 160), sf::Color(150, 110, 80), 1.f);

    // head
    drawDisc(target, sf::Vector2f(cx, 362.f + dy), 30.f, sf::Color(240, 200, 160), sf::Color(150, 110, 80), 2.f);
    drawDisc(target, sf::Vector2f(cx, 369.f + dy), 4.f, sf::Color(225, 170, 130));
    const bool blink = std::fmod(time_, 4.f) > 3.85f;
    for (int side = -1; side <= 1; side += 2) {
        const sf::Vector2f eye(cx + static_cast<float>(side) * 11.f, 360.f + dy);
        if (blink) drawRect(target, eye.x - 4.f, eye.y, 8.f, 2.f, sf::Color::Black);
        else drawDisc(target, eye, 3.f, sf::Color::Black);
    }
    sf::ConvexShape moustache = util::makeEllipse(sf::Vector2f(cx, 378.f + dy), sf::Vector2f(17.f, 5.f), 20);
    moustache.setFillColor(sf::Color(110, 90, 70));
    target.draw(moustache);

    // flat cap
    sf::ConvexShape dome = util::makeEllipse(sf::Vector2f(cx, 336.f + dy), sf::Vector2f(30.f, 18.f), 28);
    dome.setFillColor(sf::Color(60, 90, 140));
    dome.setOutlineColor(sf::Color(30, 45, 80));
    dome.setOutlineThickness(2.f);
    target.draw(dome);
    drawRect(target, cx - 36.f, 336.f + dy, 72.f, 8.f, sf::Color(40, 60, 100), sf::Color(25, 35, 65), 2.f);

    // ---- Counter ----
    drawRect(target, 630.f, 462.f, 270.f, 188.f, sf::Color(140, 100, 55), sf::Color(80, 55, 25), 3.f);
    drawRect(target, 620.f, 446.f, 290.f, 20.f, sf::Color(175, 130, 75), sf::Color(80, 55, 25), 3.f);

    // ---- Speech bubble ----
    if (font) {
        const std::string text = wrapText(bubbleText(), 24);
        const float h = static_cast<float>(countLines(text)) * 20.f + 18.f;
        const float bottom = 300.f;
        const float left = cx - 120.f;
        sf::ConvexShape tail(3);
        tail.setPoint(0, sf::Vector2f(cx - 20.f, bottom - 2.f));
        tail.setPoint(1, sf::Vector2f(cx + 8.f, bottom - 2.f));
        tail.setPoint(2, sf::Vector2f(cx - 8.f, bottom + 16.f));
        tail.setFillColor(sf::Color(255, 250, 235));
        tail.setOutlineColor(sf::Color(80, 60, 40));
        tail.setOutlineThickness(2.f);
        target.draw(tail);
        drawRect(target, left, bottom - h, 240.f, h, sf::Color(255, 250, 235), sf::Color(80, 60, 40), 3.f);
        drawRect(target, cx - 18.f, bottom - 4.f, 24.f, 6.f, sf::Color(255, 250, 235)); // hides the seam
        drawTextAt(target, font, text, left + 12.f, bottom - h + 8.f, 16, sf::Color(50, 35, 20));
    }

    // ---- Coins and hint ----
    drawDisc(target, sf::Vector2f(722.f, 30.f), 11.f, sf::Color(250, 200, 60), sf::Color(150, 110, 20), 2.f);
    drawTextAt(target, font, "Coins: " + std::to_string(player.coins), 745.f, 14.f, 24,
        sf::Color(255, 225, 90), sf::Color(50, 30, 5));
    drawTextAt(target, font, "Esc: back to map", cx, 616.f, 14, sf::Color::White, sf::Color(0, 0, 0, 200), true);
}