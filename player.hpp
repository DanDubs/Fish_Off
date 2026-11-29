#pragma once

// Everything the player owns. Lives in Game and is shared by the shop and the rod.
constexpr int kMaxUpgradeLevel = 5;

struct Player {
    int coins = 0;

    // Upgrades (0 .. kMaxUpgradeLevel)
    int lineLevel = 0;  // stronger line: fish pull the meter back slower
    int rodLevel = 0;   // better rod: reel faster, shorter fights
    int baitLevel = 0;  // better bait: bigger, more valuable fish

    // Single-use boosters
    int beer = 0;
    int cigarettes = 0;
};
