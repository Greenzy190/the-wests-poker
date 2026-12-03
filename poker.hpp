#pragma once

#include "card.hpp"
#include <string>
#include <vector>

// Returns a standard 52-card deck in deterministic order.
std::vector<Card> createStandardDeck();

// Shuffles the given deck using a random generator.
void shuffleDeck(std::vector<Card>& deck);

// Returns the chip value contributed by a scoring card (2-10 face, J/Q/K=10, A=11).
int cardChipValue(const Card& card);

// Returns short label for a rank ("2".."10", "J", "Q", "K", "A").
std::string rankLabel(Rank rank);

// Returns human-readable name for a suit.
std::string suitName(Suit suit);

// Returns true for red suits (Hearts, Diamonds).
bool isRedSuit(Suit suit);

// Evaluates 1..5 selected cards, identifying the highest poker hand and its score.
HandEvalResult evaluatePokerHand(const std::vector<Card>& cards);

// Sorts the player's hand by rank (descending) or suit (grouped, then rank descending).
void sortHand(std::vector<Card>& hand, bool byRank);

// Computes target score for a given 1-based round number.
int targetForRound(int round);

// Starts a brand-new match: resets master 52-card deck, inventory, and starts Round 1.
void startNewMatch(GameState& state);

// Initializes or advances to the specified round: shuffles matchDeck, resets hands/discards, deals 8 cards.
void startRound(GameState& state, int roundNumber);

// Draws cards from deck until hand reaches MAX_HAND_SIZE or deck is empty.
void replenishHand(GameState& state);

// Returns number of currently selected cards in hand.
int countSelected(const GameState& state);

// Plays currently selected cards (1..5), updates score/hands, replenishes hand, and updates phase.
// Returns true if a hand was played.
bool playSelectedHand(GameState& state);

// Discards currently selected cards (1..5), decrements discards, and replenishes hand.
// Returns true if cards were discarded.
bool discardSelectedCards(GameState& state);
