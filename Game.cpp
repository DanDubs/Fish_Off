#include "Game.hpp"

#include <iostream>
#include <sstream>
#include <string>

namespace {

    const sf::Vector2f kPondCentre(450.f, 255.f);
    const sf::Vector2f kPondRadii(340.f, 185.f);
    const sf::Vector2f kRodBase(450.f, 590.f);

    // Breaks text onto several lines so it fits beside the dock.
    std::string wrapText(const std::string& text, std::size_t width) {
        std::istringstream words(text);
        std::string word;
        std::string out;
        std::size_t lineLen = 0;
        while (words >> word) {
            if (lineLen > 0 && lineLen + 1 + word.size() > width) {
                out += '\n';
                lineLen = 0;
            }
            else if (lineLen > 0) {
                out += ' ';
                ++lineLen;
            }
            out += word;
            lineLen += word.size();
        }
        return out;
    }

} // namespace

Game::Game()
    : window_(sf::VideoMode(900, 650), "Fishing Game"),
    pond_(kPondCentre, kPondRadii),
    rod_(kRodBase),
    mouse_(450.f, 200.f) {
    window_.setFramerateLimit(60);
    rod_.setPlayer(&player_);
    loadFont();
    std::cout << "Fishing Game\n"
        << "  Click PLAY, then pick a spot on the map.\n"
        << "  Move the mouse to aim the rod.\n"
        << "  Ripples with a fish shadow pop up in the pond: click one to cast onto it.\n"
        << "  Hold the reel (right side) and move the mouse round and round it.\n"
        << "  When the fish runs, keep it inside the circle at the top using A and D.\n"
        << "  Right click gives up and reels the line in.\n"
        << "  Spend coins at the Tackle Shop on the map. In the fishing screen press 1 for a beer, 2 for a cigarette.\n"
        << "  Esc goes back a screen (fishing -> map -> title -> quit).\n";
}

void Game::loadFont() {
    // Optional: the game is fully playable without text, but menus and hints are nicer with it.
    const char* candidates[] = {
        "C:/Windows/Fonts/arial.ttf",
        "arial.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    };
    for (const char* path : candidates) {
        if (font_.loadFromFile(path)) {
            hasFont_ = true;
            return;
        }
    }
}

void Game::enterFishing(int locationIndex) {
    location_ = locationIndex;
    pond_ = Pond(kPondCentre, kPondRadii); // fresh pond each visit
    rod_.reset();
    shownCatches_ = -1; // forces the window title to refresh
    screen_ = Screen::Fishing;
}

void Game::leaveFishing() {
    rod_.reset();
    window_.setTitle("Fishing Game");
    screen_ = Screen::Map;
}

void Game::run() {
    sf::Clock clock;
    while (window_.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f; // avoid huge jumps after a window drag
        processEvents();
        update(dt);
        render();
    }
}

void Game::processEvents() {
    sf::Event event;
    while (window_.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window_.close();
        }
        else if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
            switch (screen_) {
            case Screen::Start:   window_.close(); break;
            case Screen::Map:     screen_ = Screen::Start; break;
            case Screen::Fishing: leaveFishing(); break;
            case Screen::Shop:    screen_ = Screen::Map; break;
            }
        }
        else if (event.type == sf::Event::KeyPressed && screen_ == Screen::Fishing &&
            (event.key.code == sf::Keyboard::Num1 || event.key.code == sf::Keyboard::Numpad1)) {
            rod_.useBeer();
        }
        else if (event.type == sf::Event::KeyPressed && screen_ == Screen::Fishing &&
            (event.key.code == sf::Keyboard::Num2 || event.key.code == sf::Keyboard::Numpad2)) {
            rod_.useCigarette();
        }
        else if (event.type == sf::Event::MouseButtonPressed) {
            const sf::Vector2f world = window_.mapPixelToCoords(
                sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            switch (screen_) {
            case Screen::Start:
                if (event.mouseButton.button == sf::Mouse::Left && start_.buttonHit(world)) {
                    screen_ = Screen::Map;
                }
                break;
            case Screen::Map:
                if (event.mouseButton.button == sf::Mouse::Left) {
                    const int index = map_.locationAt(world);
                    if (index >= 0) {
                        if (map_.location(index).isShop) {
                            shop_.enter();
                            screen_ = Screen::Shop;
                        }
                        else {
                            enterFishing(index); // every fishing spot goes to the pond for now
                        }
                    }
                }
                break;
            case Screen::Shop:
                if (event.mouseButton.button == sf::Mouse::Left) shop_.click(world, player_);
                break;
            case Screen::Fishing:
                if (event.mouseButton.button == sf::Mouse::Left) {
                    rod_.mousePressed(pond_, world);
                }
                else if (event.mouseButton.button == sf::Mouse::Right) {
                    rod_.cancel(pond_);
                }
                break;
            }
        }
        else if (event.type == sf::Event::MouseButtonReleased &&
            event.mouseButton.button == sf::Mouse::Left) {
            rod_.mouseReleased();
        }
        else if (event.type == sf::Event::LostFocus) {
            rod_.mouseReleased();
        }
    }
}

void Game::update(float dt) {
    mouse_ = window_.mapPixelToCoords(sf::Mouse::getPosition(window_));

    switch (screen_) {
    case Screen::Start:
        start_.update(dt);
        return;
    case Screen::Map:
        map_.update(dt, mouse_);
        return;
    case Screen::Shop:
        shop_.update(dt, mouse_);
        return;
    case Screen::Fishing:
        break;
    }

    float steer = 0.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Left)) steer -= 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) steer += 1.f;

    // Hold the rod still while spinning the reel or fighting a fish (it would swing around).
    if (rod_.state() != Rod::State::Spinning && rod_.state() != Rod::State::Fighting) rod_.aimAt(mouse_);
    rod_.setMouse(mouse_);
    rod_.setSteer(steer);
    rod_.update(dt, pond_);
    pond_.update(dt);

    if (rod_.catches() != shownCatches_ || rod_.escapes() != shownEscapes_) {
        shownCatches_ = rod_.catches();
        shownEscapes_ = rod_.escapes();
        window_.setTitle("Fishing Game - " + map_.location(location_).name +
            " - Caught: " + std::to_string(shownCatches_) +
            "  Escaped: " + std::to_string(shownEscapes_));
    }
}

void Game::drawScenery() {
    // Grass is the clear colour; add a dirt path and a wooden dock for the angler to stand on.
    sf::RectangleShape path(sf::Vector2f(900.f, 110.f));
    path.setPosition(0.f, 540.f);
    path.setFillColor(sf::Color(130, 110, 78));
    window_.draw(path);

    sf::RectangleShape dock(sf::Vector2f(150.f, 110.f));
    dock.setPosition(375.f, 540.f);
    dock.setFillColor(sf::Color(140, 100, 55));
    dock.setOutlineColor(sf::Color(90, 60, 30));
    dock.setOutlineThickness(3.f);
    window_.draw(dock);

    for (int i = 1; i < 6; ++i) { // plank lines
        sf::RectangleShape plank(sf::Vector2f(150.f, 2.f));
        plank.setPosition(375.f, 540.f + static_cast<float>(i) * 18.f);
        plank.setFillColor(sf::Color(90, 60, 30));
        window_.draw(plank);
    }
}

void Game::drawHud() {
    if (!hasFont_) return;

    auto drawText = [&](const std::string& str, float x, float y, unsigned size) {
        sf::Text text(str, font_, size);
        text.setPosition(x, y);
        text.setFillColor(sf::Color::White);
        text.setOutlineColor(sf::Color(0, 0, 0, 220));
        text.setOutlineThickness(2.f);
        window_.draw(text);
        };

    drawText(map_.location(location_).name, 16.f, 8.f, 18);

    const std::string hint = rod_.hint();
    if (!hint.empty()) drawText(wrapText(hint, 30), 16.f, 544.f, 18);

    drawText("Caught: " + std::to_string(rod_.catches()) +
        "   Escaped: " + std::to_string(rod_.escapes()) +
        "   Coins: " + std::to_string(rod_.coins()),
        16.f, 620.f, 18);

    drawText("Esc: back to map", 740.f, 626.f, 14);

    drawText(std::string("[1] Beer x") + std::to_string(player_.beer) + (rod_.beerActive() ? " (ON)" : ""),
        768.f, 8.f, 14);
    drawText(std::string("[2] Cigarette x") + std::to_string(player_.cigarettes) +
        (rod_.cigaretteActive() ? " (ON)" : ""),
        768.f, 26.f, 14);
}

void Game::render() {
    window_.clear(sf::Color(96, 150, 80));
    const sf::Font* font = hasFont_ ? &font_ : nullptr;

    switch (screen_) {
    case Screen::Start:
        start_.draw(window_, font);
        break;
    case Screen::Map:
        map_.draw(window_, font);
        break;
    case Screen::Shop:
        shop_.draw(window_, font, player_);
        break;
    case Screen::Fishing:
        pond_.draw(window_);
        drawScenery();
        rod_.draw(window_);
        drawHud();
        break;
    }
    window_.display();
}