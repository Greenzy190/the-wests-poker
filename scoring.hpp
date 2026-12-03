#pragma once

#include "card.hpp"
#include <vector>

struct ScoreBreakdown {
    HandEvalResult eval;
    bool consecutiveHandTriggered = false;
    bool faceCardsTriggered = false;
    int multiGain = 0;
    int projectedRoundMulti = 0;
    int preDoubleDownMult = 0;
    int finalMult = 0;
    int rawHandScore = 0;
    int finalHandScore = 0;

    bool doubleDownResolved = false;
    bool doubleDownWon = false;
    int doubleDownPenalty = 0;
};

// Resets per-round scoring/multi/wager state while preserving match inventory.
void resetScoringForRound(ScoringState& scoring);

// Counts face cards or higher (J, Q, K, A) in a played hand slice.
int countFaceOrHigher(const std::vector<Card>& cards);

// Previews score, Multi triggers, and Double Down projection without mutating GameState.
ScoreBreakdown previewScoreBreakdown(const GameState& state, const std::vector<Card>& selectedCards);

// Applies scoring, Multi stacking, and single-shot Double Down resolution on a played hand.
ScoreBreakdown resolvePlayedHandScore(GameState& state, const std::vector<Card>& selectedCards);

// Arms or disarms Double Down for the next played hand; returns false if unavailable.
bool toggleDoubleDown(GameState& state);
