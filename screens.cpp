#include "Screens.hpp"
#include "Util.hpp"
#include "pond.hpp"

#include <cmath>

using util::PI;

namespace {

    // The clickable button area on the title screen: x, y, width, height.
    const sf::FloatRect kPlayButton(350.f, 300.f, 200.f, 64.f);

    // Draws text centred horizontally on centreX. Does nothing if no font could be loaded.
    void drawText(sf::RenderTarget& target, const sf::Font* font, const std::string& str,
        float centreX, float y, unsigned size,
        sf::Color fill = sf::Color::White, sf::Color outline = sf::Color(0, 0, 0, 200)) {
        if (!font) return;
        sf::Text text(str, *font, size);
        text.setFillColor(fill);
        text.setOutlineColor(outline);
        text.setOutlineThickness(size >= 40 ? 4.f : 2.f);// thicker outline for big titles
        const sf::FloatRect b = text.getLocalBounds(); // measure the text
        text.setPosition(std::floor(centreX - b.width * 0.5f - b.left), y); //centre it
        target.draw(text);
    }

    // The orange fish that jumps out of the water on the title screen.
    void drawFishShape(sf::RenderTarget& target, sf::Vector2f pos, float angleDeg, float scale) {
        sf::Transform transform;
        transform.translate(pos);
        transform.rotate(angleDeg);
        transform.scale(scale, scale);
        const sf::RenderStates states(transform);
        // Shared fish picture from Util.hpp 
        util::drawFishBody(target, states, sf::Color(235, 140, 50), sf::Color(220, 110, 40),
            sf::Color(160, 80, 20));
    }

} // namespace

// Start screen 

bool StartScreen::buttonHit(sf::Vector2f p) const {
    return kPlayButton.contains(p);
}

void StartScreen::draw(sf::RenderTarget& target, const sf::Font* font) const {
    // Sky
    sf::RectangleShape sky(sf::Vector2f(900.f, 650.f));
    sky.setFillColor(sf::Color(135, 200, 235));
    target.draw(sky);

    // Sun
    sf::CircleShape sun(46.f);
    sun.setOrigin(46.f, 46.f);
    sun.setPosition(760.f, 110.f);
    sun.setFillColor(sf::Color(255, 235, 140));
    target.draw(sun);

    // Two green hills
    sf::ConvexShape hillA = util::makeEllipse(sf::Vector2f(180.f, 520.f), sf::Vector2f(430.f, 170.f));
    hillA.setFillColor(sf::Color(84, 140, 72));
    target.draw(hillA);
    sf::ConvexShape hillB = util::makeEllipse(sf::Vector2f(720.f, 540.f), sf::Vector2f(380.f, 140.f));
    hillB.setFillColor(sf::Color(96, 152, 80));
    target.draw(hillB);

    // Pond: muddy bank, then water on top
    sf::ConvexShape bank = util::makeEllipse(sf::Vector2f(450.f, 570.f), sf::Vector2f(390.f, 98.f));
    bank.setFillColor(sf::Color(122, 100, 68));
    target.draw(bank);
    sf::ConvexShape water = util::makeEllipse(sf::Vector2f(450.f, 570.f), sf::Vector2f(360.f, 88.f));
    water.setFillColor(sf::Color(70, 150, 185));
    target.draw(water);
    // Nine white wave dashes
    for (int i = 0; i < 9; ++i) {
        const float x = 160.f + static_cast<float>(i) * 72.f;
        const float y = 540.f + static_cast<float>((i * 29) % 70);
        util::drawThickLine(target, sf::Vector2f(x, y), sf::Vector2f(x + 26.f, y), 2.f,
            sf::Color(255, 255, 255, 90));
    }

    // A fish leaping out of the pond: a fixed picture, tilted 30 degrees upwards.
    drawFishShape(target, sf::Vector2f(450.f, 480.f), -30.f, 1.1f);

    // Title text
    drawText(target, font, "Fish Off", 450.f, 100.f, 76);
    drawText(target, font, "A competitive fishing game", 450.f, 200.f, 24);

    // Play button (change pulse to 1.05f if you want it a little bigger)
    const float pulse = 1.f;
    const float bw = kPlayButton.width * pulse;
    const float bh = kPlayButton.height * pulse;
    sf::RectangleShape button(sf::Vector2f(bw, bh));
    button.setOrigin(bw * 0.5f, bh * 0.5f);  // origin in the middle so it grows from the centre
    button.setPosition(kPlayButton.left + kPlayButton.width * 0.5f,
        kPlayButton.top + kPlayButton.height * 0.5f);
    button.setFillColor(sf::Color(240, 170, 40));
    button.setOutlineColor(sf::Color(120, 80, 10));
    button.setOutlineThickness(4.f);
    target.draw(button);

    if (font) {
        drawText(target, font, "Start fishing!", 450.f, kPlayButton.top + 10.f, 34,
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

    drawText(target, font, "Click to start   |   Esc to quit", 450.f, 612.f, 16);
}

//Map screen

// The list of places. The last one is the shop (true). 
MapScreen::MapScreen() {
    locations_ = {
        // Quarry: no lily pads
        { "Old Quarry", sf::Vector2f(170.f, 190.f), false, sf::Vector2f(450.f, 255.f), sf::Vector2f(280.f, 140.f),
          sf::Color(120, 125, 110), PondTheme::None },

          // Willow Creek becomes the cherry blossom pond
          { "Cherry Blossom Pond", sf::Vector2f(410.f, 250.f), false, sf::Vector2f(450.f, 255.f), sf::Vector2f(340.f, 185.f),
            sf::Color(140, 170, 105), PondTheme::Blossoms },

            // Rocky Cove: rocks
            { "Rocky Cove", sf::Vector2f(700.f, 180.f), false, sf::Vector2f(450.f, 255.f), sf::Vector2f(360.f, 120.f),
              sf::Color(190,175,120), PondTheme::Rocks },

              // Lily Pond: unchanged (default theme is Lilies)
              { "Lily Pond", sf::Vector2f(230.f, 440.f) },

              // Misty Lake: sticks + fog, with a greyer bank
              { "Misty Lake", sf::Vector2f(640.f, 420.f), false, sf::Vector2f(450.f, 255.f), sf::Vector2f(340.f, 185.f),
                sf::Color(115, 135, 125), PondTheme::Sticks },

              { "Tackle Shop", sf::Vector2f(440.f, 525.f), true },
    };
}

// Which location is within 30px of point p? (-1 if none)
int MapScreen::locationAt(sf::Vector2f p) const {
    for (std::size_t i = 0; i < locations_.size(); ++i) {
        const sf::Vector2f d = p - locations_[i].pos;
        if (util::length(d) <= 30.f) return static_cast<int>(i);
    }
    return -1;
}

void MapScreen::update(float dt, sf::Vector2f mouse) {
    time_ += dt;
    hover_ = locationAt(mouse);  // remember which pin the mouse is over (for the highlight)
}

void MapScreen::draw(sf::RenderTarget& target, const sf::Font* font) const {
    // Parchment paper, border and a big green land mass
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

    // A little blue lake under each fishing location
    for (const auto& loc : locations_) {
        if (loc.isShop) continue; // the shop is a building, not a lake
        sf::ConvexShape lake = util::makeEllipse(loc.pos + sf::Vector2f(0.f, 10.f), sf::Vector2f(58.f, 30.f), 36);
        lake.setFillColor(sf::Color(90, 160, 195));
        lake.setOutlineColor(sf::Color(50, 110, 150));
        lake.setOutlineThickness(2.f);
        target.draw(lake);
    }

    // Scattered trees. The positions come from a fixed formula (so they never move),
    // and we skip any that fall outside the land or too close to a location.
    for (int i = 0; i < 46; ++i) {
        const sf::Vector2f p(90.f + static_cast<float>((i * 137) % 720),
            115.f + static_cast<float>((i * 211) % 470));
        const float ex = (p.x - 450.f) / 380.f;
        const float ey = (p.y - 355.f) / 235.f;
        if (ex * ex + ey * ey > 1.f) continue; // outside the land ellipse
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
        sf::CircleShape shine(3.f); // lighter dot so the tree looks round
        shine.setOrigin(3.f, 3.f);
        shine.setPosition(p + sf::Vector2f(-2.f, -2.f));
        shine.setFillColor(sf::Color(100, 155, 90));
        target.draw(shine);
    }

    // Dotted trail joining each location to the next one in the list
    for (std::size_t i = 0; i + 1 < locations_.size(); ++i) {
        const sf::Vector2f a = locations_[i].pos;
        const sf::Vector2f b = locations_[i + 1].pos;
        const float len = util::length(b - a);
        for (float d = 40.f; d < len - 40.f; d += 14.f) { // a dot every 14px, leaving gaps at both ends
            sf::CircleShape dot(2.f);
            dot.setOrigin(2.f, 2.f);
            dot.setPosition(util::lerp(a, b, d / len));
            dot.setFillColor(sf::Color(130, 95, 55));
            target.draw(dot);
        }
    }

    // Markers and name labels
    for (std::size_t i = 0; i < locations_.size(); ++i) {
        const bool hovered = static_cast<int>(i) == hover_;

        if (locations_[i].isShop) {
            // The shop is drawn as a little house: wall, roof, door, coin sign.
            const sf::Vector2f c = locations_[i].pos;
            sf::RectangleShape wall(sf::Vector2f(50.f, 34.f));
            wall.setOrigin(25.f, 14.f);
            wall.setPosition(c);
            wall.setFillColor(sf::Color(205, 165, 115));
            wall.setOutlineColor(hovered ? sf::Color(255, 240, 120) : sf::Color(90, 60, 30));  // yellow glow on hover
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

            sf::CircleShape coin(5.f);  // little coin sign on the wall
            coin.setOrigin(5.f, 5.f);
            coin.setPosition(c + sf::Vector2f(15.f, -2.f));
            coin.setFillColor(sf::Color(250, 200, 60));
            coin.setOutlineColor(sf::Color(150, 110, 20));
            coin.setOutlineThickness(1.f);
            target.draw(coin);

            drawText(target, font, locations_[i].name, c.x, c.y + 28.f, 18,
                sf::Color(60, 40, 20), sf::Color(255, 240, 200, 230));
            continue;  // skip the red-pin drawing below
        }

        // Fishing locations: a red pin that grows when hovered
        const float r = hovered ? 15.f : 11.f;

        sf::CircleShape pin(r);
        pin.setOrigin(r, r);
        pin.setPosition(locations_[i].pos);
        pin.setFillColor(hovered ? sf::Color(255, 90, 60) : sf::Color(205, 45, 45));
        pin.setOutlineColor(sf::Color(70, 20, 20));
        pin.setOutlineThickness(2.f);
        target.draw(pin);

        sf::CircleShape centre(4.f); // white dot in the middle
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