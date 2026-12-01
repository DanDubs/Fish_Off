#pragma once
#include <SFML/Graphics.hpp>
#include <random>
#include <string>
#include <vector>

#include "Fish.hpp"

class Pond;

/* A computer-controlled fisherman on the far north-west bank.

   He plays by the same rules as you, but with no mouse or keyboard. He has his own
   state machine

   Idle -> picks a free fish ripple (sometimes misjudges it) -> Casting
   Casting -> lands on the ripple -> Hooked, or on empty water -> Waiting
   Waiting -> nothing there, reels the line back in
   Hooked -> winds the reel to fill a meter, takes breaks, and when the fish runs he has to
             "stay in the circle". Big fish are harder, and he can lose them just like you.
   Reeling -> brings the line (and maybe a fish) back -> Idle
*/
class Rival {
public:
    enum class State { Idle, Casting, Waiting, Hooked, Reeling };

    explicit Rival(sf::Vector2f base); // base = where his rod hand is

    void reset(); // back to Idle (score is kept)
    void update(float dt, Pond& pond);
    void draw(sf::RenderTarget& target, const sf::Font* font) const;

    int catches() const { return catches_; }
    int escapes() const { return escapes_; }
    int coins() const { return coins_; }

private:
    //Geometry / helpers
    sf::Vector2f rodPoint(float t) const;
    sf::Vector2f tip() const { return rodPoint(1.f); }
    sf::Vector2f bobberDrawPos() const;

    //Behaviour steps
    void startCast(Pond& pond); // choose a ripple and throw
    void startFish(); // a fish bit: set up the fight
    void startRun(); // the fish starts a run
    void finish(bool caught, Pond& pond); // caught or lost the fish
    void say(const std::string& text); // show a speech bubble
    float randomRange(float lo, float hi);

    //Drawing pieces
    void drawFigure(sf::RenderTarget& target) const;
    void drawRod(sf::RenderTarget& target) const;
    void drawLine(sf::RenderTarget& target) const;
    void drawBobber(sf::RenderTarget& target) const;
    void drawFish(sf::RenderTarget& target) const;
    void drawEmote(sf::RenderTarget& target, const sf::Font* font) const;

    //Rod geometry
    sf::Vector2f base_;
    sf::Vector2f dir_{ 1.f, 0.f }; // direction the rod points
    float bend_ = 0.f;

    State state_ = State::Idle;
    float time_ = 0.f;

    // Casting
    sf::Vector2f bobber_;
    sf::Vector2f castStart_;
    sf::Vector2f castTarget_;
    float castT_ = 0.f;
    float castDuration_ = 0.6f;
    bool hookedSpot_ = false; // did the cast land on a fish spot?

    //Timers 
    float thinkTimer_ = 2.f; // pause between casts
    float waitTimer_ = 0.f; // waiting on empty water

    // The fight (mirrors the player's meter, but the "skill" is simulated with dice rolls)
    Fish fish_;
    float meter_ = 0.f;
    std::vector<float> marks_; // meter levels where the fish runs
    std::size_t nextMark_ = 0;
    bool inRun_ = false; // currently in the "stay in the circle" part?
    float runTime_ = 0.f;
    float runDuration_ = 3.5f;
    float reactTimer_ = 0.f; // countdown until he "reacts" again during a run
    bool inCircle_ = true; // is the fish currently inside his circle?
    float holdChance_ = 0.6f; // how likely he is to be inside the circle at any moment
    float windRate_ = 0.25f; // meter per second while winding
    float stallTimer_ = 0.f; // time until his next distraction
    float stallLeft_ = 0.f; // how long the current distraction lasts
    float handleAngle_ = 0.f; // reel handle angle (just for the drawing)
    float splashTimer_ = 0.f;
    float skill_ = 0.8f; // 0..1, raise it for a tougher rival

    // Results 
    bool reelHasFish_ = false;
    int catches_ = 0;
    int escapes_ = 0;
    int coins_ = 0;
    std::string emoteText_; // text in his speech bubble
    float emoteTimer_ = 0.f; // how long the bubble stays

    std::mt19937 rng_;
};