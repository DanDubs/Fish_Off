#pragma once
#include <SFML/Graphics.hpp>
#include <random>
#include <string>
#include <vector>

#include "Fish.hpp"
#include "Player.hpp"

class Pond;

// The player's fishing rod, line, bobber, reel, and the state machine that drives them.
//
// A "state machine" just means the rod is always in exactly ONE of the states below,
// and different things happen depending on which one. How you move between them:
//
// Idle -> click a ripple -> Casting -> lands on it -> Spinning
// Idle -> click open water -> Casting -> lands -> Floating 
// Floating -> click -> Reeling
// Spinning -> hold the reel and circle the mouse round it to fill the meter.
//             At random points the fish runs -> Fighting
// Fighting -> keep the fish inside the circle with A / D for a few seconds -> back to Spinning
// Meter full -> caught, meter empty -> escaped -> Reeling -> Idle
//
// Right click while the line is out gives up and reels it in.
class Rod {
public:
    enum class State { Idle, Casting, Floating, Spinning, Fighting, Reeling };

    explicit Rod(sf::Vector2f base); // base = where the rod is held (on the dock)

    // Input
    void aimAt(sf::Vector2f target); // point the rod towards the mouse
    void setMouse(sf::Vector2f mouse) { mouse_ = mouse; }
    void setSteer(float steer) { steer_ = steer; } // -1 = A (left), +1 = D (right), 0 = none

    void mousePressed(Pond& pond, sf::Vector2f mouse); // left click
    void mouseReleased(); // left button let go
    void cancel(Pond& pond); // right click: give up and reel in

    //Every frame
    void reset(); // drop whatever is happening, back to Idle
    void update(float dt, Pond& pond);
    void draw(sf::RenderTarget& target) const;

    //Information other code can read
    State state() const { return state_; }
    int catches() const { return catches_; }
    int escapes() const { return escapes_; }
    int coins() const { return player_ ? player_->coins : 0; }

    void setPlayer(Player* player) { player_ = player; } // shared inventory / upgrades
    bool useBeer(); // consume one beer for the next catch
    bool useCigarette(); // consume one cigarette for the next catch
    bool beerActive() const { return beerActive_; }
    bool cigaretteActive() const { return cigActive_; }
    std::string hint() const; // what the player should do right now

private:
    //Geometry / helpers 
    sf::Vector2f rodPoint(float t) const; // point along the (bent) rod, t from 0 (handle) to 1 (tip)
    sf::Vector2f tip() const { return rodPoint(1.f); }
    sf::Vector2f bobberDrawPos() const; // bobber position including bobbing animation
    void rollFish(); // make a new random fish when a cast lands on a spot
    float reelPower() const; // how much meter each turn of the reel gives (upgrades + beer)
    float escapeFactor() const; // 1 = normal, lower = the fish escapes more slowly
    void drawMeter(sf::RenderTarget& target) const;

    void startFight(); // fish makes a run -> Fighting state
    void finishFight(bool caught, Pond& pond); // catch or escape -> Reeling state

    //Drawing pieces
    void drawRod(sf::RenderTarget& target) const;
    void drawLine(sf::RenderTarget& target) const;
    void drawBobber(sf::RenderTarget& target) const;
    void drawFish(sf::RenderTarget& target) const;
    void drawReelUI(sf::RenderTarget& target) const;
    void drawFightUI(sf::RenderTarget& target) const;

    float randomRange(float lo, float hi);

    // Rod geometry 
    sf::Vector2f base_; // handle position
    sf::Vector2f dir_{ 0.f, -1.f }; // direction the rod points
    float length_ = 150.f;
    float bend_ = 0.f; // how much the rod is curved

    //General state 
    State state_ = State::Idle;
    float time_ = 0.f; // total time, drives wobble animations
    sf::Vector2f mouse_;
    float steer_ = 0.f;

    // Bobber / casting
    sf::Vector2f bobber_; // where the bobber really is
    sf::Vector2f castStart_; // where the cast began (rod tip)
    sf::Vector2f castTarget_; // where it will land
    float castT_ = 0.f; // cast progress 0..1
    float castDuration_ = 0.6f; // seconds the cast takes
    bool hookedSpot_ = false; // did this cast land on a fish spot?

    // Reel spinning 
    float handleAngle_ = 0.f; // where the reel handle is drawn
    float prevAngle_ = 0.f; // mouse angle last frame (to measure how far it turned)
    bool hasPrevAngle_ = false;
    bool draggingReel_ = false; // is the left button held on the reel?

    //Fish fight
    float zoneX_ = 0.f; // the circle you move with A / D
    float fishX_ = 0.f; // the fish on the track
    float fishVel_ = 0.f; // fish's current speed
    float fishTargetVel_ = 0.f; // speed the fish is accelerating towards
    float wanderTimer_ = 0.f; // countdown until the fish picks a new direction
    float fightTime_ = 0.f;
    float fightDuration_ = 3.5f;
    float zoneRadius_ = 22.f;

    //The one meter: filled by winding the reel, drained by the fish pulling away
    float meter_ = 0.f;
    std::vector<float> marks_; // meter levels where the fish makes a run (random each fish)
    std::size_t nextMark_ = 0; // index of the next run we haven't done yet
    Fish fish_;

    Player* player_ = nullptr; // pointer to the shared Player (nullptr until setPlayer)
    bool beerActive_ = false; // lasts until the current / next catch is decided
    bool cigActive_ = false;
    float splashTimer_ = 0.f; // countdown to the next small splash ripple

    //Results
    bool reelHasFish_ = false; // are we reeling in with a fish on the hook?
    int catches_ = 0;
    int escapes_ = 0;
    float resultTimer_ = 0.f; // how long to keep showing "Caught a ..." text
    std::string resultText_;

    std::mt19937 rng_;
};