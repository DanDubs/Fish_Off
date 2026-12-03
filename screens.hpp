#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "Pond.hpp"

// The title page. Click the button to go to the map.
class StartScreen {
public:
    void update(float dt) { time_ += dt; } // advances the animation clock
    void draw(sf::RenderTarget& target, const sf::Font* font) const;
    bool buttonHit(sf::Vector2f p) const; 

private:
    float time_ = 0.f;
};

// One place on the map.
struct MapLocation {
    std::string name;
    sf::Vector2f pos;
    bool isShop = false;

    //pond settings for this location (shop ignored)
    sf::Vector2f pondCentre = sf::Vector2f(450.f, 255.f);
    sf::Vector2f pondRadii = sf::Vector2f(340.f, 185.f); //half width, half height
    sf::Color grass = sf::Color(96, 150, 80); //Background colour
    PondTheme theme = PondTheme::lilies;
};

// The map page. Every fishing spot currently leads to the same pond; one location is the shop.
class MapScreen {
public:
    MapScreen();

    void update(float dt, sf::Vector2f mouse); 
    void draw(sf::RenderTarget& target, const sf::Font* font) const;

    int locationAt(sf::Vector2f p) const;//index of the location under p, or -1 if none
    const MapLocation& location(int index) const { return locations_[static_cast<std::size_t>(index)]; }

private:
    std::vector<MapLocation> locations_;
    float time_ = 0.f;
    int hover_ = -1; //index of the pin under the mouse, -1 = none
};