#include "Rod.hpp"
#include "Pond.hpp"
#include "Util.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

using util::PI;

namespace {

    // Reel widget
    const sf::Vector2f kReelCentre(810.f, 555.f);
    const float kReelRadius = 46.f;
    const float kMeterPerRadian = 0.064f; // meter gained per radian the mouse circles (~2.5 full circles fills it)

    // Fish fight track
    const float kTrackLeft = 300.f;
    const float kTrackRight = 740.f;
    const float kTrackY = 26.f;
    const float kZoneSpeed = 300.f; // how fast A / D move the circle (px/s)

    // Keeps an angle between -PI and +PI. Needed because atan2 jumps from +PI to -PI
    // when the mouse crosses the left side, which would look like a huge fake spin.
    float wrapAngle(float a) {
        while (a > PI) a -= 2.f * PI;
        while (a < -PI) a += 2.f * PI;
        return a;
    }

} // namespace

// Constructor: everything starts at the rod's base position.
Rod::Rod(sf::Vector2f base)
    : base_(base), mouse_(base), bobber_(base), castStart_(base), castTarget_(base),
    rng_(std::random_device{}()) {}

float Rod::randomRange(float lo, float hi) {
    std::uniform_real_distribution<float> dist(lo, hi);
    return dist(rng_);
}

// Point the rod at the mouse. d is the vector from the handle to the mouse.
void Rod::aimAt(sf::Vector2f target) {
    sf::Vector2f d = target - base_;
    if (d.y > -30.f) d.y = -30.f; // always point out over the water, never backwards
    dir_ = util::normalised(d);
}

// A point along the rod. t = 0 is the handle, t = 1 is the tip.
// "perp" is the sideways direction; adding it more towards the tip curves (bends) the rod.
sf::Vector2f Rod::rodPoint(float t) const {
    const sf::Vector2f perp(-dir_.y, dir_.x);
    return base_ + dir_ * (length_ * t) + perp * (bend_ * t * t);
}

// Where to DRAW the bobber: its real position plus a little wobble depending on state.
sf::Vector2f Rod::bobberDrawPos() const {
    switch (state_) {
    case State::Floating:  // gentle bob on the water
        return bobber_ + sf::Vector2f(0.f, 2.f * std::sin(time_ * 3.f));
    case State::Spinning:
    case State::Fighting:  // the fish is tugging the bobber under
        return bobber_ + sf::Vector2f(0.f, 3.f + 4.f * std::fabs(std::sin(time_ * 16.f)));
    default:
        return bobber_;
    }
}

// The instruction text shown at the bottom left of the fishing screen.
std::string Rod::hint() const {
    // For a couple of seconds after a catch, show the result instead of instructions.
    if (resultTimer_ > 0.f && (state_ == State::Reeling || state_ == State::Idle)) return resultText_;
    switch (state_) {
    case State::Idle: return "Click a ripple in the pond to cast onto it.";
    case State::Casting: return "";
    case State::Floating: return "Nothing here. Click to reel in, then try a ripple. Right click also reels in.";
    case State::Spinning: return "Hold the reel and circle the mouse round it. Keep the meter up, the fish pulls back!";
    case State::Fighting: return "It's running! Keep the fish inside the circle with A and D!";
    case State::Reeling: return "Reeling in...";
    }
    return "";
}

// Left click. What it does depends on the current state.
void Rod::mousePressed(Pond& pond, sf::Vector2f mouse) {
    switch (state_) {
    case State::Idle: {
        // Start a cast from the rod tip to wherever was clicked.
        castStart_ = tip();
        sf::Vector2f spotPos;
        if (pond.claimSpotAt(mouse, spotPos)) {
            castTarget_ = spotPos; // clicked a ripple: line snaps exactly onto it
            hookedSpot_ = true; // so a fish will bite when it lands
        }
        else {
            castTarget_ = pond.clampInside(mouse); // open water: land there (but keep inside the pond)
            hookedSpot_ = false;
        }
        // Longer casts take a bit longer (between 0.35 and 0.9 seconds).
        const float dist = util::length(castTarget_ - castStart_);
        castDuration_ = util::clampf(dist / 700.f, 0.35f, 0.9f);
        castT_ = 0.f;
        bobber_ = castStart_;
        state_ = State::Casting;
        break;
    }
    case State::Floating: // nothing on the line: click to reel it back in
        reelHasFish_ = false;
        state_ = State::Reeling;
        break;
    case State::Spinning: // clicking on the reel "grabs" it; update() then reads mouse movement
        if (util::length(mouse - kReelCentre) <= kReelRadius + 10.f) {
            draggingReel_ = true;
            hasPrevAngle_ = false;
        }
        break;
    case State::Casting:
    case State::Fighting:
    case State::Reeling:
        break; // clicks do nothing in these states
    }
}

// Left button released: let go of the reel.
void Rod::mouseReleased() {
    draggingReel_ = false;
    hasPrevAngle_ = false;
}

// Right click: give up. Frees the fish spot and reels the line back in.
void Rod::cancel(Pond& pond) {
    if (state_ == State::Floating || state_ == State::Spinning || state_ == State::Fighting) {
        pond.removeClaimedSpots();
        reelHasFish_ = false;
        draggingReel_ = false;
        state_ = State::Reeling;
    }
}

// Back to a clean Idle state (used when entering / leaving the fishing screen).
// Note: catches_ and escapes_ are NOT reset, so the score is kept
void Rod::reset() {
    state_ = State::Idle;
    draggingReel_ = false;
    hasPrevAngle_ = false;
    reelHasFish_ = false;
    hookedSpot_ = false;
    resultTimer_ = 0.f;
    bend_ = 0.f;
    bobber_ = tip();
}

// Use up one beer (key 1)
bool Rod::useBeer() {
    if (!player_ || player_->beer <= 0 || beerActive_) return false;
    --player_->beer;
    beerActive_ = true;
    return true;
}

// Use up one cigarette (key 2)
bool Rod::useCigarette() {
    if (!player_ || player_->cigarettes <= 0 || cigActive_) return false;
    --player_->cigarettes;
    cigActive_ = true;
    return true;
}

// Multiplier on how fast winding fills the meter
float Rod::reelPower() const {
    float power = 1.f;
    if (player_) power += 0.15f * static_cast<float>(player_->rodLevel); // better rod: +15% per level
    if (beerActive_) power *= 1.6f; // beer: +60%
    return power;
}

// Multiplier on how fast the fish drains the meter. Lower is better for the player.
float Rod::escapeFactor() const {
    float factor = 1.f;
    if (player_) factor -= 0.12f * static_cast<float>(player_->lineLevel); // stronger line: -12% per level
    if (cigActive_) factor *= 0.5f; // cigarette: half as fast
    return factor;
}

// A cast landed on a fish spot: make the fish and set up the fight.
void Rod::rollFish() {
    fish_ = randomFish(rng_, player_ ? static_cast<float>(player_->baitLevel) : 0.f);
    meter_ = 0.25f; // the meter starts a quarter full
    marks_ = rollRunMarks(rng_); // meter levels where the fish will run (see Fish.hpp)
    nextMark_ = 0;
}

// The fish makes a run: switch to the A / D mini-game
void Rod::startFight() {
    state_ = State::Fighting;
    draggingReel_ = false;
    hasPrevAngle_ = false;
    ++nextMark_; // this run is used up
    zoneRadius_ = 28.f - 10.f * fish_.difficulty + (cigActive_ ? 8.f : 0.f); // big fish = smaller circle
    zoneX_ = (kTrackLeft + kTrackRight) * 0.5f; // circle starts in the middle
    fishX_ = zoneX_ + randomRange(-30.f, 30.f); // fish starts near it
    fishVel_ = 0.f;
    fishTargetVel_ = 0.f;
    wanderTimer_ = 0.f;
    fightTime_ = 0.f;
    // Run lasts 3 - 4.5 seconds, shortened 8% per rod level
    fightDuration_ = randomRange(3.f, 4.5f) * (player_ ? 1.f - 0.08f * static_cast<float>(player_->rodLevel) : 1.f);
    splashTimer_ = 0.f;
}

// The fish is either caught or escaped
void Rod::finishFight(bool caught, Pond& pond) {
    pond.removeClaimedSpots();
    pond.addRipple(bobber_, 1.f);
    char buf[128];  // snprintf formats text like printf, but into this buffer
    if (caught) {
        ++catches_;
        if (player_) player_->coins += fish_.value; // paid for the fish
        reelHasFish_ = true; // so drawFish shows it on the line
        std::snprintf(buf, sizeof buf, "Caught a %s! %.0f cm, %.1f kg, %d coins",
            fish_.name.c_str(), fish_.size, fish_.weight, fish_.value);
    }
    else {
        ++escapes_;
        reelHasFish_ = false;
        std::snprintf(buf, sizeof buf, "The %s got away! (%.0f cm)", fish_.name.c_str(), fish_.size);
    }
    resultText_ = buf;
    beerActive_ = false; // boosters only last for one catch
    cigActive_ = false;
    resultTimer_ = 2.5f;
    state_ = State::Reeling;
}

// The per-frame function. dt = seconds since the last frame (~0.016 at 60 fps).
// Multiplying speeds by dt keeps movement the same on fast and slow computers.
void Rod::update(float dt, Pond& pond) {
    time_ += dt;
    if (resultTimer_ > 0.f) resultTimer_ -= dt;

    // Part 1: how much the rod is bent
    // Pick a target bend for the current state, then ease towards it.
    float bendTarget = 4.f * std::sin(time_ * 1.3f);  // idle sway
    switch (state_) {
    case State::Casting:
        bendTarget = -35.f * std::sin(PI * std::min(castT_, 1.f)); // whip back and forth
        break;
    case State::Spinning:
        bendTarget = 14.f + 3.f * std::sin(time_ * 20.f); // slight bend + shake
        break;
    case State::Fighting:
        bendTarget = 22.f + 7.f * std::sin(time_ * 30.f); // big bend, shaking hard
        break;
    case State::Reeling:
        bendTarget = reelHasFish_ ? 26.f + 5.f * std::sin(time_ * 22.f) : 10.f;
        break;
    default:
        break;
    }
    bend_ += (bendTarget - bend_) * std::min(1.f, dt * 12.f); // move 12x dt of the way each frame (smooth)

    // Part 2: the actual game logic for each state 
    switch (state_) {
    case State::Idle:
        bobber_ = tip(); // the hook just hangs from the rod tip
        break;

    case State::Casting: {
        castT_ += dt / castDuration_; // 0 -> 1 over castDuration_ seconds
        const float t = std::min(castT_, 1.f);
        bobber_ = util::lerp(castStart_, castTarget_, t); // straight line from rod to target
        bobber_.y -= 120.f * std::sin(PI * t); // an arc through the air
        if (castT_ >= 1.f) { // landed
            bobber_ = castTarget_;
            pond.addRipple(bobber_, 1.f);
            if (hookedSpot_) { // a fish bites: start the reeling mini-game
                state_ = State::Spinning;
                rollFish();
                handleAngle_ = 0.f;
                draggingReel_ = false;
                hasPrevAngle_ = false;
                splashTimer_ = 0.6f;
            }
            else {
                state_ = State::Floating; // empty water
            }
        }
        break;
    }

    case State::Floating:
        break; // just bobbing; the player decides when to reel in

    case State::Spinning: {
        // Winding: measure how far the mouse moved around the reel since last frame.
        if (draggingReel_) {
            const sf::Vector2f d = mouse_ - kReelCentre; // from reel centre to mouse
            if (util::length(d) > 14.f) { // ignore jitter right on the hub
                const float a = std::atan2(d.y, d.x); // the mouse's angle around the reel
                if (hasPrevAngle_) {
                    const float delta = wrapAngle(a - prevAngle_); // how much it turned
                    // Winding fills the meter; heavier fish give you less per turn.
                    meter_ += std::fabs(delta) * kMeterPerRadian * (1.f - 0.45f * fish_.difficulty) * reelPower();
                    handleAngle_ += delta;  // spin the drawn handle with the mouse
                }
                prevAngle_ = a;
                hasPrevAngle_ = true;
            }
            else {
                hasPrevAngle_ = false;
            }
        }
        // The fish pulls line back out all the time, so keep winding.
        meter_ -= (0.03f + 0.07f * fish_.difficulty) * escapeFactor() * dt;
        meter_ = std::min(meter_, 1.f);

        // Small splashes so the water shows the fish struggling.
        splashTimer_ -= dt;
        if (splashTimer_ <= 0.f) {
            pond.addRipple(bobber_, 0.4f);
            splashTimer_ = 0.6f;
        }

        // What happened? (check in this order)
        if (meter_ >= 1.f) {
            finishFight(true, pond); // caught!
        }
        else if (meter_ <= 0.f) {
            finishFight(false, pond); // got away
        }
        else if (nextMark_ < marks_.size() && meter_ >= marks_[nextMark_]) {
            startFight(); // the meter reached a "run" level: A / D time
        }
        break;
    }

    case State::Fighting: {
        fightTime_ += dt;

        //Fish movement
        // Every 0.7 - 1.8s the fish picks a new swim speed and direction.
        wanderTimer_ -= dt;
        if (wanderTimer_ <= 0.f) {
            wanderTimer_ = randomRange(0.7f, 1.8f);
            const float speed = randomRange(50.f, 130.f) * (0.8f + 0.9f * fish_.difficulty);
            float dirSign = randomRange(0.f, 1.f) < 0.5f ? -1.f : 1.f; // left or right at random
            // 60% of the time it deliberately swims AWAY from your circle (to the side it's already on).
            if (randomRange(0.f, 1.f) < 0.6f) dirSign = (fishX_ >= zoneX_) ? 1.f : -1.f;
            fishTargetVel_ = speed * dirSign;
        }
        fishVel_ += (fishTargetVel_ - fishVel_) * std::min(1.f, dt * 2.5f); // accelerate smoothly
        fishX_ += fishVel_ * dt;

        // Bounce off the ends of the track.
        const float lo = kTrackLeft + 12.f;
        const float hi = kTrackRight - 12.f;
        if (fishX_ < lo) {
            fishX_ = lo;
            fishVel_ = std::fabs(fishVel_);
            fishTargetVel_ = std::fabs(fishTargetVel_);
        }
        else if (fishX_ > hi) {
            fishX_ = hi;
            fishVel_ = -std::fabs(fishVel_);
            fishTargetVel_ = -std::fabs(fishTargetVel_);
        }

        // Player movement: A / D slide the circle 
        zoneX_ = util::clampf(zoneX_ + steer_ * kZoneSpeed * dt,
            kTrackLeft + zoneRadius_, kTrackRight - zoneRadius_);

        // Meter: inside the circle it creeps up, outside it drains fast
        const bool inside = std::fabs(fishX_ - zoneX_) <= zoneRadius_;
        meter_ += (inside ? 0.05f : -(0.14f + 0.12f * fish_.difficulty) * escapeFactor()) * dt;
        meter_ = util::clampf(meter_, 0.f, 0.97f); // can't fully win here: finishing still needs the reel

        splashTimer_ -= dt;
        if (splashTimer_ <= 0.f) {
            pond.addRipple(bobber_, 0.4f);
            splashTimer_ = 0.5f;
        }

        if (meter_ <= 0.f) {
            finishFight(false, pond); // fish got away
        }
        else if (fightTime_ >= fightDuration_) {
            state_ = State::Spinning; // run over: back to winding
            hasPrevAngle_ = false;
            splashTimer_ = 0.f;
        }
        break;
    }

    case State::Reeling: {
        // The bobber flies back to the rod tip at 480 px/s.
        const sf::Vector2f d = tip() - bobber_;
        const float dist = util::length(d);
        const float step = 480.f * dt; // how far we can move this frame
        if (dist <= step + 10.f) {  // close enough: done
            state_ = State::Idle;
            bobber_ = tip();
        }
        else {
            bobber_ += d / dist * step; // move `step` pixels towards the tip
        }
        break;
    }
    }
}

// Draw order matters: later things are drawn on top of earlier ones.
void Rod::draw(sf::RenderTarget& target) const {
    drawLine(target);
    drawRod(target);
    if (state_ != State::Idle) drawBobber(target);
    drawFish(target);
    if (state_ == State::Spinning) drawReelUI(target);
    if (state_ == State::Fighting) drawFightUI(target);
    if (state_ == State::Spinning || state_ == State::Fighting) drawMeter(target);
}

// The rod itself: 14 short thick lines joined end to end (so it can curve).
void Rod::drawRod(sf::RenderTarget& target) const {
    const int segments = 14;
    for (int i = 0; i < segments; ++i) {
        const float t0 = static_cast<float>(i) / segments;
        const float t1 = static_cast<float>(i + 1) / segments;
        const float thickness = util::lerp(7.f, 2.f, t0); // thick handle, thin tip
        const sf::Color colour = i < 3 ? sf::Color(80, 50, 25) : sf::Color(150, 100, 50); // dark handle
        util::drawThickLine(target, rodPoint(t0), rodPoint(t1), thickness, colour);
    }
    // The little reel on the rod.
    sf::CircleShape reel(8.f);
    reel.setOrigin(8.f, 8.f);
    reel.setPosition(rodPoint(0.14f));
    reel.setFillColor(sf::Color(60, 60, 70));
    reel.setOutlineColor(sf::Color(170, 170, 180));
    reel.setOutlineThickness(2.f);
    target.draw(reel);
}

//The fishing line from the rod tip to the bobber. `sag` makes it droop in the middle.
void Rod::drawLine(sf::RenderTarget& target) const {
    sf::Vector2f end;
    float sag = 0.f;
    switch (state_) {
    case State::Idle:     end = tip() + sf::Vector2f(3.f, 38.f); sag = 0.f; break;
    case State::Casting:  end = bobber_; sag = 6.f; break;
    case State::Floating: end = bobberDrawPos(); sag = 18.f; break;
    case State::Spinning: end = bobberDrawPos(); sag = 3.f + 15.f * (1.f - meter_); break; // tighter as meter fills
    case State::Fighting: end = bobberDrawPos(); sag = 3.f; break;
    case State::Reeling:  end = bobber_; sag = 3.f; break;
    }

    // Draw the line as 24 little straight pieces;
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

    if (state_ == State::Idle) { // a bare hook on the end of the line
        sf::CircleShape hook(3.f);
        hook.setOrigin(3.f, 3.f);
        hook.setPosition(end);
        hook.setFillColor(sf::Color(190, 190, 200));
        target.draw(hook);
    }
}

//The red-and-white float.
void Rod::drawBobber(sf::RenderTarget& target) const {
    const sf::Vector2f p = bobberDrawPos();
    const bool pulled = state_ == State::Spinning || state_ == State::Fighting;
    const float radius = pulled ? 6.f : 7.f; // a little smaller when being pulled under

    sf::CircleShape body(radius);
    body.setOrigin(radius, radius);
    body.setPosition(p);
    body.setFillColor(sf::Color(245, 245, 245));
    body.setOutlineColor(sf::Color(60, 60, 60));
    body.setOutlineThickness(1.f);
    target.draw(body);

    sf::CircleShape cap(radius * 0.6f); // red cap on top
    cap.setOrigin(radius * 0.6f, radius * 0.6f);
    cap.setPosition(p + sf::Vector2f(0.f, -radius * 0.35f));
    cap.setFillColor(sf::Color(215, 40, 40));
    target.draw(cap);
}

// The caught fish dangling from the line while it's reeled in.
void Rod::drawFish(sf::RenderTarget& target) const {
    if (state_ != State::Reeling || !reelHasFish_) return;

    // Build a transform: move to the bobber, rotate to face the rod tip, scale by fish size.
    const sf::Vector2f toTip = tip() - bobber_;
    const float angle = std::atan2(toTip.y, toTip.x) * 180.f / PI;
    sf::Transform transform;
    transform.translate(bobber_);
    transform.rotate(angle);
    const float s = util::clampf(fish_.size / 45.f, 0.45f, 2.2f); // bigger fish are drawn bigger
    transform.scale(s, s);
    const sf::RenderStates states(transform);

    // Shared fish picture from Util.hpp (was copy-pasted here).
    util::drawFishBody(target, states, fish_.colour, fish_.colour, sf::Color(160, 80, 20));
}

// The reel in the bottom right that you circle with the mouse.
void Rod::drawReelUI(sf::RenderTarget& target) const {
    // Dark backing disc
    sf::CircleShape back(kReelRadius + 14.f);
    back.setOrigin(kReelRadius + 14.f, kReelRadius + 14.f);
    back.setPosition(kReelCentre);
    back.setFillColor(sf::Color(25, 25, 35, 205));
    target.draw(back);

    // Pulsing yellow ring that invites a click until the player grabs the reel
    if (!draggingReel_) {
        const float r = kReelRadius + 6.f + 3.f * std::sin(time_ * 5.f);
        sf::CircleShape ring(r);
        ring.setOrigin(r, r);
        ring.setPosition(kReelCentre);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(3.f);
        ring.setOutlineColor(sf::Color(255, 220, 60, 200));
        target.draw(ring);
    }

    // Reel body
    sf::CircleShape body(kReelRadius);
    body.setOrigin(kReelRadius, kReelRadius);
    body.setPosition(kReelCentre);
    body.setFillColor(sf::Color(70, 70, 85));
    body.setOutlineColor(sf::Color(170, 170, 185));
    body.setOutlineThickness(3.f);
    target.draw(body);

    // Three spokes, 120 degrees apart, rotated by handleAngle_ (which follows your mouse)
    for (int i = 0; i < 3; ++i) {
        const float a = handleAngle_ + static_cast<float>(i) * 2.f * PI / 3.f;
        util::drawThickLine(target, kReelCentre,
            kReelCentre + sf::Vector2f(std::cos(a), std::sin(a)) * (kReelRadius - 6.f),
            4.f, sf::Color(120, 120, 135));
    }
    sf::CircleShape hub(8.f);
    hub.setOrigin(8.f, 8.f);
    hub.setPosition(kReelCentre);
    hub.setFillColor(sf::Color(200, 200, 210));
    target.draw(hub);

    // The orange handle knob
    sf::CircleShape knob(8.f);
    knob.setOrigin(8.f, 8.f);
    knob.setPosition(kReelCentre + sf::Vector2f(std::cos(handleAngle_), std::sin(handleAngle_)) * (kReelRadius - 12.f));
    knob.setFillColor(sf::Color(240, 170, 40));
    knob.setOutlineColor(sf::Color(120, 80, 10));
    knob.setOutlineThickness(1.5f);
    target.draw(knob);
}

// The vertical meter. It's in the same place for reeling AND fights so you can watch it throughout.
void Rod::drawMeter(sf::RenderTarget& target) const {
    const sf::Vector2f pos(690.f, 470.f);
    const float w = 18.f;
    const float h = 150.f;

    sf::RectangleShape back(sf::Vector2f(w, h));
    back.setPosition(pos);
    back.setFillColor(sf::Color(25, 25, 35, 220));
    back.setOutlineColor(sf::Color(200, 200, 210, 160));
    back.setOutlineThickness(2.f);
    target.draw(back);

    // The fill grows UP from the bottom: its top edge is at pos.y + h - fillH.
    const float fillH = h * util::clampf(meter_, 0.f, 1.f);
    sf::RectangleShape fill(sf::Vector2f(w, fillH));
    fill.setPosition(pos.x, pos.y + h - fillH);
    fill.setFillColor(meter_ < 0.2f ? sf::Color(225, 70, 70) : sf::Color(90, 200, 110));  // red when nearly empty
    target.draw(fill);
}

// The A / D mini-game panel at the top of the screen.
void Rod::drawFightUI(sf::RenderTarget& target) const {
    // Panel background
    sf::RectangleShape panel(sf::Vector2f(480.f, 56.f));
    panel.setPosition(280.f, 2.f);
    panel.setFillColor(sf::Color(20, 25, 35, 215));
    panel.setOutlineColor(sf::Color(200, 200, 210, 120));
    panel.setOutlineThickness(2.f);
    target.draw(panel);

    // The track the fish swims along
    util::drawThickLine(target, sf::Vector2f(kTrackLeft, kTrackY), sf::Vector2f(kTrackRight, kTrackY),
        4.f, sf::Color(90, 100, 115));

    // The circle the player slides with A / D. Green when the fish is inside, red when not.
    const bool inside = std::fabs(fishX_ - zoneX_) <= zoneRadius_;
    sf::CircleShape zone(zoneRadius_);
    zone.setOrigin(zoneRadius_, zoneRadius_);
    zone.setPosition(zoneX_, kTrackY);
    zone.setFillColor(inside ? sf::Color(80, 200, 100, 70) : sf::Color(220, 70, 70, 60));
    zone.setOutlineThickness(3.f);
    zone.setOutlineColor(inside ? sf::Color(100, 230, 120) : sf::Color(230, 80, 80));
    target.draw(zone);

    // The fish, flipped (negative x scale) so it faces the way it is swimming
    const float facing = fishVel_ >= 0.f ? 1.f : -1.f;
    const float s = util::clampf(fish_.size / 70.f, 0.6f, 1.5f);
    sf::Transform transform;
    transform.translate(fishX_, kTrackY);
    transform.scale(facing * s, s);
    const sf::RenderStates states(transform);

    // (This is a smaller, simpler fish than the one in Util, so it stays as its own drawing.)
    sf::ConvexShape body = util::makeEllipse(sf::Vector2f(0.f, 0.f), sf::Vector2f(10.f, 5.f), 16);
    body.setFillColor(fish_.colour);
    target.draw(body, states);

    sf::ConvexShape tail(3);
    tail.setPoint(0, sf::Vector2f(-8.f, 0.f));
    tail.setPoint(1, sf::Vector2f(-16.f, -5.f));
    tail.setPoint(2, sf::Vector2f(-16.f, 5.f));
    tail.setFillColor(fish_.colour);
    target.draw(tail, states);

    sf::CircleShape eye(1.5f);
    eye.setOrigin(1.5f, 1.5f);
    eye.setPosition(6.f, -1.5f);
    eye.setFillColor(sf::Color::Black);
    target.draw(eye, states);
}