#pragma once
#include <SFML/Graphics.hpp>
#include <random>
#include <string>
#include <vector>

#include "Fish.hpp"
#include "Player.hpp"

class Pond;

// The fishing rod, line, bobber, reel and the little state machine that drives them.
//
//   Idle     -> click a ripple (fish spot) -> Casting -> lands on it -> Spinning
//   Idle     -> click open water           -> Casting -> lands       -> Floating (nothing there)
//   Floating -> click                      -> Reeling (empty line comes back in)
//   Spinning -> hold the reel and circle the mouse round it to fill the meter.
//               At random points the fish runs -> Fighting
//   Fighting -> keep the fish inside the circle with A / D for a few seconds -> back to Spinning
//   Meter full -> caught, meter empty -> escaped -> Reeling -> Idle
//
// Right click while the line is out gives up and reels it in.
class Rod {
public:
    enum class State { Idle, Casting, Floating, Spinning, Fighting, Reeling };

    explicit Rod(sf::Vector2f base);

    void aimAt(sf::Vector2f target);                    // point the rod towards the mouse
    void setMouse(sf::Vector2f mouse) { mouse_ = mouse; }
    void setSteer(float steer) { steer_ = steer; }      // -1 = A (left), +1 = D (right), 0 = none

    void mousePressed(Pond& pond, sf::Vector2f mouse);  // left click
    void mouseReleased();                               // left button let go
    void cancel(Pond& pond);                            // right click: give up and reel in

    void reset();                                       // drop whatever is happening, back to Idle
    void update(float dt, Pond& pond);
    void draw(sf::RenderTarget& target) const;

    State state() const { return state_; }
    int catches() const { return catches_; }
    int escapes() const { return escapes_; }
    int coins() const { return player_ ? player_->coins : 0; }

    void setPlayer(Player* player) { player_ = player; } // shared inventory / upgrades
    bool useBeer();                                      // consume one beer for the next catch
    bool useCigarette();                                 // consume one cigarette for the next catch
    bool beerActive() const { return beerActive_; }
    bool cigaretteActive() const { return cigActive_; }
    std::string hint() const;                           // what the player should do right now

private:
    sf::Vector2f rodPoint(float t) const;               // point along the (bent) rod, t in [0,1]
    sf::Vector2f tip() const { return rodPoint(1.f); }
    sf::Vector2f bobberDrawPos() const;
    void rollFish();
    float reelPower() const;     // how much meter each turn of the reel gives (upgrades + beer)
    float escapeFactor() const;  // 1 = normal, lower = the fish escapes more slowly
    void drawMeter(sf::RenderTarget& target) const;

    void startFight();
    void finishFight(bool caught, Pond& pond);

    void drawRod(sf::RenderTarget& target) const;
    void drawLine(sf::RenderTarget& target) const;
    void drawBobber(sf::RenderTarget& target) const;
    void drawFish(sf::RenderTarget& target) const;
    void drawReelUI(sf::RenderTarget& target) const;
    void drawFightUI(sf::RenderTarget& target) const;

    float randomRange(float lo, float hi);

    // Rod geometry
    sf::Vector2f base_;
    sf::Vector2f dir_{ 0.f, -1.f };
    float length_ = 150.f;
    float bend_ = 0.f;

    // General state
    State state_ = State::Idle;
    float time_ = 0.f;
    sf::Vector2f mouse_;
    float steer_ = 0.f;

    // Bobber / casting
    sf::Vector2f bobber_;
    sf::Vector2f castStart_;
    sf::Vector2f castTarget_;
    float castT_ = 0.f;
    float castDuration_ = 0.6f;
    bool hookedSpot_ = false;      // did this cast land on a fish spot?

    // Reel spinning
    float handleAngle_ = 0.f;      // where the reel handle is drawn
    float prevAngle_ = 0.f;
    bool hasPrevAngle_ = false;
    bool draggingReel_ = false;

    // Fish fight (positions are along the on-screen track, in pixels)
    float zoneX_ = 0.f;
    float fishX_ = 0.f;
    float fishVel_ = 0.f;
    float fishTargetVel_ = 0.f;
    float wanderTimer_ = 0.f;
    float fightTime_ = 0.f;
    float fightDuration_ = 3.5f;
    float zoneRadius_ = 22.f;

    // The one meter: filled by winding the reel, drained by the fish pulling away.
    float meter_ = 0.f;
    std::vector<float> marks_;     // meter levels where the fish makes a run (random each fish)
    std::size_t nextMark_ = 0;
    Fish fish_;

    Player* player_ = nullptr;
    bool beerActive_ = false;   // lasts until the current / next catch is decided
    bool cigActive_ = false;
    float splashTimer_ = 0.f;

    // Results
    bool reelHasFish_ = false;
    int catches_ = 0;
    int escapes_ = 0;
    float resultTimer_ = 0.f;
    std::string resultText_;

    std::mt19937 rng_;
};