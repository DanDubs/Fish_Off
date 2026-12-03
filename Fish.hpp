#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <random>
#include <string>
#include <vector>

// One hooked fish, with randomly rolled stats. Small fish are far more common than big ones.
struct Fish {
    std::string name = "Fish";
    float size = 30.f; // length in cm
    float weight = 0.5f; // kg
    int value = 10; // coins you get for catching it
    float difficulty = 0.f; // 0 (easy) ... 1 (fights hard)
    sf::Color colour = sf::Color(235, 140, 50);
};

// Rolls a random fish. baitLevel (0..5) shifts the odds towards bigger, more valuable fish.
inline Fish randomFish(std::mt19937& rng, float baitLevel = 0.f) {
    std::uniform_real_distribution<float> u(0.f, 1.f); // gives random floats between 0 and 1

    // The six species, from smallest to biggest.
    struct Species {
        const char* name;
        sf::Color colour;
    };
    static const Species species[] = {
        { "Minnow", sf::Color(170, 190, 200) },
        { "Perch", sf::Color(150, 175, 70) },
        { "Bream", sf::Color(215, 170, 70) },
        { "Trout", sf::Color(220, 130, 110) },
        { "Pike", sf::Color(90, 150, 90) },
        { "Giant Carp", sf::Color(235, 120, 40) },
    };

    // Roll a number from 0 to 1, then add a little for each bait level. A higher roll means a bigger fish.
    const float roll = u(rng) + 0.04f * baitLevel; 

    int tier;
    if (roll < 0.40f) tier = 0; // Minnow (40%)
    else if (roll < 0.65f) tier = 1; // Perch (25%)
    else if (roll < 0.82f) tier = 2; // Bream (17%)
    else if (roll < 0.92f) tier = 3; // Trout (10%)
    else if (roll < 0.97f) tier = 4;  // Pike (5%)
    else tier = 5; // Giant Carp (3%)

    // Every stat is just the tier times a number.
    Fish f;
    f.name = species[tier].name;
    f.colour = species[tier].colour;
    f.size = 15.f + tier * 15.f;      // 15, 30, 45, 60, 75, 90 cm
    f.weight = f.size * 0.02f;        // 0.3 kg ... 1.8 kg
    f.value = 5 + tier * 10;          // 5, 15, 25, 35, 45, 55 coins
    f.difficulty = tier / 5.f;        // 0.0 (easy) ... 1.0 (hard)
    return f;
}

// There is always one run between 0.30 and 0.55, and a 50% chance of a second one later.
inline std::vector<float> rollRunMarks(std::mt19937& rng) {
    std::uniform_real_distribution<float> u(0.f, 1.f);
    std::vector<float> marks;
    const float first = 0.3f + 0.25f * u(rng);
    marks.push_back(first);
    if (u(rng) < 0.5f) {
        // second run is at least 0.25 above the first, and at most 0.85
        marks.push_back((first + 0.25f) + (0.85f - (first + 0.25f)) * u(rng));
    }
    return marks;
}