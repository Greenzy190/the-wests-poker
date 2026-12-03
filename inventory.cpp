#include "inventory.hpp"

#include <array>

namespace {

constexpr std::array<SpecialCardDef, static_cast<std::size_t>(SpecialCardId::Count)> kCardCatalog = {{
    {
        SpecialCardId::ICountTwo,
        "I COUNT TWO!",
        "Combines the value of your previous played hand with your next hand.",
        "Active: Use after playing at least one hand.",
        ItemRarity::Standard,
        ItemActivation::Consumable,
        1,
        0
    },
    {
        SpecialCardId::HighNoon,
        "HIGH-NOON",
        "Increases every card's suit by one level (Clubs -> Diamonds -> Hearts -> Spades). Persists all match.",
        "Active: Upgrades all cards in hand and deck.",
        ItemRarity::Standard,
        ItemActivation::Consumable,
        1,
        0
    },
    {
        SpecialCardId::ThirstyCanteen,
        "THIRSTY CANTEEN",
        "Grants +1 additional hand and +8 Multi to your next played hand. Stacks.",
        "Active: Max 2 appearances per match.",
        ItemRarity::Standard,
        ItemActivation::Consumable,
        1,
        2
    },
    {
        SpecialCardId::CrossedPaths,
        "CROSSED PATHS",
        "Sacrifice 2 face cards (J, Q, K) from your current hand to gain +10 Multi for this round.",
        "Active: Requires at least 2 face cards in hand.",
        ItemRarity::Standard,
        ItemActivation::Consumable,
        1,
        0
    },
    {
        SpecialCardId::EyeTarget,
        "EYE-TARGET",
        "Reshuffles your current hand into the deck, draws randomly from the full deck, and lets you keep up to 3 cards.",
        "Active: Consumed upon confirmation.",
        ItemRarity::Standard,
        ItemActivation::Consumable,
        1,
        0
    },
    {
        SpecialCardId::Gold,
        "GOLD!!!",
        "Auto-activates when you would otherwise lose, granting 1 Redemption Hand drawn from the full deck. Interacts with Fist of Dollars!.",
        "Passive: Max 2 activations per match.",
        ItemRarity::Legendary,
        ItemActivation::Passive,
        1,
        2
    },
    {
        SpecialCardId::FistOfDollars,
        "FIST OF DOLLARS!",
        "Duel a random dealer hand from the remaining deck. Win for x45 Multi and 1 card of your choosing. Combines with GOLD!!!.",
        "Active: Max 1 appearance per match.",
        ItemRarity::Legendary,
        ItemActivation::Consumable,
        1,
        1
    }
}};

std::mt19937& inventoryRng() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    return gen;
}

}  // namespace

const SpecialCardDef& getSpecialCardDef(SpecialCardId id) {
    return kCardCatalog[static_cast<std::size_t>(id)];
}

void InventoryState::resetForNewMatch() {
    items.clear();
    matchAppearances.fill(0);
    selectedSlot = -1;
}

bool InventoryState::isFull() const {
    return static_cast<int>(items.size()) >= MAX_SLOTS;
}

bool InventoryState::canGrant(SpecialCardId id) const {
    if (isFull()) {
        return false;
    }
    const SpecialCardDef& def = getSpecialCardDef(id);
    if (def.maxAppearancesPerMatch > 0 &&
        matchAppearances[static_cast<std::size_t>(id)] >= def.maxAppearancesPerMatch) {
        return false;
    }
    return true;
}

bool InventoryState::grantItem(SpecialCardId id) {
    if (!canGrant(id)) {
        return false;
    }
    const SpecialCardDef& def = getSpecialCardDef(id);
    items.push_back(InventoryItem{id, def.maxUsesPerItem});
    ++matchAppearances[static_cast<std::size_t>(id)];
    return true;
}

int InventoryState::findFirstIndex(SpecialCardId id) const {
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (items[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool InventoryState::hasItem(SpecialCardId id) const {
    return findFirstIndex(id) >= 0;
}

bool InventoryState::consumeAt(int index) {
    if (index < 0 || index >= static_cast<int>(items.size())) {
        return false;
    }
    InventoryItem& item = items[static_cast<std::size_t>(index)];
    --item.usesRemaining;
    if (item.usesRemaining <= 0) {
        items.erase(items.begin() + index);
        if (selectedSlot == index) {
            selectedSlot = -1;
        } else if (selectedSlot > index) {
            --selectedSlot;
        }
    }
    return true;
}

bool grantRandomSpecialCardWithRng(InventoryState& inventory, std::mt19937& rng, SpecialCardId& outId) {
    if (inventory.isFull()) {
        return false;
    }
    std::vector<SpecialCardId> pool;
    for (int i = 0; i < static_cast<int>(SpecialCardId::Count); ++i) {
        SpecialCardId id = static_cast<SpecialCardId>(i);
        if (inventory.canGrant(id)) {
            pool.push_back(id);
        }
    }
    if (pool.empty()) {
        return false;
    }
    std::uniform_int_distribution<std::size_t> dist(0, pool.size() - 1);
    outId = pool[dist(rng)];
    return inventory.grantItem(outId);
}

bool grantRandomSpecialCard(InventoryState& inventory, SpecialCardId& outId) {
    return grantRandomSpecialCardWithRng(inventory, inventoryRng(), outId);
}
