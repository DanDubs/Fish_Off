#pragma once
#include <SFML/Graphics.hpp>
#include <string>

#include "Pond.hpp"
#include "Rival.hpp"
#include "Rod.hpp"
#include "Player.hpp"
#include "Screens.hpp"
#include "Shop.hpp"

// The Game class owns everything and runs the main loop:
// run() -> every frame: processEvents() -> update(dt) -> render()
class Game {
public:
    Game();
    void run(); // the game loop; returns when the window is closed

private:
    // Which page the player is on. Only one is active at a time.
    enum class Screen { Start, Map, Fishing, Shop };

    void processEvents(); // handle clicks and key presses
    void update(float dt); // move/animate everything by dt seconds
    void render(); // draw the current screen
    void drawScenery(); // dirt path and dock on the fishing screen
    void drawHud(); // text on the fishing screen (score, hints, items)
    void loadFont();
    void drawMatchOver();

    void enterFishing(int locationIndex);
    void leaveFishing();

    //Things the game owns 
    sf::RenderWindow window_;
    Pond pond_;
    Rod rod_; // the player
    Rival rival_; // the computer fisherman
    StartScreen start_;
    MapScreen map_;
    ShopScreen shop_;
    Player player_; // coins + upgrades, shared with the rod and the shop
    Screen screen_ = Screen::Start; // we begin on the title page
    int location_ = 0; // which map location we are fishing at
    sf::Color grass_ = sf::Color(96, 150, 80);
    sf::Vector2f mouse_;
    sf::Font font_;
    bool hasFont_ = false; // false if no font file was found
    int shownCatches_ = -1; // last values put in the window title (to know when to refresh it)
    int shownEscapes_ = -1;
    float timeLeft_ = 0.f; // seconds left in the match
    bool matchOver_ = false; // true once the clock hits zero
    int startCoins_ = 0; // coins at the start of the match, so we can see what you earned
    int startRivalCoins_ = 0;
};