#pragma once
#include <SFML/Graphics.hpp>
#include <string>

#include "Pond.hpp"
#include "Rod.hpp"
#include "Player.hpp"
#include "Screens.hpp"
#include "Shop.hpp"

class Game {
public:
    Game();
    void run();

private:
    enum class Screen { Start, Map, Fishing, Shop };

    void processEvents();
    void update(float dt);
    void render();
    void drawScenery();
    void drawHud();
    void loadFont();

    void enterFishing(int locationIndex);
    void leaveFishing();

    sf::RenderWindow window_;
    Pond pond_;
    Rod rod_;
    StartScreen start_;
    MapScreen map_;
    ShopScreen shop_;
    Player player_;
    Screen screen_ = Screen::Start;
    int location_ = 0;
    sf::Vector2f mouse_;
    sf::Font font_;
    bool hasFont_ = false;
    int shownCatches_ = -1;
    int shownEscapes_ = -1;
};