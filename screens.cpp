#include "Screens.hpp"
#include "Util.hpp"

#include <cmath>

using util::PI;

namespace {

    const sf::FloatRect kPlayButton(350.f, 300.f, 200.f, 64.f);

    // Draws centred text. Does nothing if no font could be loaded.
    void drawText(sf::RenderTarget& target, const sf::Font* font, const std::string& str,
        float centreX, float y, unsigned size,
        sf::Color fill = sf::Color::White, sf::Color outline = sf::Color(0, 0, 0, 200)) {
        if (!font) return;
        sf::Text text(str, *font, size);
        text.setFillColor(fill);
        text.setOutlineColor(outline);
        text.setOutlineThickness(size >= 40 ? 4.f : 2.f);
        const sf::FloatRect b = text.getLocalBounds();
        text.setPosition(std::floor(centreX - b.width * 0.5f - b.left), y);
        target.draw(text);
    }

    void drawFishShape(sf::RenderTarget& target, sf::Vector2f pos, float angleDeg, float scale) {
        sf::Transform transform;
        transform.translate(pos);
        transform.rotate(angleDeg);
        transform.scale(scale, scale);
        const sf::RenderStates states(transform);

        sf::ConvexShape body = util::makeEllipse(sf::Vector2f(0.f, 0.f), sf::Vector2f(17.f, 8.f), 20);
        body.setFillColor(sf::Color(235, 140, 50));
        body.setOutlineColor(sf::Color(160, 80, 20));
        body.setOutlineThickness(1.f);
        target.draw(body, states);

        sf::ConvexShape tail(3);
        tail.setPoint(0, sf::Vector2f(-14.f, 0.f));
        tail.setPoint(1, sf::Vector2f(-28.f, -9.f));
        tail.setPoint(2, sf::Vector2f(-28.f, 9.f));
        tail.setFillColor(sf::Color(220, 110, 40));
        target.draw(tail, states);

        sf::CircleShape eye(1.8f);
        eye.setOrigin(1.8f, 1.8f);
        eye.setPosition(10.f, -2.f);
        eye.setFillColor(sf::Color::Black);
        target.draw(eye, states);
    }

} // namespace

// ---------------------------------------------------------------- StartScreen

bool StartScreen::buttonHit(sf::Vector2f p) const {
    return kPlayButton.contains(p);
}

void StartScreen::draw(sf::RenderTarget& target, const sf::Font* font) const {
    // Sky, sun, hills
    sf::RectangleShape sky(sf::Vector2f(900.f, 650.f));
    sky.setFillColor(sf::Color(135, 200, 235));
    target.draw(sky);

    sf::CircleShape sun(46.f);
    sun.setOrigin(46.f, 46.f);
    sun.setPosition(760.f, 110.f + 4.f * std::sin(time_ * 0.8f));
    sun.setFillColor(sf::Color(255, 235, 140));
    target.draw(sun);

    sf::ConvexShape hillA = util::makeEllipse(sf::Vector2f(180.f, 520.f), sf::Vector2f(430.f, 170.f));
    hillA.setFillColor(sf::Color(84, 140, 72));
    target.draw(hillA);
    sf::ConvexShape hillB = util::makeEllipse(sf::Vector2f(720.f, 540.f), sf::Vector2f(380.f, 140.f));
    hillB.setFillColor(sf::Color(96, 152, 80));
    target.draw(hillB);

    // Pond in the foreground, with gentle waves
    sf::ConvexShape bank = util::makeEllipse(sf::Vector2f(450.f, 570.f), sf::Vector2f(390.f, 98.f));
    bank.setFillColor(sf::Color(122, 100, 68));
    target.draw(bank);
    sf::ConvexShape water = util::makeEllipse(sf::Vector2f(450.f, 570.f), sf::Vector2f(360.f, 88.f));
    water.setFillColor(sf::Color(70, 150, 185));
    target.draw(water);
    for (int i = 0; i < 9; ++i) {
        const float x = 160.f + static_cast<float>(i) * 72.f;
        const float y = 540.f + static_cast<float>((i * 29) % 70) + 4.f * std::sin(time_ * 1.5f + static_cast<float>(i));
        util::drawThickLine(target, sf::Vector2f(x, y), sf::Vector2f(x + 26.f, y), 2.f,
            sf::Color(255, 255, 255, 90));
    }

    // A fish that keeps jumping out of the pond
    const float t = std::fmod(time_ * 0.45f, 1.f);
    const float fx = 270.f + 360.f * t;
    const float fy = 545.f - 700.f * t * (1.f - t);
    const float dy = -700.f * (1.f - 2.f * t);
    drawFishShape(target, sf::Vector2f(fx, fy), std::atan2(dy, 360.f) * 180.f / PI, 1.1f);

    // Title
    drawText(target, font, "Fishing Game", 450.f, 100.f, 76);
    drawText(target, font, "A relaxing day at the pond", 450.f, 200.f, 24);

    // Play button (pulses gently)
    const float pulse = 1.f + 0.03f * std::sin(time_ * 4.f);
    const float bw = kPlayButton.width * pulse;
    const float bh = kPlayButton.height * pulse;
    sf::RectangleShape button(sf::Vector2f(bw, bh));
    button.setOrigin(bw * 0.5f, bh * 0.5f);
    button.setPosition(kPlayButton.left + kPlayButton.width * 0.5f,
        kPlayButton.top + kPlayButton.height * 0.5f);
    button.setFillColor(sf::Color(240, 170, 40));
    button.setOutlineColor(sf::Color(120, 80, 10));
    button.setOutlineThickness(4.f);
    target.draw(button);

    if (font) {
        drawText(target, font, "PLAY", 450.f, kPlayButton.top + 10.f, 34,
            sf::Color(60, 35, 5), sf::Color(255, 230, 170, 200));
    }
    else { // no font available: show a play triangle instead
        sf::ConvexShape tri(3);
        tri.setPoint(0, sf::Vector2f(436.f, 316.f));
        tri.setPoint(1, sf::Vector2f(436.f, 348.f));
        tri.setPoint(2, sf::Vector2f(466.f, 332.f));
        tri.setFillColor(sf::Color(60, 35, 5));
        target.draw(tri);
    }

    drawText(target, font, "Click PLAY to start   |   Esc to quit", 450.f, 612.f, 16);
}

// ------------------------------------------------------------------ MapScreen

MapScreen::MapScreen() {
    locations_ = {
        { "Old Quarry", sf::Vector2f(170.f, 190.f) },
        { "Willow Creek", sf::Vector2f(410.f, 250.f) },
        { "Rocky Cove", sf::Vector2f(700.f, 180.f) },
        { "Lily Pond", sf::Vector2f(230.f, 440.f) },
        { "Misty Lake", sf::Vector2f(640.f, 420.f) },
        { "Tackle Shop", sf::Vector2f(440.f, 525.f), true },
    };
}

int MapScreen::locationAt(sf::Vector2f p) const {
    for (std::size_t i = 0; i < locations_.size(); ++i) {
        const sf::Vector2f d = p - locations_[i].pos;
        if (util::length(d) <= 30.f) return static_cast<int>(i);
    }
    return -1;
}

void MapScreen::update(float dt, sf::Vector2f mouse) {
    time_ += dt;
    hover_ = locationAt(mouse);
}

void MapScreen::draw(sf::RenderTarget& target, const sf::Font* font) const {
    // Parchment, border and a land mass
    sf::RectangleShape paper(sf::Vector2f(900.f, 650.f));
    paper.setFillColor(sf::Color(226, 205, 158));
    target.draw(paper);

    sf::RectangleShape border(sf::Vector2f(876.f, 626.f));
    border.setPosition(12.f, 12.f);
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineColor(sf::Color(120, 85, 45));
    border.setOutlineThickness(6.f);
    target.draw(border);

    sf::ConvexShape land = util::makeEllipse(sf::Vector2f(450.f, 355.f), sf::Vector2f(410.f, 255.f), 80);
    land.setFillColor(sf::Color(170, 200, 120));
    land.setOutlineColor(sf::Color(110, 140, 80));
    land.setOutlineThickness(3.f);
    target.draw(land);

    // Little lakes under each location
    for (const auto& loc : locations_) {
        if (loc.isShop) continue; // the shop is a building, not a lake
        sf::ConvexShape lake = util::makeEllipse(loc.pos + sf::Vector2f(0.f, 10.f), sf::Vector2f(58.f, 30.f), 36);
        lake.setFillColor(sf::Color(90, 160, 195));
        lake.setOutlineColor(sf::Color(50, 110, 150));
        lake.setOutlineThickness(2.f);
        target.draw(lake);
    }

    // Scattered trees (fixed pseudo-random positions, kept away from the lakes)
    for (int i = 0; i < 46; ++i) {
        const sf::Vector2f p(90.f + static_cast<float>((i * 137) % 720),
            115.f + static_cast<float>((i * 211) % 470));
        const float ex = (p.x - 450.f) / 380.f;
        const float ey = (p.y - 355.f) / 235.f;
        if (ex * ex + ey * ey > 1.f) continue;
        bool clear = true;
        for (const auto& loc : locations_) {
            if (util::length(p - loc.pos) < 95.f) clear = false;
        }
        if (!clear) continue;
        sf::CircleShape tree(7.f);
        tree.setOrigin(7.f, 7.f);
        tree.setPosition(p);
        tree.setFillColor(sf::Color(70, 120, 65));
        target.draw(tree);
        sf::CircleShape shine(3.f);
        shine.setOrigin(3.f, 3.f);
        shine.setPosition(p + sf::Vector2f(-2.f, -2.f));
        shine.setFillColor(sf::Color(100, 155, 90));
        target.draw(shine);
    }

    // Dotted trail linking the locations in order
    for (std::size_t i = 0; i + 1 < locations_.size(); ++i) {
        const sf::Vector2f a = locations_[i].pos;
        const sf::Vector2f b = locations_[i + 1].pos;
        const float len = util::length(b - a);
        for (float d = 40.f; d < len - 40.f; d += 14.f) {
            sf::CircleShape dot(2.f);
            dot.setOrigin(2.f, 2.f);
            dot.setPosition(util::lerp(a, b, d / len));
            dot.setFillColor(sf::Color(130, 95, 55));
            target.draw(dot);
        }
    }

    // Markers and labels
    for (std::size_t i = 0; i < locations_.size(); ++i) {
        const bool hovered = static_cast<int>(i) == hover_;

        if (locations_[i].isShop) {
            const sf::Vector2f c = locations_[i].pos;
            sf::RectangleShape wall(sf::Vector2f(50.f, 34.f));
            wall.setOrigin(25.f, 14.f);
            wall.setPosition(c);
            wall.setFillColor(sf::Color(205, 165, 115));
            wall.setOutlineColor(hovered ? sf::Color(255, 240, 120) : sf::Color(90, 60, 30));
            wall.setOutlineThickness(hovered ? 4.f : 2.f);
            target.draw(wall);

            sf::ConvexShape roof(3);
            roof.setPoint(0, c + sf::Vector2f(-32.f, -14.f));
            roof.setPoint(1, c + sf::Vector2f(32.f, -14.f));
            roof.setPoint(2, c + sf::Vector2f(0.f, -40.f));
            roof.setFillColor(sf::Color(170, 60, 50));
            roof.setOutlineColor(sf::Color(90, 30, 25));
            roof.setOutlineThickness(2.f);
            target.draw(roof);

            sf::RectangleShape door(sf::Vector2f(12.f, 18.f));
            door.setPosition(c + sf::Vector2f(-6.f, 2.f));
            door.setFillColor(sf::Color(100, 65, 35));
            target.draw(door);

            sf::CircleShape coin(5.f); // little coin sign on the wall
            coin.setOrigin(5.f, 5.f);
            coin.setPosition(c + sf::Vector2f(15.f, -2.f));
            coin.setFillColor(sf::Color(250, 200, 60));
            coin.setOutlineColor(sf::Color(150, 110, 20));
            coin.setOutlineThickness(1.f);
            target.draw(coin);

            drawText(target, font, locations_[i].name, c.x, c.y + 28.f, 18,
                sf::Color(60, 40, 20), sf::Color(255, 240, 200, 230));
            continue;
        }

        const float r = hovered ? 15.f + 2.f * std::sin(time_ * 8.f) : 11.f;

        sf::CircleShape pin(r);
        pin.setOrigin(r, r);
        pin.setPosition(locations_[i].pos);
        pin.setFillColor(hovered ? sf::Color(255, 90, 60) : sf::Color(205, 45, 45));
        pin.setOutlineColor(sf::Color(70, 20, 20));
        pin.setOutlineThickness(2.f);
        target.draw(pin);

        sf::CircleShape centre(4.f);
        centre.setOrigin(4.f, 4.f);
        centre.setPosition(locations_[i].pos);
        centre.setFillColor(sf::Color::White);
        target.draw(centre);

        drawText(target, font, locations_[i].name, locations_[i].pos.x, locations_[i].pos.y + 44.f, 18,
            sf::Color(60, 40, 20), sf::Color(255, 240, 200, 230));
    }

    drawText(target, font, "Choose a Fishing Spot", 450.f, 26.f, 36,
        sf::Color(70, 45, 20), sf::Color(255, 240, 200));
    drawText(target, font, "Click a lake to go fishing, or the shop to buy gear   |   Esc to go back", 450.f, 604.f, 16,
        sf::Color(70, 45, 20), sf::Color(255, 240, 200, 230));
}