#include "Pond.hpp"
#include "Util.hpp"

#include <algorithm>
#include <cmath>

using util::PI;

Pond::Pond(sf::Vector2f centre, sf::Vector2f radii)
    : centre_(centre), radii_(radii), rng_(std::random_device{}()) {}

float Pond::randomRange(float lo, float hi) {
    std::uniform_real_distribution<float> dist(lo, hi);
    return dist(rng_);
}

void Pond::update(float dt) {
    time_ += dt;

    for (auto& r : ripples_) r.age += dt;
    ripples_.erase(std::remove_if(ripples_.begin(), ripples_.end(),
                                  [](const Ripple& r) { return r.age >= r.maxAge; }),
                   ripples_.end());

    // Fish spots: age them, drop the ones nobody cast onto, and occasionally add a new one.
    for (auto& s : spots_) s.age += dt;
    spots_.erase(std::remove_if(spots_.begin(), spots_.end(),
                                [](const Spot& s) { return !s.claimed && s.age >= s.life; }),
                 spots_.end());

    spawnTimer_ -= dt;
    if (spawnTimer_ <= 0.f) {
        const auto freeSpots = std::count_if(spots_.begin(), spots_.end(),
                                             [](const Spot& s) { return !s.claimed; });
        if (freeSpots < 3) spawnSpot();
        spawnTimer_ = randomRange(1.5f, 4.f);
    }
}

void Pond::spawnSpot() {
    for (int attempt = 0; attempt < 8; ++attempt) {
        const float a = randomRange(0.f, 2.f * PI);
        const float r = 0.78f * std::sqrt(randomRange(0.f, 1.f)); // sqrt = uniform over the area
        const sf::Vector2f p(centre_.x + std::cos(a) * radii_.x * r,
                             centre_.y + std::sin(a) * radii_.y * r);

        bool clear = true;
        for (const auto& s : spots_) {
            const float dx = s.pos.x - p.x;
            const float dy = (s.pos.y - p.y) * 1.8f;
            if (dx * dx + dy * dy < 80.f * 80.f) clear = false;
        }
        if (!clear) continue;

        Spot spot;
        spot.pos = p;
        spot.age = 0.f;
        spot.life = randomRange(8.f, 14.f);
        spot.phase = randomRange(0.f, 1.f);
        spot.claimed = false;
        spots_.push_back(spot);
        return;
    }
}

bool Pond::claimSpotAt(sf::Vector2f p, sf::Vector2f& spotPos) {
    for (auto& s : spots_) {
        if (s.claimed) continue;
        const float dx = (p.x - s.pos.x) / 34.f; // generous, slightly squashed hit area
        const float dy = (p.y - s.pos.y) / 22.f;
        if (dx * dx + dy * dy <= 1.f) {
            s.claimed = true;
            spotPos = s.pos;
            return true;
        }
    }
    return false;
}

void Pond::removeClaimedSpots() {
    spots_.erase(std::remove_if(spots_.begin(), spots_.end(),
                                [](const Spot& s) { return s.claimed; }),
                 spots_.end());
}

void Pond::addRipple(sf::Vector2f pos, float strength) {
    Ripple r;
    r.pos = pos;
    r.age = 0.f;
    r.maxAge = 0.9f + 0.9f * strength;
    r.maxRadius = 14.f + 40.f * strength;
    ripples_.push_back(r);
}

bool Pond::contains(sf::Vector2f p) const {
    const float dx = (p.x - centre_.x) / radii_.x;
    const float dy = (p.y - centre_.y) / radii_.y;
    return dx * dx + dy * dy <= 1.f;
}

sf::Vector2f Pond::clampInside(sf::Vector2f p, float maxFraction) const {
    const float dx = (p.x - centre_.x) / radii_.x;
    const float dy = (p.y - centre_.y) / radii_.y;
    const float k = std::sqrt(dx * dx + dy * dy);
    if (k <= maxFraction) return p;
    const float s = maxFraction / k;
    return sf::Vector2f(centre_.x + dx * s * radii_.x, centre_.y + dy * s * radii_.y);
}

void Pond::drawSpots(sf::RenderTarget& target) const {
    for (const auto& s : spots_) {
        float fade = std::min(s.age / 0.6f, 1.f);
        if (!s.claimed) fade *= std::min((s.life - s.age) / 1.f, 1.f);
        if (fade <= 0.f) continue;

        // Fish shadow swimming in a tiny circle under the ripples.
        const float wob = time_ * 2.f + s.phase * 6.28f;
        const sf::Vector2f offset(std::cos(wob) * 7.f, std::sin(wob) * 3.f);
        const sf::Vector2f vel(-std::sin(wob) * 7.f, std::cos(wob) * 3.f);
        sf::Transform transform;
        transform.translate(s.pos + offset);
        transform.rotate(std::atan2(vel.y, vel.x) * 180.f / PI);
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

        // Pulsing rings: these are what the player clicks.
        for (int k = 0; k < 3; ++k) {
            const float t = std::fmod(time_ * 0.8f + static_cast<float>(k) / 3.f + s.phase, 1.f);
            const float rad = 5.f + 20.f * t;
            sf::ConvexShape ring = util::makeEllipse(s.pos, sf::Vector2f(rad, rad * 0.55f), 28);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(2.f);
            ring.setOutlineColor(sf::Color(255, 255, 255,
                                           static_cast<sf::Uint8>(210.f * (1.f - t) * fade)));
            target.draw(ring);
        }
    }
}

void Pond::draw(sf::RenderTarget& target) const {
    // Muddy bank, then the water, then a darker "deep" area in the middle.
    sf::ConvexShape bank = util::makeEllipse(centre_, radii_ * 1.08f);
    bank.setFillColor(sf::Color(122, 100, 68));
    target.draw(bank);

    sf::ConvexShape shallows = util::makeEllipse(centre_, radii_);
    shallows.setFillColor(sf::Color(70, 150, 185));
    target.draw(shallows);

    sf::ConvexShape deep = util::makeEllipse(centre_, radii_ * 0.72f);
    deep.setFillColor(sf::Color(40, 110, 160));
    target.draw(deep);

    // Drifting highlights so the water looks alive.
    for (int i = 0; i < 24; ++i) {
        const float a = static_cast<float>(i) * 2.4f;
        const float r = 0.25f + 0.6f * static_cast<float>((i * 37) % 100) / 100.f;
        const float drift = std::sin(time_ * 0.6f + static_cast<float>(i)) * 7.f;
        const sf::Vector2f p(centre_.x + std::cos(a) * radii_.x * r + drift,
                             centre_.y + std::sin(a) * radii_.y * r);
        const float alpha = 45.f + 35.f * std::sin(time_ * 1.2f + static_cast<float>(i) * 1.7f);
        util::drawThickLine(target, p, p + sf::Vector2f(18.f, 0.f), 2.f,
                            sf::Color(255, 255, 255, static_cast<sf::Uint8>(alpha)));
    }

    // Lily pads (fixed positions relative to the pond so they scale with it).
    const float padA[] = {0.6f, 2.2f, 3.9f, 5.1f, 1.4f};
    const float padR[] = {0.62f, 0.55f, 0.7f, 0.45f, 0.78f};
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

    drawSpots(target);

    // Ripples: squashed rings (the view is slightly top-down, so circles look like ellipses).
    for (const auto& rp : ripples_) {
        const float t = rp.age / rp.maxAge;
        for (int ring = 0; ring < 2; ++ring) {
            const float scale = ring == 0 ? 1.f : 0.6f;
            const float rad = rp.maxRadius * t * scale;
            if (rad < 1.f) continue;
            sf::ConvexShape ellipse = util::makeEllipse(rp.pos, sf::Vector2f(rad, rad * 0.55f), 32);
            ellipse.setFillColor(sf::Color::Transparent);
            ellipse.setOutlineThickness(2.f);
            const float alpha = 170.f * (1.f - t);
            ellipse.setOutlineColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(alpha)));
            target.draw(ellipse);
        }
    }
}
