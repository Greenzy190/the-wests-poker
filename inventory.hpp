#pragma once

#include <array>
#include <random>
#include <string>
#include <vector>

enum class SpecialCardId {
    ICountTwo = 0,
    HighNoon,
    ThirstyCanteen,
    CrossedPaths,
    EyeTarget,
    Gold,
    FistOfDollars,
    Count
};

enum class ItemRarity {
    Standard = 0,
    Legendary
};

enum class ItemActivation {
    Consumable = 0,
    Passive
};

struct SpecialCardDef {
    SpecialCardId id;
    const char* name;
    const char* description;
    const char* conditionText;
    ItemRarity rarity;
    ItemActivation activation;
    int maxUsesPerItem;
    int maxAppearancesPerMatch;  // 0 = unlimited
};

struct InventoryItem {
    SpecialCardId id;
    int usesRemaining = 1;
};

struct InventoryState {
    static constexpr int MAX_SLOTS = 5;

    std::vector<InventoryItem> items;
    std::array<int, static_cast<std::size_t>(SpecialCardId::Count)> matchAppearances{};
    int selectedSlot = -1;

    void resetForNewMatch();
    bool isFull() const;
    bool canGrant(SpecialCardId id) const;
    bool grantItem(SpecialCardId id);
    int findFirstIndex(SpecialCardId id) const;
    bool hasItem(SpecialCardId id) const;
    bool consumeAt(int index);
};

// Returns static metadata definition for a special card ID.
const SpecialCardDef& getSpecialCardDef(SpecialCardId id);

// Grants one random eligible special card; returns true and sets outId if granted.
bool grantRandomSpecialCard(InventoryState& inventory, SpecialCardId& outId);
bool grantRandomSpecialCardWithRng(InventoryState& inventory, std::mt19937& rng, SpecialCardId& outId);
