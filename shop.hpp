#pragma once
#include <SFML/Graphics.hpp>
#include <string>

#include "Player.hpp"

// The tackle shop: a hanging board of upgrades, a table of single-use boosters
// and a shopkeeper. Click an upgrade row or a table item to buy it.
class ShopScreen {
public:
    enum class Item { None, Line, Rod, Bait, Beer, Cigarette };

    void enter();                                   // call when the player walks in
    void update(float dt, sf::Vector2f mouse);
    void click(sf::Vector2f p, Player& player);     // tries to buy whatever is under p
    void draw(sf::RenderTarget& target, const sf::Font* font, const Player& player) const;

private:
    Item itemAt(sf::Vector2f p) const;
    void say(const std::string& text);
    std::string bubbleText() const;

    float time_ = 0.f;
    Item hover_ = Item::None;
    std::string message_;
    float messageTimer_ = 0.f;
    float hopTimer_ = 0.f; // little hop the shopkeeper does after a sale
};