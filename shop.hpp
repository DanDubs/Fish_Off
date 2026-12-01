#pragma once
#include <SFML/Graphics.hpp>
#include <string>

#include "Player.hpp"

// The tackle shop: a hanging board of upgrades, a table of single-use boosters
// and a shopkeeper. Click an upgrade row or a table item to buy it.
class ShopScreen {
public:
    // Everything that can be hovered / bought. "None" means the mouse isn't over anything.
    enum class Item { None, Line, Rod, Bait, Beer, Cigarette };

    void enter(); // call when the player walks in
    void update(float dt, sf::Vector2f mouse);
    void click(sf::Vector2f p, Player& player); // tries to buy whatever is under p
    void draw(sf::RenderTarget& target, const sf::Font* font, const Player& player) const;

private:
    Item itemAt(sf::Vector2f p) const; // which item is at point p
    void say(const std::string& text); // make the shopkeeper say something
    std::string bubbleText() const; // what the speech bubble currently shows

    float time_ = 0.f; // animation clock
    Item hover_ = Item::None; // item under the mouse
    std::string message_; // the shopkeeper's last reaction
    float messageTimer_ = 0.f; // how long to keep showing message_
    float hopTimer_ = 0.f; // little hop the shopkeeper does after a sale
};