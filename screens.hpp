#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// The title page. Click PLAY to go to the map.
class StartScreen {
public:
    void update(float dt) { time_ += dt; }
    void draw(sf::RenderTarget& target, const sf::Font* font) const;
    bool buttonHit(sf::Vector2f p) const;

private:
    float time_ = 0.f;
};

struct MapLocation {
    std::string name;
    sf::Vector2f pos;
    bool isShop = false; // the tackle shop is drawn as a building and opens the shop
};

// The map page. Every fishing spot currently leads to the same pond; one location is the shop.
class MapScreen {
public:
    MapScreen();

    void update(float dt, sf::Vector2f mouse);
    void draw(sf::RenderTarget& target, const sf::Font* font) const;

    int locationAt(sf::Vector2f p) const; // index of the location under p, or -1
    const MapLocation& location(int index) const { return locations_[static_cast<std::size_t>(index)]; }

private:
    std::vector<MapLocation> locations_;
    float time_ = 0.f;
    int hover_ = -1;
};