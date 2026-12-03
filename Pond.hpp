#pragma once
#include <SFML/Graphics.hpp>
#include <random>
#include <vector>

/* The pond: an elliptical lake with a muddy bank, lily pads, shimmering water,
   ripples and "fish spots".

   A fish spot is a little pulsing ripple with a fish shadow under it. They pop up at
   random. Cast onto one to hook the fish underneath. Both the player (owner 0) and
   the rival (owner 1) can claim spots, so you compete for the same fish.
*/

enum class PondTheme {lilies, None, Sticks, Blossoms, Rocks };

class Pond {
public:
    Pond(sf::Vector2f centre, sf::Vector2f radii, PondTheme theme = PondTheme::lilies);

    void update(float dt); // runs every frame; dt = seconds since last frame
    void draw(sf::RenderTarget& target) const; // draws the pond (const = doesn't change the pond)

    // Spawns an expanding ripple. strength scales its size (1 = splash, 0.4 = tiny nibble).
    void addRipple(sf::Vector2f pos, float strength = 1.f);

    // Is point p inside the water?
    bool contains(sf::Vector2f p) const;

    // Returns p if it is comfortably inside the water, otherwise the nearest point that is.
    sf::Vector2f clampInside(sf::Vector2f p, float maxFraction = 0.88f) const;

    // If p is on a free fish spot, claims it for `owner` (0 = player, 1 = rival), so it no longer
    // expires and nobody else can cast onto it. Returns its centre in spotPos and returns true.
    bool claimSpotAt(sf::Vector2f p, sf::Vector2f& spotPos, int owner = 0);

    // Removes the fish spots claimed by `owner` (the fish was caught, escaped, or the line was reeled in).
    void removeClaimedSpots(int owner = 0);

    // Picks a random free, clearly visible fish spot (used by the rival). False if there is none.
    bool pickFreeSpot(sf::Vector2f& out);

    void drawOverlay(sf::RenderTarget& target) const; //fog / cherry tree, drawn above the water

private:

    void drawDecor(sf::RenderTarget& target) const; //lily pads, sticks, rocks, petals
    void drawFog(sf::RenderTarget& target) const;
    void drawCherryTree(sf::RenderTarget& target) const;


    // An expanding ring on the water surface.
    struct Ripple {
        sf::Vector2f pos;
        float age; // seconds since it appeared
        float maxAge; // when age reaches this, the ripple is deleted
        float maxRadius; // how big it grows

    };

    // A place where a fish is waiting to be cast to.
    struct Spot {
        sf::Vector2f pos;
        float age; // seconds since it appeared
        float life; // unclaimed spots disappear after this many seconds
        float phase; // random offset so spots don't all animate in sync
        bool claimed; // true once someone has cast onto it
        int owner = 0; // who claimed it (0 = player, 1 = rival)
    };

    float randomRange(float lo, float hi); // random float between lo and hi
    void spawnSpot(); // try to add a new fish spot
    void drawSpots(sf::RenderTarget& target) const;

    sf::Vector2f centre_; // middle of the pond (the trailing _ means "member variable")
    sf::Vector2f radii_; // half-width and half-height of the ellipse
    PondTheme theme_;
    float time_ = 0.f; // total time the pond has been alive, drives the animations
    std::vector<Ripple> ripples_;
    std::vector<Spot> spots_;
    float spawnTimer_ = 0.8f; // countdown until we try to add another spot
    std::mt19937 rng_; // random number generator
};