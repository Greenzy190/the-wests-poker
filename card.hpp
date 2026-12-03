#pragma once

#include "inventory.hpp"
#include <string>
#include <vector>

enum class Suit {
    Spades = 0,
    Hearts = 1,
    Clubs = 2,
    Diamonds = 3
};

enum class Rank {
    Two = 2,
    Three = 3,
    Four = 4,
    Five = 5,
    Six = 6,
    Seven = 7,
    Eight = 8,
    Nine = 9,
    Ten = 10,
    Jack = 11,
    Queen = 12,
    King = 13,
    Ace = 14
};

struct Card {
    Suit suit;
    Rank rank;
    bool selected = false;
};

enum class PokerHandType {
    None = 0,
    HighCard,
    Pair,
    TwoPair,
    ThreeOfAKind,
    Straight,
    Flush,
    FullHouse,
    FourOfAKind,
    StraightFlush
};

struct HandEvalResult {
    PokerHandType type = PokerHandType::None;
    std::string name = "Select Cards";
    int baseChips = 0;
    int cardChips = 0;
    int totalChips = 0;
    int mult = 0;
    int totalScore = 0;
    std::vector<int> scoringIndices;  // Indices into the evaluated selected-cards slice
};

enum class RoundPhase {
    Playing,
    RoundWon,
    GameOver
};

struct ScoringState {
    int roundMultiBonus = 0;         // Stacks within the current round, resets on next round
    int nextHandBonusMult = 0;       // One-hand additive mult bonus (e.g. Thirsty Canteen)
    int nextHandMultMultiplier = 1;  // One-hand multiplicative mult bonus (e.g. Fist of Dollars!)
    int iCountTwoBonus = 0;          // Carried score from previous hand (I Count Two!)

    PokerHandType lastPlayedHandType = PokerHandType::None;
    int previousHandValue = 0;
    bool hasPreviousHand = false;

    bool doubleDownArmed = false;
    bool doubleDownResolving = false;
};

struct GameState {
    static constexpr int MAX_HAND_SIZE = 8;
    static constexpr int MAX_SELECTED = 5;
    static constexpr int INITIAL_HANDS = 4;
    static constexpr int INITIAL_DISCARDS = 3;

    std::vector<Card> matchDeck;  // Master deck persisting across rounds in a match
    std::vector<Card> deck;
    std::vector<Card> hand;

    InventoryState inventory;
    ScoringState scoring;
    bool hasRoundReward = false;
    SpecialCardId lastRoundReward = SpecialCardId::ICountTwo;

    int round = 1;
    int score = 0;
    int targetScore = 300;
    int handsRemaining = INITIAL_HANDS;
    int discardsRemaining = INITIAL_DISCARDS;

    RoundPhase phase = RoundPhase::Playing;

    std::string lastActionBanner;
    float bannerTimer = 0.0f;
    bool sortByRank = true;
};
