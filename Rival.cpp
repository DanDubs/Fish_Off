#include "Rival.hpp"
#include "Pond.hpp"
#include "Util.hpp"

#include <algorithm>
#include <cmath>

using util::PI;

namespace {

    const int kOwnerId = 1; // his id when claiming pond spots
    const sf::Vector2f kIdleAim(300.f, 175.f); // where the rod points when he isn't fishing
    const float kRodLength = 130.f;

} // namespace

Rival::Rival(sf::Vector2f base)
    : base_(base), bobber_(base), castStart_(base), castTarget_(base), rng_(std::random_device{}()) {
    dir_ = util::normalised(kIdleAim - base_); // start pointing at the idle spot
    bobber_ = tip();
}

float Rival::randomRange(float lo, float hi) {
    std::uniform_real_distribution<float> dist(lo, hi);
    return dist(rng_);
}

// Back to Idle with a short random pause before the first cast. Score is NOT reset.
void Rival::reset() {
    state_ = State::Idle;
    inRun_ = false;
    reelHasFish_ = false;
    hookedSpot_ = false;
    thinkTimer_ = randomRange(1.5f, 3.f);
    emoteTimer_ = 0.f;
    bend_ = 0.f;
    bobber_ = tip();
}

// Point along the rod (0 = hand, 1 = tip), curved by bend_.
sf::Vector2f Rival::rodPoint(float t) const {
    const sf::Vector2f perp(-dir_.y, dir_.x);
    return base_ + dir_ * (kRodLength * t) + perp * (bend_ * t * t);
}

// Bobber position with its bobbing animation.
sf::Vector2f Rival::bobberDrawPos() const {
    switch (state_) {
    case State::Waiting:
        return bobber_ + sf::Vector2f(0.f, 2.f * std::sin(time_ * 3.f));
    case State::Hooked: // the fish is tugging the bobber under
        return bobber_ + sf::Vector2f(0.f, 3.f + 4.f * std::fabs(std::sin(time_ * 16.f)));
    default:
        return bobber_;
    }
}

// Show a speech bubble for 2.5 seconds.
void Rival::say(const std::string& text) {
    emoteText_ = text;
    emoteTimer_ = 2.5f;
}

// Idle -> Casting: he chooses a ripple and throws at it.
void Rival::startCast(Pond& pond) {
    sf::Vector2f spot;
    if (!pond.pickFreeSpot(spot)) { // nothing rippling right now: wait a bit and think again
        thinkTimer_ = randomRange(0.8f, 2.f);
        return;
    }

    hookedSpot_ = false;
    castTarget_ = spot;
    if (randomRange(0.f, 1.f) < 0.12f) {
        // 12% of the time he misjudges and lands beside the ripple (no fish, and the spot stays free).
        const float a = randomRange(0.f, 2.f * PI);
        castTarget_ = pond.clampInside(spot + sf::Vector2f(std::cos(a) * 55.f, std::sin(a) * 35.f));
    }
    else {
        // Good cast: claim the spot so the player can't also cast on it.
        sf::Vector2f claimed;
        hookedSpot_ = pond.claimSpotAt(spot, claimed, kOwnerId);
        if (hookedSpot_) castTarget_ = claimed;
    }

    castStart_ = tip();
    bobber_ = castStart_;
    castT_ = 0.f;
    castDuration_ = util::clampf(util::length(castTarget_ - castStart_) / 600.f, 0.45f, 1.f);
    state_ = State::Casting;
}

// A fish bit: roll it and set up the fight.
void Rival::startFish() {
    state_ = State::Hooked;
    fish_ = randomFish(rng_, 1.f); // he fishes with slightly better bait than a beginner
    meter_ = 0.25f;

    // Same idea as the player: 1 or 2 runs at random meter levels (shared helper in Fish.hpp).
    marks_ = rollRunMarks(rng_);
    nextMark_ = 0;

    inRun_ = false;
    windRate_ = skill_ * 0.34f * randomRange(0.85f, 1.15f); // his winding speed, a bit random per fish
    stallTimer_ = randomRange(1.5f, 3.5f); // when he'll first get distracted
    stallLeft_ = 0.f;
    splashTimer_ = 0.6f;
}

// The fish begins a run (his version of the A / D mini-game).
void Rival::startRun() {
    inRun_ = true;
    ++nextMark_;
    runTime_ = 0.f;
    runDuration_ = randomRange(3.f, 4.5f);
    reactTimer_ = 0.f;
}

// The fight is over: he caught it or lost it.
void Rival::finish(bool caught, Pond& pond) {
    pond.removeClaimedSpots(kOwnerId);  // free up his spot
    pond.addRipple(bobber_, 1.f);
    inRun_ = false;
    if (caught) {
        ++catches_;
        coins_ += fish_.value;
        reelHasFish_ = true;
        say("Caught a " + fish_.name + "!");
    }
    else {
        ++escapes_;
        reelHasFish_ = false;
        say("Argh, it got away!");
    }
    state_ = State::Reeling;
}

// Per-frame update. Same layout as Rod::update: visuals first, then logic per state.
void Rival::update(float dt, Pond& pond) {
    time_ += dt;
    if (emoteTimer_ > 0.f) emoteTimer_ -= dt;

    //Visuals: the rod turns to follow the line, and bends depending on what's happening
    const sf::Vector2f aim = state_ == State::Idle ? kIdleAim : bobber_;
    const sf::Vector2f want = util::normalised(aim - base_);
    dir_ = util::normalised(util::lerp(dir_, want, std::min(1.f, dt * 8.f))); // turn smoothly

    float bendTarget = 3.f * std::sin(time_ * 1.1f);
    switch (state_) {
    case State::Casting: bendTarget = -30.f * std::sin(PI * std::min(castT_, 1.f)); break;
    case State::Hooked:  bendTarget = (inRun_ ? 26.f : 16.f) + 5.f * std::sin(time_ * 25.f); break;
    case State::Reeling: bendTarget = reelHasFish_ ? 24.f + 4.f * std::sin(time_ * 20.f) : 8.f; break;
    default: break;
    }
    bend_ += (bendTarget - bend_) * std::min(1.f, dt * 10.f);

    //Logic 
    switch (state_) {
    case State::Idle:
        bobber_ = tip();
        thinkTimer_ -= dt;
        if (thinkTimer_ <= 0.f) startCast(pond); // pause is over: try to cast
        break;

    case State::Casting: {
        castT_ += dt / castDuration_;
        const float t = std::min(castT_, 1.f);
        bobber_ = util::lerp(castStart_, castTarget_, t);
        bobber_.y -= 110.f * std::sin(PI * t); // arc through the air
        if (castT_ >= 1.f) {  // landed
            bobber_ = castTarget_;
            pond.addRipple(bobber_, 1.f);
            if (hookedSpot_) {
                startFish();
            }
            else {
                state_ = State::Waiting;
                waitTimer_ = randomRange(2.f, 4.5f); // give up on empty water after a few seconds
            }
        }
        break;
    }

    case State::Waiting:
        waitTimer_ -= dt;
        if (waitTimer_ <= 0.f) {
            reelHasFish_ = false;
            state_ = State::Reeling;
        }
        break;

    case State::Hooked: {
        const float diff = fish_.difficulty;

        if (!inRun_) {
            //Winding the reel, with the occasional lapse in concentration
            if (stallLeft_ > 0.f) {
                stallLeft_ -= dt; // currently distracted: counting down
            }
            else {
                stallTimer_ -= dt;
                if (stallTimer_ <= 0.f) { // get distracted for 0.4 - 1.1s
                    stallLeft_ = randomRange(0.4f, 1.1f);
                    stallTimer_ = randomRange(2.5f, 5.5f); // time until the NEXT distraction
                }
            }
            if (stallLeft_ <= 0.f) { // not distracted: he winds
                meter_ += windRate_ * (1.f - 0.45f * diff) * dt;
                handleAngle_ += 7.f * dt; // spin the drawn handle
            }
            meter_ -= (0.03f + 0.07f * diff) * dt; // the fish pulls back all the time
            meter_ = std::min(meter_, 1.f);

            if (meter_ >= 1.f) {
                finish(true, pond);
            }
            else if (meter_ <= 0.f) {
                finish(false, pond);
            }
            else if (nextMark_ < marks_.size() && meter_ >= marks_[nextMark_]) {
                startRun();
            }
        }
        else {
            // The fish runs: he has to keep it in the circle
            // Instead of really playing, he "reacts" every 0.25 - 0.5s and rolls dice
            // to see if the fish is in his circle. Higher skill / easier fish = better odds.
            runTime_ += dt;
            reactTimer_ -= dt;
            if (reactTimer_ <= 0.f) {
                reactTimer_ = randomRange(0.25f, 0.5f);
                holdChance_ = util::clampf(0.45f + 0.4f * skill_ - 0.4f * diff + randomRange(-0.08f, 0.08f),
                    0.2f, 0.95f);
                inCircle_ = randomRange(0.f, 1.f) < holdChance_;
            }
            // Same meter rules as the player: up when in the circle, down quickly when not.
            meter_ += (inCircle_ ? 0.05f : -(0.14f + 0.12f * diff)) * dt;
            meter_ = util::clampf(meter_, 0.f, 0.97f);

            if (meter_ <= 0.f) finish(false, pond);
            else if (runTime_ >= runDuration_) inRun_ = false; // run over: back to winding
        }

        splashTimer_ -= dt;
        if (splashTimer_ <= 0.f && state_ == State::Hooked) { // (state may have just changed in finish())
            pond.addRipple(bobber_, 0.4f);
            splashTimer_ = inRun_ ? 0.5f : 0.6f;
        }
        break;
    }

    case State::Reeling: {
        // Bobber flies back to his rod tip at 400 px/s, then he goes back to Idle.
        const sf::Vector2f d = tip() - bobber_;
        const float dist = util::length(d);
        const float step = 400.f * dt;
        if (dist <= step + 10.f) {
            state_ = State::Idle;
            bobber_ = tip();
            thinkTimer_ = randomRange(1.5f, 4.f); // rest before the next cast
        }
        else {
            bobber_ += d / dist * step;
        }
        break;
    }
    }
}

// Draw order: figure first (so the rod is on top of him), then line, rod, bobber, fish, speech bubble.
void Rival::draw(sf::RenderTarget& target, const sf::Font* font) const {
    drawFigure(target);
    drawLine(target);
    drawRod(target);
    if (state_ != State::Idle) drawBobber(target);
    drawFish(target);
    drawEmote(target, font);

    if (font) { // little name tag under the dock
        sf::Text tag("Rival", *font, 14);
        tag.setFillColor(sf::Color::White);
        tag.setOutlineColor(sf::Color(0, 0, 0, 200));
        tag.setOutlineThickness(2.f);
        const sf::FloatRect b = tag.getLocalBounds();
        tag.setPosition(std::floor(115.f - b.width * 0.5f - b.left), 134.f); // centre the text on x = 115
        target.draw(tag);
    }
}

// The little man, built from basic shapes: dock, legs, torso, arm, head, eyes, bucket hat.
void Rival::drawFigure(sf::RenderTarget& target) const {
    const float fx = base_.x - 20.f; // body is just to the left of the rod hand

    // Little wooden dock with plank lines
    sf::RectangleShape dock(sf::Vector2f(90.f, 20.f));
    dock.setPosition(70.f, 110.f);
    dock.setFillColor(sf::Color(140, 100, 55));
    dock.setOutlineColor(sf::Color(90, 60, 30));
    dock.setOutlineThickness(2.f);
    target.draw(dock);
    for (int i = 1; i < 5; ++i) {
        util::drawThickLine(target, sf::Vector2f(70.f + static_cast<float>(i) * 18.f, 110.f),
            sf::Vector2f(70.f + static_cast<float>(i) * 18.f, 130.f), 2.f, sf::Color(90, 60, 30));
    }

    // Legs
    sf::RectangleShape leg(sf::Vector2f(7.f, 14.f));
    leg.setFillColor(sf::Color(70, 60, 50));
    leg.setPosition(fx - 8.f, 98.f);
    target.draw(leg);
    leg.setPosition(fx + 2.f, 98.f);
    target.draw(leg);

    // Torso
    sf::ConvexShape torso(4);
    torso.setPoint(0, sf::Vector2f(fx - 16.f, 100.f));
    torso.setPoint(1, sf::Vector2f(fx + 16.f, 100.f));
    torso.setPoint(2, sf::Vector2f(fx + 12.f, 60.f));
    torso.setPoint(3, sf::Vector2f(fx - 12.f, 60.f));
    torso.setFillColor(sf::Color(170, 70, 60));
    torso.setOutlineColor(sf::Color(90, 30, 25));
    torso.setOutlineThickness(2.f);
    target.draw(torso);
    util::drawThickLine(target, sf::Vector2f(fx + 10.f, 66.f), base_, 7.f, sf::Color(170, 70, 60));

    // Head
    sf::CircleShape head(12.f);
    head.setOrigin(12.f, 12.f);
    head.setPosition(fx, 48.f);
    head.setFillColor(sf::Color(225, 185, 150));
    head.setOutlineColor(sf::Color(140, 100, 70));
    head.setOutlineThickness(2.f);
    target.draw(head);

    // Eyes
    sf::CircleShape eye(1.8f);
    eye.setOrigin(1.8f, 1.8f);
    eye.setFillColor(sf::Color::Black);
    eye.setPosition(fx - 4.f, 49.f);
    target.draw(eye);
    eye.setPosition(fx + 4.f, 49.f);
    target.draw(eye);

    // Bucket hat + crown
    sf::ConvexShape hat = util::makeEllipse(sf::Vector2f(fx, 40.f), sf::Vector2f(15.f, 6.f), 20);
    hat.setFillColor(sf::Color(230, 200, 90));
    hat.setOutlineColor(sf::Color(140, 115, 40));
    hat.setOutlineThickness(2.f);
    target.draw(hat);
    sf::RectangleShape crown(sf::Vector2f(18.f, 10.f));
    crown.setPosition(fx - 9.f, 30.f);
    crown.setFillColor(sf::Color(230, 200, 90));
    crown.setOutlineColor(sf::Color(140, 115, 40));
    crown.setOutlineThickness(2.f);
    target.draw(crown);
}

// His rod 
void Rival::drawRod(sf::RenderTarget& target) const {
    const int segments = 12;
    for (int i = 0; i < segments; ++i) {
        const float t0 = static_cast<float>(i) / segments;
        const float t1 = static_cast<float>(i + 1) / segments;
        const float thickness = util::lerp(6.f, 2.f, t0);
        const sf::Color colour = i < 3 ? sf::Color(60, 70, 90) : sf::Color(110, 125, 150);
        util::drawThickLine(target, rodPoint(t0), rodPoint(t1), thickness, colour);
    }

    // Reel with a handle knob that spins while he winds
    const sf::Vector2f c = rodPoint(0.14f);
    sf::CircleShape reel(7.f);
    reel.setOrigin(7.f, 7.f);
    reel.setPosition(c);
    reel.setFillColor(sf::Color(60, 60, 70));
    reel.setOutlineColor(sf::Color(170, 170, 180));
    reel.setOutlineThickness(2.f);
    target.draw(reel);
    if (state_ == State::Hooked) {
        sf::CircleShape knob(2.5f);
        knob.setOrigin(2.5f, 2.5f);
        knob.setPosition(c + sf::Vector2f(std::cos(handleAngle_), std::sin(handleAngle_)) * 5.f);
        knob.setFillColor(sf::Color(240, 170, 40));
        target.draw(knob);
    }
}

// The line from his rod tip to his bobber.
void Rival::drawLine(sf::RenderTarget& target) const {
    sf::Vector2f end;
    float sag = 0.f;
    switch (state_) {
    case State::Idle:    end = tip() + sf::Vector2f(3.f, 34.f); sag = 0.f; break;
    case State::Casting: end = bobber_; sag = 6.f; break;
    case State::Waiting: end = bobberDrawPos(); sag = 16.f; break;
    case State::Hooked:  end = bobberDrawPos(); sag = 3.f + 12.f * (1.f - meter_); break;
    case State::Reeling: end = bobber_; sag = 3.f; break;
    }

    const int points = 24;
    sf::VertexArray line(sf::LineStrip, points + 1);
    const sf::Vector2f start = tip();
    for (int i = 0; i <= points; ++i) {
        const float t = static_cast<float>(i) / points;
        sf::Vector2f p = util::lerp(start, end, t);
        p.y += sag * std::sin(PI * t);
        line[i].position = p;
        line[i].color = sf::Color(235, 235, 235);
    }
    target.draw(line);

    if (state_ == State::Idle) { // bare hook
        sf::CircleShape hook(3.f);
        hook.setOrigin(3.f, 3.f);
        hook.setPosition(end);
        hook.setFillColor(sf::Color(190, 190, 200));
        target.draw(hook);
    }
}

// His bobber has a YELLOW cap so you can tell it apart from yours (red).
void Rival::drawBobber(sf::RenderTarget& target) const {
    const sf::Vector2f p = bobberDrawPos();
    const float radius = state_ == State::Hooked ? 6.f : 7.f;

    sf::CircleShape body(radius);
    body.setOrigin(radius, radius);
    body.setPosition(p);
    body.setFillColor(sf::Color(245, 245, 245));
    body.setOutlineColor(sf::Color(60, 60, 60));
    body.setOutlineThickness(1.f);
    target.draw(body);

    sf::CircleShape cap(radius * 0.6f);
    cap.setOrigin(radius * 0.6f, radius * 0.6f);
    cap.setPosition(p + sf::Vector2f(0.f, -radius * 0.35f));
    cap.setFillColor(sf::Color(245, 205, 40));
    target.draw(cap);
}

// The fish he's reeling in, if he caught one.
void Rival::drawFish(sf::RenderTarget& target) const {
    if (state_ != State::Reeling || !reelHasFish_) return;

    const sf::Vector2f toTip = tip() - bobber_;
    sf::Transform transform;
    transform.translate(bobber_);
    transform.rotate(std::atan2(toTip.y, toTip.x) * 180.f / PI);
    const float s = util::clampf(fish_.size / 45.f, 0.45f, 2.2f);
    transform.scale(s, s);
    const sf::RenderStates states(transform);

    util::drawFishBody(target, states, fish_.colour, fish_.colour, sf::Color(60, 40, 20)); // shared fish drawing
}

// Speech bubble above him (only while emoteTimer_ is running and we have a font).
void Rival::drawEmote(sf::RenderTarget& target, const sf::Font* font) const {
    if (!font || emoteTimer_ <= 0.f) return;

    sf::Text text(emoteText_, *font, 14);
    text.setFillColor(sf::Color(50, 35, 20));
    const sf::FloatRect b = text.getLocalBounds(); // size of the text, so the bubble fits it
    const float w = b.width + 16.f;
    const float h = 24.f;
    const float x = std::max(4.f, base_.x - 20.f - w * 0.5f);
    const float y = 4.f;

    sf::RectangleShape bubble(sf::Vector2f(w, h));
    bubble.setPosition(x, y);
    bubble.setFillColor(sf::Color(255, 250, 235));
    bubble.setOutlineColor(sf::Color(80, 60, 40));
    bubble.setOutlineThickness(2.f);
    target.draw(bubble);

    text.setPosition(std::floor(x + 8.f - b.left), std::floor(y + 3.f - b.top));
    target.draw(text);
}