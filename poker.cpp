#include "poker.hpp"
#include "scoring.hpp"

#include <algorithm>
#include <array>
#include <map>
#include <random>

namespace {

struct HandBaseStats {
    const char* name;
    int baseChips;
    int mult;
};

HandBaseStats baseStatsForHand(PokerHandType type) {
    switch (type) {
        case PokerHandType::HighCard:      return {"High Card", 5, 1};
        case PokerHandType::Pair:          return {"Pair", 10, 2};
        case PokerHandType::TwoPair:       return {"Two Pair", 20, 2};
        case PokerHandType::ThreeOfAKind:  return {"Three of a Kind", 30, 3};
        case PokerHandType::Straight:      return {"Straight", 30, 4};
        case PokerHandType::Flush:         return {"Flush", 35, 4};
        case PokerHandType::FullHouse:     return {"Full House", 40, 4};
        case PokerHandType::FourOfAKind:   return {"Four of a Kind", 60, 7};
        case PokerHandType::StraightFlush: return {"Straight Flush", 100, 8};
        case PokerHandType::None:
        default:                           return {"Select Cards", 0, 0};
    }
}

bool checkStraight(const std::vector<Card>& cards) {
    if (cards.size() != 5) {
        return false;
    }
    std::array<int, 5> ranks{};
    for (size_t i = 0; i < 5; ++i) {
        ranks[i] = static_cast<int>(cards[i].rank);
    }
    std::sort(ranks.begin(), ranks.end());

    for (size_t i = 1; i < 5; ++i) {
        if (ranks[i] == ranks[i - 1]) {
            return false;
        }
    }
    if (ranks[4] - ranks[0] == 4) {
        return true;
    }
    // Ace-low wheel straight: A-2-3-4-5
    return ranks == std::array<int, 5>{2, 3, 4, 5, 14};
}

bool checkFlush(const std::vector<Card>& cards) {
    if (cards.size() != 5) {
        return false;
    }
    const Suit first = cards[0].suit;
    return std::all_of(cards.begin(), cards.end(), [first](const Card& c) {
        return c.suit == first;
    });
}

std::mt19937& globalRng() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    return gen;
}

void removeSelectedCards(std::vector<Card>& hand) {
    hand.erase(
        std::remove_if(hand.begin(), hand.end(), [](const Card& c) { return c.selected; }),
        hand.end());
}

}  // namespace

std::vector<Card> createStandardDeck() {
    std::vector<Card> deck;
    deck.reserve(52);
    for (int s = 0; s < 4; ++s) {
        for (int r = 2; r <= 14; ++r) {
            deck.push_back(Card{static_cast<Suit>(s), static_cast<Rank>(r), false});
        }
    }
    return deck;
}

void shuffleDeck(std::vector<Card>& deck) {
    std::shuffle(deck.begin(), deck.end(), globalRng());
}

int cardChipValue(const Card& card) {
    int r = static_cast<int>(card.rank);
    if (r <= 10) {
        return r;
    }
    if (r <= 13) {
        return 10;
    }
    return 11;
}

std::string rankLabel(Rank rank) {
    switch (rank) {
        case Rank::Jack:  return "J";
        case Rank::Queen: return "Q";
        case Rank::King:  return "K";
        case Rank::Ace:   return "A";
        default:          return std::to_string(static_cast<int>(rank));
    }
}

std::string suitName(Suit suit) {
    switch (suit) {
        case Suit::Spades:   return "Spades";
        case Suit::Hearts:   return "Hearts";
        case Suit::Clubs:    return "Clubs";
        case Suit::Diamonds: return "Diamonds";
    }
    return "";
}

bool isRedSuit(Suit suit) {
    return suit == Suit::Hearts || suit == Suit::Diamonds;
}

HandEvalResult evaluatePokerHand(const std::vector<Card>& cards) {
    HandEvalResult result;
    if (cards.empty() || cards.size() > static_cast<size_t>(GameState::MAX_SELECTED)) {
        return result;
    }

    std::map<int, std::vector<int>> rankToIndices;
    for (size_t i = 0; i < cards.size(); ++i) {
        rankToIndices[static_cast<int>(cards[i].rank)].push_back(static_cast<int>(i));
    }

    struct RankGroup {
        int count;
        int rank;
        std::vector<int> indices;
    };
    std::vector<RankGroup> groups;
    groups.reserve(rankToIndices.size());
    for (auto& kv : rankToIndices) {
        groups.push_back(RankGroup{static_cast<int>(kv.second.size()), kv.first, kv.second});
    }
    std::sort(groups.begin(), groups.end(), [](const RankGroup& a, const RankGroup& b) {
        if (a.count != b.count) {
            return a.count > b.count;
        }
        return a.rank > b.rank;
    });

    const bool isFlush = checkFlush(cards);
    const bool isStraight = checkStraight(cards);

    if (isFlush && isStraight) {
        result.type = PokerHandType::StraightFlush;
    } else if (groups[0].count == 4) {
        result.type = PokerHandType::FourOfAKind;
    } else if (groups[0].count == 3 && groups.size() >= 2 && groups[1].count == 2) {
        result.type = PokerHandType::FullHouse;
    } else if (isFlush) {
        result.type = PokerHandType::Flush;
    } else if (isStraight) {
        result.type = PokerHandType::Straight;
    } else if (groups[0].count == 3) {
        result.type = PokerHandType::ThreeOfAKind;
    } else if (groups[0].count == 2 && groups.size() >= 2 && groups[1].count == 2) {
        result.type = PokerHandType::TwoPair;
    } else if (groups[0].count == 2) {
        result.type = PokerHandType::Pair;
    } else {
        result.type = PokerHandType::HighCard;
    }

    // Identify which cards score in this hand.
    if (result.type == PokerHandType::StraightFlush ||
        result.type == PokerHandType::FullHouse ||
        result.type == PokerHandType::Flush ||
        result.type == PokerHandType::Straight) {
        for (size_t i = 0; i < cards.size(); ++i) {
            result.scoringIndices.push_back(static_cast<int>(i));
        }
    } else if (result.type == PokerHandType::TwoPair) {
        result.scoringIndices.insert(
            result.scoringIndices.end(), groups[0].indices.begin(), groups[0].indices.end());
        result.scoringIndices.insert(
            result.scoringIndices.end(), groups[1].indices.begin(), groups[1].indices.end());
    } else if (result.type == PokerHandType::FourOfAKind ||
               result.type == PokerHandType::ThreeOfAKind ||
               result.type == PokerHandType::Pair) {
        result.scoringIndices = groups[0].indices;
    } else {
        // High Card: single highest-ranked card
        result.scoringIndices.push_back(groups[0].indices[0]);
    }

    const HandBaseStats stats = baseStatsForHand(result.type);
    result.name = stats.name;
    result.baseChips = stats.baseChips;
    result.mult = stats.mult;

    for (int idx : result.scoringIndices) {
        result.cardChips += cardChipValue(cards[idx]);
    }
    result.totalChips = result.baseChips + result.cardChips;
    result.totalScore = result.totalChips * result.mult;

    return result;
}

void sortHand(std::vector<Card>& hand, bool byRank) {
    std::sort(hand.begin(), hand.end(), [byRank](const Card& a, const Card& b) {
        if (byRank) {
            if (a.rank != b.rank) {
                return static_cast<int>(a.rank) > static_cast<int>(b.rank);
            }
            return static_cast<int>(a.suit) < static_cast<int>(b.suit);
        } else {
            if (a.suit != b.suit) {
                return static_cast<int>(a.suit) < static_cast<int>(b.suit);
            }
            return static_cast<int>(a.rank) > static_cast<int>(b.rank);
        }
    });
}

int targetForRound(int round) {
    if (round <= 1) return 300;
    if (round == 2) return 400;
    if (round == 3) return 525;
    if (round == 4) return 675;
    return 675 + (round - 4) * 175;
}

void replenishHand(GameState& state) {
    while (static_cast<int>(state.hand.size()) < GameState::MAX_HAND_SIZE && !state.deck.empty()) {
        Card c = state.deck.back();
        c.selected = false;
        state.deck.pop_back();
        state.hand.push_back(c);
    }
    sortHand(state.hand, state.sortByRank);
}

void startNewMatch(GameState& state) {
    state.matchDeck = createStandardDeck();
    state.inventory.resetForNewMatch();
    state.hasRoundReward = false;
    startRound(state, 1);
}

void startRound(GameState& state, int roundNumber) {
    if (state.matchDeck.empty()) {
        state.matchDeck = createStandardDeck();
    }
    state.round = roundNumber;
    state.score = 0;
    state.targetScore = targetForRound(roundNumber);
    state.handsRemaining = GameState::INITIAL_HANDS;
    state.discardsRemaining = GameState::INITIAL_DISCARDS;
    state.phase = RoundPhase::Playing;
    state.hasRoundReward = false;
    state.lastActionBanner.clear();
    state.bannerTimer = 0.0f;
    resetScoringForRound(state.scoring);

    state.deck = state.matchDeck;
    for (Card& c : state.deck) {
        c.selected = false;
    }
    shuffleDeck(state.deck);
    state.hand.clear();
    replenishHand(state);
}

int countSelected(const GameState& state) {
    int count = 0;
    for (const Card& c : state.hand) {
        if (c.selected) {
            ++count;
        }
    }
    return count;
}

bool playSelectedHand(GameState& state) {
    if (state.phase != RoundPhase::Playing || state.handsRemaining <= 0) {
        return false;
    }

    std::vector<Card> selected;
    for (const Card& c : state.hand) {
        if (c.selected) {
            selected.push_back(c);
        }
    }
    if (selected.empty() || static_cast<int>(selected.size()) > GameState::MAX_SELECTED) {
        return false;
    }

    ScoreBreakdown breakdown = resolvePlayedHandScore(state, selected);
    --state.handsRemaining;

    if (breakdown.doubleDownResolved) {
        if (breakdown.doubleDownWon) {
            state.lastActionBanner = "DOUBLE DOWN WON! +" + std::to_string(breakdown.finalHandScore) + " pts";
        } else {
            state.lastActionBanner = "DOUBLE DOWN LOST! -" + std::to_string(breakdown.doubleDownPenalty) + " pts";
        }
    } else {
        std::string multiNote = (breakdown.multiGain > 0)
                                    ? (" (+" + std::to_string(breakdown.multiGain) + " Multi!)")
                                    : "";
        state.lastActionBanner = breakdown.eval.name + "  +" + std::to_string(breakdown.finalHandScore) + " pts" + multiNote;
    }
    state.bannerTimer = 2.8f;

    removeSelectedCards(state.hand);
    replenishHand(state);

    if (state.score >= state.targetScore) {
        state.phase = RoundPhase::RoundWon;
        SpecialCardId rewardId = SpecialCardId::ICountTwo;
        state.hasRoundReward = grantRandomSpecialCard(state.inventory, rewardId);
        if (state.hasRoundReward) {
            state.lastRoundReward = rewardId;
        }
    } else if (state.handsRemaining <= 0) {
        state.phase = RoundPhase::GameOver;
    }

    return true;
}

bool discardSelectedCards(GameState& state) {
    if (state.phase != RoundPhase::Playing || state.discardsRemaining <= 0) {
        return false;
    }
    const int selectedCount = countSelected(state);
    if (selectedCount <= 0 || selectedCount > GameState::MAX_SELECTED) {
        return false;
    }

    removeSelectedCards(state.hand);
    --state.discardsRemaining;
    replenishHand(state);

    state.lastActionBanner = "Discarded " + std::to_string(selectedCount) +
                             (selectedCount == 1 ? " card" : " cards");
    state.bannerTimer = 1.6f;
    return true;
}
