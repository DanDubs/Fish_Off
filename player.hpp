#pragma once

// Everything the player owns.
// (which spends/gives things) and the Rod (which reads upgrades) point at it.

// Each upgrade can be bought up to this many times.
constexpr int kMaxUpgradeLevel = 5;

struct Player {
    int coins = 0; // money, earned by catching fish, spent in the shop

    // Permanent upgrades, each from 0  to kMaxUpgradeLevel
    int lineLevel = 0; // stronger line: fish pull the meter back more slowly
    int rodLevel = 0; // better rod: you reel faster and fish runs are shorter
    int baitLevel = 0; // better bait: bigger, more valuable fish bite

    // Single-use boosters
    int beer = 0; // reel faster
    int cigarettes = 0;// fish escapes slower, bigger circle in the fish run
};