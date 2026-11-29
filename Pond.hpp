#pragma once
#include <SFML/Graphics.hpp>
#include <random>
#include <vector>

class Pond {
public:
    Pond(sf::Vector2f centre, sf::Vector2f radii);

    void update(float dt);
    void draw(sf::RenderTarget& target) const;

    // Spawns an expanding ripple. strength scales its size (1 = splash, 0.4 = tiny nibble).
    void addRipple(sf::Vector2f pos, float strength = 1.f);

    bool contains(sf::Vector2f p) const;

    // Returns p if it is comfortably inside the water, otherwise the nearest point that is.
    sf::Vector2f clampInside(sf::Vector2f p, float maxFraction = 0.88f) const;

    // If p is on a free fish spot, claims it (so it no longer expires), returns its centre in
    // spotPos and returns true.
    bool claimSpotAt(sf::Vector2f p, sf::Vector2f& spotPos);

    // Removes any claimed fish spots (the fish was caught, escaped, or the line was reeled in).
    void removeClaimedSpots();

private:
    struct Ripple {
        sf::Vector2f pos;
        float age;
        float maxAge;
        float maxRadius;
    };

    struct Spot {
        sf::Vector2f pos;
        float age;
        float life;
        float phase;
        bool claimed;
    };

    float randomRange(float lo, float hi);
    void spawnSpot();
    void drawSpots(sf::RenderTarget& target) const;

    sf::Vector2f centre_;
    sf::Vector2f radii_;
    float time_ = 0.f;
    std::vector<Ripple> ripples_;
    std::vector<Spot> spots_;
    float spawnTimer_ = 0.8f;
    std::mt19937 rng_;
};
