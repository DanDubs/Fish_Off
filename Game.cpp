#include "Game.hpp"
#include "Util.hpp"

#include <iostream>
#include <string>
#include <cmath>

namespace {

    const sf::Vector2f kPondCentre(450.f, 255.f); // sets pond centre point
    const sf::Vector2f kPondRadii(340.f, 185.f); // sets pond size 
    const sf::Vector2f kRodBase(450.f, 590.f); // player rod base
    const sf::Vector2f kRivalBase(145.f, 70.f); // the rival's rod hand, on the north-west bank
    const float kMatchSeconds = 90.f; // timer
    const sf::FloatRect kBackButton(325.f, 440.f, 250.f, 56.f);

} // namespace

// Constructor
Game::Game()
    : window_(sf::VideoMode(900, 650), "Fishing Game"), // window size in pixels + title
    pond_(kPondCentre, kPondRadii),
    rod_(kRodBase),
    rival_(kRivalBase),
    mouse_(450.f, 200.f) {
    window_.setFramerateLimit(60); // cap at 60 frames per second
    rod_.setPlayer(&player_); // give the rod a pointer to the shared Player
    loadFont();
    // Print the controls to the console window.
    std::cout << "Fish Off\n"
        << "  Click PLAY, then pick a spot on the map.\n"
        << "  Move the mouse to aim the rod.\n"
        << "  Ripples with a fish shadow pop up in the pond: click one to cast onto it.\n"
        << "  Hold the reel (right side) and move the mouse about to wind it in.\n"
        << "  When the fish runs, keep it inside the circle at the top using A and D.\n"
        << "  Right click gives up and reels the line in.\n"
        << "  Spend coins at the Tackle Shop on the map. In the fishing screen press 1 for a beer, 2 for a cigarette.\n"
        << "  Esc goes back a screen (fishing -> map -> title -> quit).\n";
}

// Tries a few common font locations (Windows, Mac, Linux). Stops at the first that loads.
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

// Start fishing: new pond, reset both fishermen, switch to the Fishing screen.
void Game::enterFishing(int locationIndex) {
    location_ = locationIndex;

    const MapLocation& loc = map_.location(locationIndex); //the location's settings
    pond_ = Pond(loc.pondCentre, loc.pondRadii, loc.theme); // pond with this location's shape
    grass_ = loc.grass; // this locations background colour


    rod_.reset();
    rival_.reset();
    shownCatches_ = -1; // forces the window title to refresh
    timeLeft_ = kMatchSeconds;
    matchOver_ = false;
    startCoins_ = player_.coins;
    startRivalCoins_ = rival_.coins();
    screen_ = Screen::Fishing;
}

// Stop fishing: reset both fishermen, restore the title, go back to the map.
void Game::leaveFishing() {
    rod_.reset();
    rival_.reset();
    window_.setTitle("Fish Off");
    screen_ = Screen::Map;
}

// THE GAME LOOP. Runs ~60 times per second until the window closes.
void Game::run() {
    sf::Clock clock;
    while (window_.isOpen()) {
        float dt = clock.restart().asSeconds(); // seconds since the last frame
        if (dt > 0.05f) dt = 0.05f; // avoid huge jumps after a window drag
        processEvents(); // 1. read input
        update(dt); // 2. move things
        render(); // 3. draw things
    }
}

// Handles every event (click, key, close) that happened since the last frame.
void Game::processEvents() {
    sf::Event event;

    while (window_.pollEvent(event)) { // keeps going until the event queue is empty
        // Clicked the window's X button
        if (event.type == sf::Event::Closed) {
            window_.close();
        }

        // Escape goes back one screen: Fishing -> Map -> Start -> quit. Shop -> Map.
        else if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
            switch (screen_) {
            case Screen::Start: window_.close(); break;
            case Screen::Map: screen_ = Screen::Start; break;
            case Screen::Fishing: leaveFishing(); break;
            case Screen::Shop: screen_ = Screen::Map; break;
            }
        }

        // Key 1 (while fishing): use a beer
        else if (event.type == sf::Event::KeyPressed && screen_ == Screen::Fishing &&
            (event.key.code == sf::Keyboard::Num1 || event.key.code == sf::Keyboard::Numpad1)) {
            rod_.useBeer();
        }

        // Key 2 (while fishing): use a cigarette
        else if (event.type == sf::Event::KeyPressed && screen_ == Screen::Fishing &&
            (event.key.code == sf::Keyboard::Num2 || event.key.code == sf::Keyboard::Numpad2)) {
            rod_.useCigarette();
        }

        // A mouse button was pressed. What it does depends on the current screen.
        else if (event.type == sf::Event::MouseButtonPressed) {
            // Convert the click from window pixels to game coordinates.
            const sf::Vector2f world = window_.mapPixelToCoords(
                sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            switch (screen_) {

                // Title screen: clicking the button opens the map
            case Screen::Start:
                if (event.mouseButton.button == sf::Mouse::Left && start_.buttonHit(world)) {
                    screen_ = Screen::Map;
                }
                break;

                // Map screen: clicking a location opens the shop or a fishing spot
            case Screen::Map:
                if (event.mouseButton.button == sf::Mouse::Left) {
                    const int index = map_.locationAt(world); // -1 if the click missed every pin
                    if (index >= 0) {
                        if (map_.location(index).isShop) {
                            shop_.enter();
                            screen_ = Screen::Shop;
                        }
                        else {
                            enterFishing(index); // every fishing spot goes to the same pond for now
                        }
                    }
                }
                break;

                // Shop screen: left click tries to buy whatever is under the mouse
            case Screen::Shop:
                if (event.mouseButton.button == sf::Mouse::Left) shop_.click(world, player_);
                break;

                // Fishing screen: left click = cast / grab reel / reel in, right click = give up
            case Screen::Fishing:
                if (matchOver_) {
                    if (event.mouseButton.button == sf::Mouse::Left && kBackButton.contains(world)) leaveFishing();
                }
                else if (event.mouseButton.button == sf::Mouse::Left) {
                    rod_.mousePressed(pond_, world);
                }
                else if (event.mouseButton.button == sf::Mouse::Right) {
                    rod_.cancel(pond_);
                }
                break;
            }
        }
        // Left button released: let go of the reel
        else if (event.type == sf::Event::MouseButtonReleased &&
            event.mouseButton.button == sf::Mouse::Left) {
            rod_.mouseReleased();
        }
        // Window lost focus: also let go
        else if (event.type == sf::Event::LostFocus) {
            rod_.mouseReleased();
        }
    }
}

// Runs every frame. Menus just animate; the fishing screen updates everything.
void Game::update(float dt) {
    mouse_ = window_.mapPixelToCoords(sf::Mouse::getPosition(window_)); // where the mouse is right now

    switch (screen_) {
    case Screen::Start:
        start_.update(dt);
        return; // nothing else to do on this screen
    case Screen::Map:
        map_.update(dt, mouse_);
        return;
    case Screen::Shop:
        shop_.update(dt, mouse_);
        return;
    case Screen::Fishing:
        break; // carry on to the fishing code below
    }

    // The match clock. Once it's over, everything on the fishing screen freezes.
    if (matchOver_) return;
    timeLeft_ -= dt;
    if (timeLeft_ <= 0.f) {
        timeLeft_ = 0.f;
        matchOver_ = true;
        rod_.reset();   // drop any fight in progress
        rival_.reset();
        return;
    }

    // A / D (or the arrow keys) give -1, 0 or +1 for the fish-run circle.
    float steer = 0.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Left)) steer -= 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) steer += 1.f;

    // Hold the rod still while spinning the reel or fighting a fish (it would swing around).
    if (rod_.state() != Rod::State::Spinning && rod_.state() != Rod::State::Fighting) rod_.aimAt(mouse_);
    rod_.setMouse(mouse_);
    rod_.setSteer(steer);
    rod_.update(dt, pond_); // the player
    rival_.update(dt, pond_); // the computer fisherman
    pond_.update(dt); // water, ripples, fish spots

    // The window title shows the score. Only rebuild it when the numbers actually change.
    if (rod_.catches() != shownCatches_ || rod_.escapes() != shownEscapes_) {
        shownCatches_ = rod_.catches();
        shownEscapes_ = rod_.escapes();
        window_.setTitle("Fishing Game - " + map_.location(location_).name +
            " - Caught: " + std::to_string(shownCatches_) +
            "  Escaped: " + std::to_string(shownEscapes_));
    }
}

// Grass is the clear colour; add a dirt path and a wooden dock for the fisherman to stand on.
void Game::drawScenery() {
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

    for (int i = 1; i < 6; ++i) { //plank lines
        sf::RectangleShape plank(sf::Vector2f(150.f, 2.f));
        plank.setPosition(375.f, 540.f + static_cast<float>(i) * 18.f);
        plank.setFillColor(sf::Color(90, 60, 30));
        window_.draw(plank);
    }
}

// All the text on the fishing screen. Skipped completely if no font was found.
void Game::drawHud() {
    if (!hasFont_) return;

    // A small helper function so each line of text is one short call.
    auto drawText = [&](const std::string& str, float x, float y, unsigned size) {
        sf::Text text(str, font_, size);
        text.setPosition(x, y);
        text.setFillColor(sf::Color::White);
        text.setOutlineColor(sf::Color(0, 0, 0, 220)); // dark outline so it's readable on any background
        text.setOutlineThickness(2.f);
        window_.draw(text);
        };

    // Top right: rival's stats and location name
    drawText("Rival caught: " + std::to_string(rival_.catches()), 768.f, 52.f, 14);
    drawText("Rival coins: " + std::to_string(rival_.coins()), 768.f, 70.f, 14);
    drawText(map_.location(location_).name, 768.f, 90.f, 14);

    // Top right: the match clock (m:ss)
    const int secs = static_cast<int>(std::ceil(timeLeft_));
    drawText("Time: " + std::to_string(secs / 60) + ":" + (secs % 60 < 10 ? "0" : "") + std::to_string(secs % 60),
        768.f, 112.f, 18);

    // Bottom left: hint
    const std::string hint = rod_.hint();
    if (!hint.empty()) drawText(util::wrapText(hint, 30), 16.f, 544.f, 18);

    // Bottom left: your score
    drawText("Caught: " + std::to_string(rod_.catches()) +
        "   Escaped: " + std::to_string(rod_.escapes()) +
        "   Coins: " + std::to_string(rod_.coins()),
        16.f, 620.f, 18);

    drawText("Esc: back to map", 740.f, 626.f, 14);

    // Top right: boosters and how many you have. "(ON)" appears while one is active.
    drawText(std::string("[1] Beer x") + std::to_string(player_.beer) + (rod_.beerActive() ? " (ON)" : ""),
        768.f, 8.f, 14);
    drawText(std::string("[2] Cigarette x") + std::to_string(player_.cigarettes) +
        (rod_.cigaretteActive() ? " (ON)" : ""),
        768.f, 26.f, 14);
}

// Draw the current screen. Order inside each screen matters: later things draw on top.
void Game::render() {
    window_.clear(screen_ == Screen::Fishing ? grass_ : sf::Color(96, 150, 80));
    const sf::Font* font = hasFont_ ? &font_ : nullptr; // nullptr = "no font" (the draw code checks for this)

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
        pond_.draw(window_); // water first (bottom layer)
        drawScenery(); // path + dock
        rival_.draw(window_, font);
        pond_.draw(window_);
        drawScenery();
        rival_.draw(window_, font);
        pond_.drawOverlay(window_); //fog / cherry tree
        rod_.draw(window_);
        drawHud();
        drawHud(); // text on top of everything
        if (matchOver_) drawMatchOver();
        break;
        rod_.draw(window_); // your rod on top of the water
        drawHud(); // text on top of everything
        break;
    }
    window_.display(); // show the finished frame on screen
}

// Dark overlay with the result. Coins earned THIS match decide the winner.
void Game::drawMatchOver() {
    sf::RectangleShape shade(sf::Vector2f(900.f, 650.f));
    shade.setFillColor(sf::Color(0, 0, 0, 170));
    window_.draw(shade);
    if (!hasFont_) return;

    // Draws a line of text centred on the middle of the window.
    auto drawCentred = [&](const std::string& str, float y, unsigned size) {
        sf::Text text(str, font_, size);
        text.setFillColor(sf::Color::White);
        text.setOutlineColor(sf::Color(0, 0, 0, 220));
        text.setOutlineThickness(2.f);
        const sf::FloatRect b = text.getLocalBounds();
        text.setPosition(std::floor(450.f - b.width * 0.5f - b.left), y);
        window_.draw(text);
        };

    const int you = player_.coins - startCoins_;
    const int rival = rival_.coins() - startRivalCoins_;
    const std::string result = you > rival ? "You win!" : (you < rival ? "Rival wins!" : "It's a draw!");

    drawCentred("Time's up!", 150.f, 64);
    drawCentred(result, 245.f, 44);
    drawCentred("You earned: " + std::to_string(you) + " coins", 325.f, 24);
    drawCentred("Rival earned: " + std::to_string(rival) + " coins", 360.f, 24);
    // The back button. It lights up when the mouse is over it.
    const bool hover = kBackButton.contains(mouse_);
    sf::RectangleShape button(sf::Vector2f(kBackButton.width, kBackButton.height));
    button.setPosition(kBackButton.left, kBackButton.top);
    button.setFillColor(hover ? sf::Color(255, 195, 70) : sf::Color(240, 170, 40));
    button.setOutlineColor(sf::Color(120, 80, 10));
    button.setOutlineThickness(4.f);
    window_.draw(button);

    // Same text style as the other labels, but dark so it shows on the orange
    sf::Text label("Back to map", font_, 28);
    label.setFillColor(sf::Color(60, 35, 5));
    const sf::FloatRect b = label.getLocalBounds();
    label.setPosition(std::floor(kBackButton.left + kBackButton.width * 0.5f - b.width * 0.5f - b.left),
                     std::floor(kBackButton.top + kBackButton.height * 0.5f - b.height * 0.5f - b.top));
    window_.draw(label);
}