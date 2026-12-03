#include "Pond.hpp"
#include "Util.hpp"

#include <algorithm>
#include <cmath>

using util::PI;

// Constructor: just stores the centre and size, and seeds the random generator.
Pond::Pond(sf::Vector2f centre, sf::Vector2f radii, PondTheme theme)
    : centre_(centre), radii_(radii),theme_(theme), rng_(std::random_device{}()) {}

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
        // Pick a random spot in the middle part of the pond (up to 60% of the way to each edge).
        const sf::Vector2f p(centre_.x + randomRange(-0.6f, 0.6f) * radii_.x,
            centre_.y + randomRange(-0.6f, 0.6f) * radii_.y);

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

        // The fish shadow just sits under the spot (no swimming animation).
        const sf::Uint8 shadowAlpha = static_cast<sf::Uint8>(120.f * fade);
        sf::ConvexShape body = util::makeEllipse(s.pos, sf::Vector2f(11.f, 5.f), 16);
        body.setFillColor(sf::Color(15, 45, 80, shadowAlpha));
        target.draw(body);

        // The tail is a triangle to the left of the body.
        sf::ConvexShape tail(3);
        tail.setPoint(0, s.pos + sf::Vector2f(-9.f, 0.f));
        tail.setPoint(1, s.pos + sf::Vector2f(-18.f, -5.f));
        tail.setPoint(2, s.pos + sf::Vector2f(-18.f, 5.f));
        tail.setFillColor(sf::Color(15, 45, 80, shadowAlpha));
        target.draw(tail);

        // One white ring around the shadow. This is what the player clicks on.
        sf::ConvexShape ring = util::makeEllipse(s.pos, sf::Vector2f(24.f, 13.f), 28);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(2.f);
        ring.setOutlineColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(210.f * fade)));
        target.draw(ring);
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

    // 24 faint white dashes scattered over the water. (i * 37) % 100 and (i * 53) % 100 are just
    // a quick way to get 24 different-looking numbers from 0 to 99 that never change.
    for (int i = 0; i < 24; ++i) {
        const float fx = (static_cast<float>((i * 37) % 100) - 50.f) / 50.f; // -1 .. +1
        const float fy = (static_cast<float>((i * 53) % 100) - 50.f) / 50.f; // -1 .. +1
        const sf::Vector2f p(centre_.x + fx * radii_.x * 0.6f, centre_.y + fy * radii_.y * 0.6f);
        util::drawThickLine(target, p, p + sf::Vector2f(18.f, 0.f), 2.f, sf::Color(255, 255, 255, 60));
    }

    drawDecor(target); //create the sticks, lilies, rocks and petals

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

void Pond::drawDecor(sf::RenderTarget& target) const {
    switch (theme_) {

    case PondTheme::None:
        break; // quarry: bare water

    case PondTheme::lilies: { // draw lilies
        const float padX[] = { 0.45f, -0.45f, -0.3f, 0.25f, 0.1f };
        const float padY[] = { 0.4f, 0.3f, -0.45f, -0.55f, 0.2f };
        for (int i = 0; i < 5; ++i) {
            const sf::Vector2f p(centre_.x + padX[i] * radii_.x, centre_.y + padY[i] * radii_.y);
            sf::ConvexShape pad = util::makeEllipse(p, sf::Vector2f(15.f, 9.f), 20);
            pad.setFillColor(sf::Color(60, 140, 70));
            pad.setOutlineColor(sf::Color(40, 105, 55));
            pad.setOutlineThickness(1.5f);
            target.draw(pad);
        }
        break;
    }

    case PondTheme::Sticks: { // Misty Lake: floating branches, each with a little twig
        const float fx[] = { 0.45f, -0.5f, -0.2f, 0.3f, 0.0f, -0.35f, 0.55f, 0.15f };
        const float fy[] = { 0.4f, 0.3f, -0.45f, -0.5f, 0.15f, -0.1f, -0.15f, 0.55f };
        const float ang[] = { 20.f, -35.f, 70.f, -10.f, 100.f, 45.f, -60.f, 5.f };
        const float len[] = { 40.f, 34.f, 46.f, 30.f, 38.f, 44.f, 32.f, 36.f };
        for (int i = 0; i < 8; ++i) {
            const sf::Vector2f p(centre_.x + fx[i] * radii_.x, centre_.y + fy[i] * radii_.y);
            const float a = ang[i] * PI / 180.f;
            const sf::Vector2f d(std::cos(a) * len[i] * 0.5f, std::sin(a) * len[i] * 0.5f * 0.55f); // squashed like the pond
            util::drawThickLine(target, p - d, p + d, 4.f, sf::Color(95, 68, 40));
            const float b = a + 0.8f;
            util::drawThickLine(target, p + d * 0.3f,
                p + d * 0.3f + sf::Vector2f(std::cos(b) * 10.f, std::sin(b) * 6.f), 2.f, sf::Color(95, 68, 40));
        }
        break;
    }

    case PondTheme::Rocks: { // Rocky Cove
        const float fx[] = { 0.45f, -0.5f, -0.25f, 0.3f, 0.05f, -0.1f, 0.6f };
        const float fy[] = { 0.4f, 0.25f, -0.5f, -0.45f, 0.2f, -0.1f, -0.1f };
        for (int i = 0; i < 7; ++i) {
            const sf::Vector2f p(centre_.x + fx[i] * radii_.x, centre_.y + fy[i] * radii_.y);
            const float w = 14.f + static_cast<float>((i * 5) % 9);
            sf::ConvexShape rock = util::makeEllipse(p, sf::Vector2f(w, w * 0.6f), 14);
            rock.setFillColor(sf::Color(115, 115, 120));
            rock.setOutlineColor(sf::Color(70, 70, 75));
            rock.setOutlineThickness(1.5f);
            target.draw(rock);
            sf::ConvexShape shine = util::makeEllipse(p + sf::Vector2f(-w * 0.2f, -w * 0.15f),
                sf::Vector2f(w * 0.45f, w * 0.25f), 10);
            shine.setFillColor(sf::Color(160, 160, 165));
            target.draw(shine);
        }
        break;
    }

    case PondTheme::Blossoms: { // Cherry pond: scattered petals instead of pads
        for (int i = 0; i < 45; ++i) {
            const float fx = (static_cast<float>((i * 37) % 100) - 50.f) / 50.f;
            const float fy = (static_cast<float>((i * 53) % 100) - 50.f) / 50.f;
            const sf::Vector2f p(centre_.x + fx * radii_.x * 0.65f, centre_.y + fy * radii_.y * 0.65f);
            sf::ConvexShape petal = util::makeEllipse(p, sf::Vector2f(4.f + (i % 3), 2.5f), 8);
            petal.setFillColor(i % 2 ? sf::Color(255, 200, 218, 230) : sf::Color(248, 165, 192, 230));
            target.draw(petal);
        }
        break;
    }
    }
}

// Drawn after the water, scenery and rival, so it sits over the top of the pond.
void Pond::drawOverlay(sf::RenderTarget& target) const {
    if (theme_ == PondTheme::Sticks) drawFog(target);
    if (theme_ == PondTheme::Blossoms) drawCherryTree(target);
}

// Soft grey-white patches that slowly drift. Low alpha so fish ripples stay visible.
void Pond::drawFog(sf::RenderTarget& target) const {
    sf::ConvexShape haze = util::makeEllipse(centre_, radii_ * 1.1f, 48);
    haze.setFillColor(sf::Color(225, 232, 238, 45));
    target.draw(haze);

    for (int i = 0; i < 14; ++i) {
        const float x = centre_.x + std::sin(time_ * 0.15f + static_cast<float>(i) * 1.9f) * radii_.x * 0.95f;
        const float y = centre_.y + std::sin(time_ * 0.10f + static_cast<float>(i) * 2.3f) * radii_.y * 0.85f;
        sf::ConvexShape puff = util::makeEllipse(sf::Vector2f(x, y),
            sf::Vector2f(120.f + static_cast<float>(i % 3) * 35.f, 40.f + static_cast<float>(i % 4) * 10.f), 24);
        puff.setFillColor(sf::Color(235, 240, 245, 38));
        target.draw(puff);
    }
}

// A leaning trunk on the right bank with a pink canopy hanging over the water, plus falling petals.
void Pond::drawCherryTree(sf::RenderTarget& target) const {
    // Trunk: a curve from the bank (850,260) up and over the water to (740,60)
    const sf::Vector2f p0(850.f, 260.f), p1(830.f, 140.f), p2(740.f, 60.f);
    sf::Vector2f prev = p0;
    for (int i = 1; i <= 12; ++i) {
        const float t = static_cast<float>(i) / 12.f;
        const sf::Vector2f q = p0 * ((1 - t) * (1 - t)) + p1 * (2 * (1 - t) * t) + p2 * (t * t);
        util::drawThickLine(target, prev, q, util::lerp(24.f, 12.f, t), sf::Color(85, 60, 50));
        prev = q;
    }

    // Canopy: overlapping translucent blobs (x, y, radius)
    const float c[][3] = { { 720,60,70 },{ 640,50,60 },{ 780,100,55 },{ 690,115,50 },{ 570,45,45 },{ 820,150,40 } };
    for (const auto& b : c) {
        sf::CircleShape blob(b[2]);
        blob.setOrigin(b[2], b[2]);
        blob.setPosition(b[0], b[1]);
        blob.setFillColor(sf::Color(245, 175, 200, 170));
        target.draw(blob);
        sf::CircleShape light(b[2] * 0.55f);
        light.setOrigin(b[2] * 0.55f, b[2] * 0.55f);
        light.setPosition(b[0] - b[2] * 0.2f, b[1] - b[2] * 0.2f);
        light.setFillColor(sf::Color(255, 210, 225, 140));
        target.draw(light);
    }

    // Petals drifting down from the canopy
    for (int i = 0; i < 12; ++i) {
        const float x = 560.f + static_cast<float>((i * 53) % 260) + std::sin(time_ + static_cast<float>(i)) * 12.f;
        const float y = 90.f + std::fmod(time_ * 22.f + static_cast<float>(i) * 37.f, 300.f);
        sf::ConvexShape petal = util::makeEllipse(sf::Vector2f(x, y), sf::Vector2f(4.f, 2.5f), 8);
        petal.setFillColor(sf::Color(255, 205, 222, 220));
        target.draw(petal);
    }
}