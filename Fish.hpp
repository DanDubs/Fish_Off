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

    // t is "how big is this fish" from 0 to 1. Raising a 0..1 number to a power > 1
    // pushes it towards 0, so small fish are common. Better bait lowers the power,
    // which makes big fish more likely.
    const float t = std::pow(u(rng), 1.8f - 0.18f * baitLevel);
    const int tier = std::min(5, static_cast<int>(t * 6.f));  // which species (0..5)

    Fish f;
    f.name = species[tier].name;
    f.colour = species[tier].colour;
    f.size = 12.f + t * 88.f; // 12 .. 100 cm
    const float s = f.size / 10.f;
    f.weight = 0.012f * s * s * s * (0.85f + 0.3f * u(rng)); // weight grows with size cubed, +/- a bit of randomness
    f.value = static_cast<int>((3.f + f.weight * 18.f + f.size * 0.4f) * (0.8f + 0.5f * u(rng)));
    f.difficulty = std::min(1.f, t * 0.85f + 0.15f * u(rng)); // bigger fish fight harder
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