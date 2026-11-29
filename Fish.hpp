#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <random>
#include <string>

// One hooked fish with randomly rolled stats. Small fish are far more common than big ones.
struct Fish {
    std::string name = "Fish";
    float size = 30.f;        // length in cm
    float weight = 0.5f;      // kg
    int value = 10;           // coins
    float difficulty = 0.f;   // 0 (easy) .. 1 (fights hard)
    sf::Color colour = sf::Color(235, 140, 50);
};

// baitLevel (0..5) shifts the odds towards bigger, more valuable fish.
inline Fish randomFish(std::mt19937& rng, float baitLevel = 0.f) {
    std::uniform_real_distribution<float> u(0.f, 1.f);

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

    const float t = std::pow(u(rng), 1.8f - 0.18f * baitLevel); // 0..1, skewed towards small
    const int tier = std::min(5, static_cast<int>(t * 6.f));

    Fish f;
    f.name = species[tier].name;
    f.colour = species[tier].colour;
    f.size = 12.f + t * 88.f;                                   // 12 .. 100 cm
    const float s = f.size / 10.f;
    f.weight = 0.012f * s * s * s * (0.85f + 0.3f * u(rng));    // roughly 0.02 .. 12 kg
    f.value = static_cast<int>((3.f + f.weight * 18.f + f.size * 0.4f) * (0.8f + 0.5f * u(rng)));
    f.difficulty = std::min(1.f, t * 0.85f + 0.15f * u(rng));
    return f;
}