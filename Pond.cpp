#include "Pond.hpp"
#include "Util.hpp"

#include <algorithm>
#include <cmath>

using util::PI;

// Constructor: just stores the centre and size, and seeds the random generator.
Pond::Pond(sf::Vector2f centre, sf::Vector2f radii)
    : centre_(centre), radii_(radii), rng_(std::random_device{}()) {}

float Pond::randomRange(float lo, float hi) {
    std::uniform_real_distribution<float> dist(lo, hi);
    return dist(rng_);
}

// Runs every frame: ages ripples and spots, removes old ones, spawns new spots.
void Pond::update(float dt) {
    time_ += dt;

    // Age every ripple, then delete the ones that have finished.
    for (auto& r : ripples_) r.age += dt;
    ripples_.erase(std::remove_if(ripples_.begin(), ripples_.end(),
        [](const Ripple& r) { return r.age >= r.maxAge; }),
        ripples_.end());

    // Same for fish spots, but only UNCLAIMED ones expire. A claimed spot stays
    // until the fight is over
    for (auto& s : spots_) s.age += dt;
    spots_.erase(std::remove_if(spots_.begin(), spots_.end(),
        [](const Spot& s) { return !s.claimed && s.age >= s.life; }),
        spots_.end());

    // Every 1.5 - 4 seconds, add a new spot, but never have more than 3 free ones.
    spawnTimer_ -= dt;
    if (spawnTimer_ <= 0.f) {
        const auto freeSpots = std::count_if(spots_.begin(), spots_.end(),
            [](const Spot& s) { return !s.claimed; });
        if (freeSpots < 3) spawnSpot();
        spawnTimer_ = randomRange(1.5f, 4.f);
    }
}

// Tries up to 8 random positions and uses the first one that isn't too close to another spot.
void Pond::spawnSpot() {
    for (int attempt = 0; attempt < 8; ++attempt) {
        // Pick a random angle and distance from the centre.
        const float a = randomRange(0.f, 2.f * PI);
        const float r = 0.78f * std::sqrt(randomRange(0.f, 1.f)); // sqrt = spread evenly over the area (not bunched in the middle)
        const sf::Vector2f p(centre_.x + std::cos(a) * radii_.x * r,
            centre_.y + std::sin(a) * radii_.y * r);

        // Reject this position if it's within 80px of an existing spot.
        // (y is multiplied by 1.8 because the pond is drawn squashed vertically.)
        bool clear = true;
        for (const auto& s : spots_) {
            const float dx = s.pos.x - p.x;
            const float dy = (s.pos.y - p.y) * 1.8f;
            if (dx * dx + dy * dy < 80.f * 80.f) clear = false;
        }
        if (!clear) continue; // try another position

        Spot spot;
        spot.pos = p;
        spot.age = 0.f;
        spot.life = randomRange(8.f, 14.f); // lives 8 - 14 seconds if nobody casts onto it
        spot.phase = randomRange(0.f, 1.f);
        spot.claimed = false;
        spots_.push_back(spot);
        return; // done, we added one
    }
}

// Is point p on a free spot? If so, claim it. The hit area is a squashed ellipse
// (34 wide, 22 tall) so clicking near the ripple still counts.
bool Pond::claimSpotAt(sf::Vector2f p, sf::Vector2f& spotPos, int owner) {
    for (auto& s : spots_) {
        if (s.claimed) continue; // somebody already has this one
        const float dx = (p.x - s.pos.x) / 34.f;
        const float dy = (p.y - s.pos.y) / 22.f;
        if (dx * dx + dy * dy <= 1.f) { // inside the ellipse
            s.claimed = true;
            s.owner = owner;
            spotPos = s.pos; // give the caller the exact centre so the line snaps onto it
            return true;
        }
    }
    return false;
}

// Deletes every spot that `owner` claimed (called when their fight ends).
void Pond::removeClaimedSpots(int owner) {
    spots_.erase(std::remove_if(spots_.begin(), spots_.end(),
        [owner](const Spot& s) { return s.claimed && s.owner == owner; }),
        spots_.end());
}

// For the rival: choose a random free spot that has been visible for a bit
// (age > 1s) and isn't about to vanish (more than 2.5s left).
bool Pond::pickFreeSpot(sf::Vector2f& out) {
    std::vector<const Spot*> candidates;
    for (const auto& s : spots_) {
        if (!s.claimed && s.age > 1.f && s.life - s.age > 2.5f) candidates.push_back(&s);
    }
    if (candidates.empty()) return false;
    std::uniform_int_distribution<std::size_t> pick(0, candidates.size() - 1);
    out = candidates[pick(rng_)]->pos;
    return true;
}

// Adds a splash ring. Bigger strength = bigger, longer-lasting ring.
void Pond::addRipple(sf::Vector2f pos, float strength) {
    Ripple r;
    r.pos = pos;
    r.age = 0.f;
    r.maxAge = 0.9f + 0.9f * strength;
    r.maxRadius = 14.f + 40.f * strength;
    ripples_.push_back(r);
}

// Ellipse test: scale x and y by the radii, then it's just "inside a circle of radius 1".
bool Pond::contains(sf::Vector2f p) const {
    const float dx = (p.x - centre_.x) / radii_.x;
    const float dy = (p.y - centre_.y) / radii_.y;
    return dx * dx + dy * dy <= 1.f;
}

// If p is outside `maxFraction` of the pond (0.88 = 88% of the way to the edge),
// slide it back in along the line to the centre.
sf::Vector2f Pond::clampInside(sf::Vector2f p, float maxFraction) const {
    const float dx = (p.x - centre_.x) / radii_.x;
    const float dy = (p.y - centre_.y) / radii_.y;
    const float k = std::sqrt(dx * dx + dy * dy); // 0 = centre, 1 = edge
    if (k <= maxFraction) return p; // already fine
    const float s = maxFraction / k; // shrink factor
    return sf::Vector2f(centre_.x + dx * s * radii_.x, centre_.y + dy * s * radii_.y);
}

void Pond::drawSpots(sf::RenderTarget& target) const {
    for (const auto& s : spots_) {
        // fade = 0..1 opacity. Fades in over 0.6s; unclaimed spots also fade out in their last second.
        float fade = std::min(s.age / 0.6f, 1.f);
        if (!s.claimed) fade *= std::min((s.life - s.age) / 1.f, 1.f);
        if (fade <= 0.f) continue;

        // The fish shadow swims in a tiny oval loop. sin/cos of time gives a smooth circle.
        const float wob = time_ * 2.f + s.phase * 6.28f;
        const sf::Vector2f offset(std::cos(wob) * 7.f, std::sin(wob) * 3.f);
        const sf::Vector2f vel(-std::sin(wob) * 7.f, std::cos(wob) * 3.f);  // direction it's swimming
        sf::Transform transform; // a transform = "move + rotate" applied to shapes we draw
        transform.translate(s.pos + offset);
        transform.rotate(std::atan2(vel.y, vel.x) * 180.f / PI); // face the swim direction
        const sf::RenderStates states(transform);

        const sf::Uint8 shadowAlpha = static_cast<sf::Uint8>(120.f * fade);
        sf::ConvexShape body = util::makeEllipse(sf::Vector2f(0.f, 0.f), sf::Vector2f(11.f, 5.f), 16);
        body.setFillColor(sf::Color(15, 45, 80, shadowAlpha));
        target.draw(body, states);

        sf::ConvexShape tail(3);
        tail.setPoint(0, sf::Vector2f(-9.f, 0.f));
        tail.setPoint(1, sf::Vector2f(-18.f, -5.f));
        tail.setPoint(2, sf::Vector2f(-18.f, 5.f));
        tail.setFillColor(sf::Color(15, 45, 80, shadowAlpha));
        target.draw(tail, states);

        // Three pulsing white rings. These are what the player clicks on.
        // fmod(x, 1) keeps only the fractional part, so t loops 0 -> 1 forever.
        for (int k = 0; k < 3; ++k) {
            const float t = std::fmod(time_ * 0.8f + static_cast<float>(k) / 3.f + s.phase, 1.f);
            const float rad = 5.f + 20.f * t; // ring grows as t goes 0 -> 1
            sf::ConvexShape ring = util::makeEllipse(s.pos, sf::Vector2f(rad, rad * 0.55f), 28);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(2.f);
            ring.setOutlineColor(sf::Color(255, 255, 255,
                static_cast<sf::Uint8>(210.f * (1.f - t) * fade))); // fades as it grows
            target.draw(ring);
        }
    }
}

void Pond::draw(sf::RenderTarget& target) const {
    // Layers, drawn back to front: muddy bank, then water, then a darker "deep" area.
    sf::ConvexShape bank = util::makeEllipse(centre_, radii_ * 1.08f);
    bank.setFillColor(sf::Color(122, 100, 68));
    target.draw(bank);

    sf::ConvexShape shallows = util::makeEllipse(centre_, radii_);
    shallows.setFillColor(sf::Color(70, 150, 185));
    target.draw(shallows);

    sf::ConvexShape deep = util::makeEllipse(centre_, radii_ * 0.72f);
    deep.setFillColor(sf::Color(40, 110, 160));
    target.draw(deep);

    // 24 faint white dashes that drift and twinkle so the water looks alive.
    for (int i = 0; i < 24; ++i) {
        const float a = static_cast<float>(i) * 2.4f;
        const float r = 0.25f + 0.6f * static_cast<float>((i * 37) % 100) / 100.f; // pseudo-random but fixed per i
        const float drift = std::sin(time_ * 0.6f + static_cast<float>(i)) * 7.f;
        const sf::Vector2f p(centre_.x + std::cos(a) * radii_.x * r + drift,
            centre_.y + std::sin(a) * radii_.y * r);
        const float alpha = 45.f + 35.f * std::sin(time_ * 1.2f + static_cast<float>(i) * 1.7f);
        util::drawThickLine(target, p, p + sf::Vector2f(18.f, 0.f), 2.f,
            sf::Color(255, 255, 255, static_cast<sf::Uint8>(alpha)));
    }

    // 5 lily pads at fixed angles/distances (as a fraction of the pond) that bob gently.
    const float padA[] = { 0.6f, 2.2f, 3.9f, 5.1f, 1.4f }; // angles
    const float padR[] = { 0.62f, 0.55f, 0.7f, 0.45f, 0.78f }; // distances from centre
    for (int i = 0; i < 5; ++i) {
        const sf::Vector2f p(centre_.x + std::cos(padA[i]) * radii_.x * padR[i],
            centre_.y + std::sin(padA[i]) * radii_.y * padR[i] +
            std::sin(time_ * 0.8f + static_cast<float>(i)) * 1.5f);
        sf::ConvexShape pad = util::makeEllipse(p, sf::Vector2f(15.f, 9.f), 20);
        pad.setFillColor(sf::Color(60, 140, 70));
        pad.setOutlineColor(sf::Color(40, 105, 55));
        pad.setOutlineThickness(1.5f);
        target.draw(pad);
    }

    drawSpots(target); // fish spots go on top of the water and pads

    // Ripples: two squashed rings each (squashed because the view is slightly top-down).
    for (const auto& rp : ripples_) {
        const float t = rp.age / rp.maxAge; // 0 new, 1 finished
        for (int ring = 0; ring < 2; ++ring) {
            const float scale = ring == 0 ? 1.f : 0.6f; // second ring is smaller
            const float rad = rp.maxRadius * t * scale;
            if (rad < 1.f) continue;
            sf::ConvexShape ellipse = util::makeEllipse(rp.pos, sf::Vector2f(rad, rad * 0.55f), 32);
            ellipse.setFillColor(sf::Color::Transparent);
            ellipse.setOutlineThickness(2.f);
            const float alpha = 170.f * (1.f - t); // fade out as it grows
            ellipse.setOutlineColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(alpha)));
            target.draw(ellipse);
        }
    }
}