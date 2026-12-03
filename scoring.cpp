#include "scoring.hpp"
#include "poker.hpp"

#include <algorithm>
#include <cmath>

void resetScoringForRound(ScoringState& scoring) {
    scoring.roundMultiBonus = 0;
    scoring.nextHandBonusMult = 0;
    scoring.nextHandMultMultiplier = 1;
    scoring.iCountTwoBonus = 0;
    scoring.lastPlayedHandType = PokerHandType::None;
    scoring.previousHandValue = 0;
    scoring.hasPreviousHand = false;
    scoring.doubleDownArmed = false;
    scoring.doubleDownResolving = false;
}

int countFaceOrHigher(const std::vector<Card>& cards) {
    int count = 0;
    for (const Card& c : cards) {
        if (static_cast<int>(c.rank) >= static_cast<int>(Rank::Jack)) {
            ++count;
        }
    }
    return count;
}

ScoreBreakdown previewScoreBreakdown(const GameState& state, const std::vector<Card>& selectedCards) {
    ScoreBreakdown out;
    out.eval = evaluatePokerHand(selectedCards);
    if (out.eval.type == PokerHandType::None) {
        out.projectedRoundMulti = state.scoring.roundMultiBonus;
        out.finalMult = std::max(1, state.scoring.roundMultiBonus + state.scoring.nextHandBonusMult);
        return out;
    }

    if (state.scoring.lastPlayedHandType != PokerHandType::None &&
        out.eval.type == state.scoring.lastPlayedHandType) {
        out.consecutiveHandTriggered = true;
        out.multiGain += 1;
    }

    if (countFaceOrHigher(selectedCards) >= 3) {
        out.faceCardsTriggered = true;
        out.multiGain += 1;
    }

    out.projectedRoundMulti = state.scoring.roundMultiBonus + out.multiGain;
    int basePlusBonuses = out.eval.mult + out.projectedRoundMulti + state.scoring.nextHandBonusMult;
    out.preDoubleDownMult = basePlusBonuses * std::max(1, state.scoring.nextHandMultMultiplier);

    out.rawHandScore = out.eval.totalChips * out.preDoubleDownMult + state.scoring.iCountTwoBonus;

    if (state.scoring.doubleDownArmed) {
        out.doubleDownWon = (out.rawHandScore >= state.scoring.previousHandValue);
        out.finalMult = out.doubleDownWon ? (out.preDoubleDownMult * 2) : out.preDoubleDownMult;
        out.finalHandScore = out.doubleDownWon
                                 ? (out.eval.totalChips * out.finalMult + state.scoring.iCountTwoBonus)
                                 : 0;
        if (!out.doubleDownWon) {
            out.doubleDownPenalty = (state.score > 0)
                                        ? static_cast<int>(std::lround(static_cast<double>(state.score) * 0.15))
                                        : static_cast<int>(std::lround(static_cast<double>(out.rawHandScore) * 0.15));
        }
    } else {
        out.finalMult = out.preDoubleDownMult;
        out.finalHandScore = out.rawHandScore;
    }

    return out;
}

ScoreBreakdown resolvePlayedHandScore(GameState& state, const std::vector<Card>& selectedCards) {
    ScoreBreakdown res = previewScoreBreakdown(state, selectedCards);
    if (res.eval.type == PokerHandType::None) {
        return res;
    }

    // Stack Multi for the current round
    state.scoring.roundMultiBonus += res.multiGain;
    state.scoring.lastPlayedHandType = res.eval.type;

    // Consume one-hand modifiers
    state.scoring.nextHandBonusMult = 0;
    state.scoring.nextHandMultMultiplier = 1;
    state.scoring.iCountTwoBonus = 0;

    if (state.scoring.doubleDownArmed && !state.scoring.doubleDownResolving) {
        state.scoring.doubleDownResolving = true;
        res.doubleDownResolved = true;

        if (res.doubleDownWon) {
            state.score += res.finalHandScore;
            state.scoring.previousHandValue = res.finalHandScore;
        } else {
            state.score = std::max(0, state.score - res.doubleDownPenalty);
            state.scoring.previousHandValue = res.rawHandScore;
        }

        state.scoring.doubleDownArmed = false;
        state.scoring.doubleDownResolving = false;
    } else {
        state.score += res.finalHandScore;
        state.scoring.previousHandValue = res.finalHandScore;
    }

    state.scoring.hasPreviousHand = true;
    return res;
}

bool toggleDoubleDown(GameState& state) {
    if (state.phase != RoundPhase::Playing || state.handsRemaining <= 0) {
        return false;
    }
    if (!state.scoring.hasPreviousHand) {
        state.lastActionBanner = "Play 1 hand before Double Down!";
        state.bannerTimer = 2.0f;
        return false;
    }
    state.scoring.doubleDownArmed = !state.scoring.doubleDownArmed;
    state.lastActionBanner = state.scoring.doubleDownArmed
                                 ? ("DOUBLE DOWN ARMED! Beat " + std::to_string(state.scoring.previousHandValue))
                                 : "Double Down wager cancelled";
    state.bannerTimer = 2.0f;
    return true;
}
