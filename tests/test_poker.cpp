#include "card.hpp"
#include "inventory.hpp"
#include "poker.hpp"

#include <cassert>
#include <iostream>
#include <random>
#include <set>
#include <utility>
#include <vector>

namespace {

Card makeCard(Rank r, Suit s, bool selected = false) {
    return Card{s, r, selected};
}

void testDeckAndRoundSetup() {
    auto deck = createStandardDeck();
    assert(deck.size() == 52);

    std::set<std::pair<int, int>> uniqueCards;
    for (const auto& c : deck) {
        uniqueCards.insert({static_cast<int>(c.suit), static_cast<int>(c.rank)});
    }
    assert(uniqueCards.size() == 52);

    GameState state;
    startRound(state, 1);
    assert(state.round == 1);
    assert(state.hand.size() == 8);
    assert(state.deck.size() == 44);
    assert(state.handsRemaining == GameState::INITIAL_HANDS);
    assert(state.discardsRemaining == GameState::INITIAL_DISCARDS);
    assert(state.targetScore == 300);
}

void testAllPokerHands() {
    // High Card: A♠, 9♦, 4♣ -> Ace (11) + base 5 = 16 * 1 = 16
    {
        auto res = evaluatePokerHand({
            makeCard(Rank::Ace, Suit::Spades),
            makeCard(Rank::Nine, Suit::Diamonds),
            makeCard(Rank::Four, Suit::Clubs)
        });
        assert(res.type == PokerHandType::HighCard);
        assert(res.baseChips == 5 && res.cardChips == 11 && res.mult == 1);
        assert(res.totalScore == 16);
    }

    // Pair: K♠, K♥, 5♦ -> (10 + 10 + 10) * 2 = 60
    {
        auto res = evaluatePokerHand({
            makeCard(Rank::King, Suit::Spades),
            makeCard(Rank::King, Suit::Hearts),
            makeCard(Rank::Five, Suit::Diamonds)
        });
        assert(res.type == PokerHandType::Pair);
        assert(res.totalChips == 30 && res.mult == 2 && res.totalScore == 60);
    }

    // Two Pair: Q♠, Q♣, 7♥, 7♦, 2♠ -> (20 + 10 + 10 + 7 + 7) * 2 = 108
    {
        auto res = evaluatePokerHand({
            makeCard(Rank::Queen, Suit::Spades),
            makeCard(Rank::Queen, Suit::Clubs),
            makeCard(Rank::Seven, Suit::Hearts),
            makeCard(Rank::Seven, Suit::Diamonds),
            makeCard(Rank::Two, Suit::Spades)
        });
        assert(res.type == PokerHandType::TwoPair);
        assert(res.totalChips == 54 && res.mult == 2 && res.totalScore == 108);
    }

    // Three of a Kind: J♠, J♥, J♦, 3♣ -> (30 + 30) * 3 = 180
    {
        auto res = evaluatePokerHand({
            makeCard(Rank::Jack, Suit::Spades),
            makeCard(Rank::Jack, Suit::Hearts),
            makeCard(Rank::Jack, Suit::Diamonds),
            makeCard(Rank::Three, Suit::Clubs)
        });
        assert(res.type == PokerHandType::ThreeOfAKind);
        assert(res.totalChips == 60 && res.mult == 3 && res.totalScore == 180);
    }

    // Wheel Straight: A-2-3-4-5 mixed suits -> (30 + 11+2+3+4+5) * 4 = 220
    {
        auto res = evaluatePokerHand({
            makeCard(Rank::Ace, Suit::Spades),
            makeCard(Rank::Two, Suit::Hearts),
            makeCard(Rank::Three, Suit::Diamonds),
            makeCard(Rank::Four, Suit::Clubs),
            makeCard(Rank::Five, Suit::Spades)
        });
        assert(res.type == PokerHandType::Straight);
        assert(res.totalChips == 55 && res.mult == 4 && res.totalScore == 220);
    }

    // Flush: 5 Hearts -> (35 + 2+5+7+9+10) * 4 = 68 * 4 = 272
    {
        auto res = evaluatePokerHand({
            makeCard(Rank::Two, Suit::Hearts),
            makeCard(Rank::Five, Suit::Hearts),
            makeCard(Rank::Seven, Suit::Hearts),
            makeCard(Rank::Nine, Suit::Hearts),
            makeCard(Rank::King, Suit::Hearts)
        });
        assert(res.type == PokerHandType::Flush);
        assert(res.totalChips == 68 && res.mult == 4 && res.totalScore == 272);
    }

    // Full House: 10,10,10, A,A -> (40 + 30 + 22) * 4 = 92 * 4 = 368
    {
        auto res = evaluatePokerHand({
            makeCard(Rank::Ten, Suit::Spades),
            makeCard(Rank::Ten, Suit::Hearts),
            makeCard(Rank::Ten, Suit::Clubs),
            makeCard(Rank::Ace, Suit::Diamonds),
            makeCard(Rank::Ace, Suit::Spades)
        });
        assert(res.type == PokerHandType::FullHouse);
        assert(res.totalChips == 92 && res.mult == 4 && res.totalScore == 368);
    }

    // Four of a Kind: 8,8,8,8,2 -> (60 + 32) * 7 = 92 * 7 = 644
    {
        auto res = evaluatePokerHand({
            makeCard(Rank::Eight, Suit::Spades),
            makeCard(Rank::Eight, Suit::Hearts),
            makeCard(Rank::Eight, Suit::Clubs),
            makeCard(Rank::Eight, Suit::Diamonds),
            makeCard(Rank::Two, Suit::Spades)
        });
        assert(res.type == PokerHandType::FourOfAKind);
        assert(res.totalChips == 92 && res.mult == 7 && res.totalScore == 644);
    }

    // Straight Flush: 10-J-Q-K-A Spades -> (100 + 10+10+10+10+11) * 8 = 151 * 8 = 1208
    {
        auto res = evaluatePokerHand({
            makeCard(Rank::Ten, Suit::Spades),
            makeCard(Rank::Jack, Suit::Spades),
            makeCard(Rank::Queen, Suit::Spades),
            makeCard(Rank::King, Suit::Spades),
            makeCard(Rank::Ace, Suit::Spades)
        });
        assert(res.type == PokerHandType::StraightFlush);
        assert(res.totalChips == 151 && res.mult == 8 && res.totalScore == 1208);
    }
}

void testRoundWinAndGameOver() {
    GameState state;
    startRound(state, 1);

    // Discard 2 cards
    state.hand[0].selected = true;
    state.hand[1].selected = true;
    assert(discardSelectedCards(state));
    assert(state.discardsRemaining == 2);
    assert(state.hand.size() == 8);
    assert(state.deck.size() == 42);

    // Force a Straight Flush in hand and play it to win Round 1
    state.hand = {
        makeCard(Rank::Ten, Suit::Clubs, true),
        makeCard(Rank::Jack, Suit::Clubs, true),
        makeCard(Rank::Queen, Suit::Clubs, true),
        makeCard(Rank::King, Suit::Clubs, true),
        makeCard(Rank::Ace, Suit::Clubs, true),
        makeCard(Rank::Two, Suit::Hearts, false),
        makeCard(Rank::Three, Suit::Hearts, false),
        makeCard(Rank::Four, Suit::Hearts, false)
    };
    assert(playSelectedHand(state));
    assert(state.phase == RoundPhase::RoundWon);
    assert(state.score >= state.targetScore);

    // Advance to Round 2 -> higher target & reward item preserved across rounds
    assert(state.hasRoundReward);
    assert(state.inventory.items.size() == 1);
    startRound(state, 2);
    assert(state.round == 2);
    assert(state.targetScore > 300);
    assert(state.inventory.items.size() == 1);

    // Run out of hands below target -> Game Over
    state.handsRemaining = 1;
    for (auto& c : state.hand) c.selected = false;
    state.hand[0] = makeCard(Rank::Two, Suit::Spades, true);
    assert(playSelectedHand(state));
    assert(state.handsRemaining == 0);
    assert(state.phase == RoundPhase::GameOver);
}

void testInventorySystem() {
    InventoryState inv;
    inv.resetForNewMatch();

    // Fist of Dollars! appears at most once per match
    assert(inv.grantItem(SpecialCardId::FistOfDollars));
    assert(!inv.canGrant(SpecialCardId::FistOfDollars));
    assert(!inv.grantItem(SpecialCardId::FistOfDollars));

    // Gold!!! and Thirsty Canteen appear at most twice per match
    assert(inv.grantItem(SpecialCardId::Gold));
    assert(inv.grantItem(SpecialCardId::Gold));
    assert(!inv.canGrant(SpecialCardId::Gold));

    assert(inv.grantItem(SpecialCardId::ThirstyCanteen));
    assert(inv.grantItem(SpecialCardId::ThirstyCanteen));
    assert(!inv.canGrant(SpecialCardId::ThirstyCanteen));

    // Max 5 inventory slots reached
    assert(inv.isFull());
    assert(!inv.grantItem(SpecialCardId::HighNoon));

    // Consuming a single-use item removes it from inventory
    assert(inv.consumeAt(0));
    assert(inv.items.size() == 4);
    assert(!inv.isFull());

    // Random grant still respects match appearance caps
    std::mt19937 rng(42);
    SpecialCardId granted = SpecialCardId::ICountTwo;
    assert(grantRandomSpecialCardWithRng(inv, rng, granted));
    assert(granted != SpecialCardId::FistOfDollars);
    assert(granted != SpecialCardId::Gold);
    assert(granted != SpecialCardId::ThirstyCanteen);
}

}  // namespace

int main() {
    testDeckAndRoundSetup();
    testAllPokerHands();
    testRoundWinAndGameOver();
    testInventorySystem();
    std::cout << "All poker logic tests passed!\n";
    return 0;
}
