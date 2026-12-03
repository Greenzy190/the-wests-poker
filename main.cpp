#include "card.hpp"
#include "poker.hpp"
#include "scoring.hpp"
#include "render.hpp"
#include "raylib.h"

#include <vector>

namespace {

std::vector<Card> collectSelectedCards(const GameState& state) {
    std::vector<Card> selected;
    for (const Card& c : state.hand) {
        if (c.selected) {
            selected.push_back(c);
        }
    }
    return selected;
}

void clearSelection(GameState& state) {
    for (Card& c : state.hand) {
        c.selected = false;
    }
}

void updatePlayingInput(GameState& state, UiState& uiState) {
    Vector2 mouse = GetMousePosition();
    bool leftClicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool rightClicked = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);

    if (leftClicked && CheckCollisionPointRec(mouse, ui::guideButtonRect())) {
        uiState.showHandGuide = !uiState.showHandGuide;
        return;
    }

    if (uiState.showHandGuide) {
        if (leftClicked || rightClicked) {
            uiState.showHandGuide = false;
        }
        uiState.hoveredCardIndex = -1;
        uiState.hoveredItemSlot = -1;
        return;
    }

    // Inventory hover detection
    uiState.hoveredItemSlot = -1;
    for (int i = 0; i < static_cast<int>(state.inventory.items.size()); ++i) {
        if (CheckCollisionPointRec(mouse, ui::inventorySlotRect(i))) {
            uiState.hoveredItemSlot = i;
            break;
        }
    }

    // Card hover detection using current animated card rectangle
    uiState.hoveredCardIndex = -1;
    for (int i = static_cast<int>(state.hand.size()) - 1; i >= 0; --i) {
        float lift = (i < static_cast<int>(uiState.cardLift.size()))
                         ? uiState.cardLift[static_cast<std::size_t>(i)]
                         : 0.0f;
        Rectangle r = ui::cardRect(static_cast<std::size_t>(i), state.hand.size(), lift);
        if (CheckCollisionPointRec(mouse, r)) {
            uiState.hoveredCardIndex = i;
            break;
        }
    }

    if (rightClicked) {
        clearSelection(state);
        state.inventory.selectedSlot = -1;
    }

    if (!leftClicked) {
        return;
    }

    if (uiState.hoveredItemSlot >= 0) {
        state.inventory.selectedSlot = (state.inventory.selectedSlot == uiState.hoveredItemSlot)
                                           ? -1
                                           : uiState.hoveredItemSlot;
        return;
    }

    if (state.inventory.selectedSlot >= 0) {
        if (CheckCollisionPointRec(mouse, ui::inventoryInspectorRect(state.inventory.selectedSlot))) {
            return;
        }
        state.inventory.selectedSlot = -1;
    }

    if (uiState.hoveredCardIndex >= 0) {
        Card& card = state.hand[static_cast<std::size_t>(uiState.hoveredCardIndex)];
        if (card.selected) {
            card.selected = false;
        } else if (countSelected(state) < GameState::MAX_SELECTED) {
            card.selected = true;
        }
        return;
    }

    if (CheckCollisionPointRec(mouse, ui::playButtonRect())) {
        playSelectedHand(state);
    } else if (CheckCollisionPointRec(mouse, ui::discardButtonRect())) {
        discardSelectedCards(state);
    } else if (CheckCollisionPointRec(mouse, ui::clearButtonRect())) {
        clearSelection(state);
    } else if (CheckCollisionPointRec(mouse, ui::sortRankButtonRect())) {
        state.sortByRank = true;
        sortHand(state.hand, true);
    } else if (CheckCollisionPointRec(mouse, ui::sortSuitButtonRect())) {
        state.sortByRank = false;
        sortHand(state.hand, false);
    } else if (CheckCollisionPointRec(mouse, ui::doubleDownButtonRect())) {
        toggleDoubleDown(state);
    }
}

}  // namespace

int main() {
    InitWindow(ui::SCREEN_WIDTH, ui::SCREEN_HEIGHT, "The West's Poker");
    SetTargetFPS(60);

    GameState state;
    UiState uiState;
    startNewMatch(state);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (state.bannerTimer > 0.0f) {
            state.bannerTimer -= dt;
            if (state.bannerTimer < 0.0f) {
                state.bannerTimer = 0.0f;
            }
        }

        if (state.phase == RoundPhase::Playing) {
            updatePlayingInput(state, uiState);
        } else {
            uiState.hoveredCardIndex = -1;
            uiState.hoveredItemSlot = -1;
            uiState.showHandGuide = false;
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                CheckCollisionPointRec(GetMousePosition(), ui::overlayActionButtonRect())) {
                if (state.phase == RoundPhase::RoundWon) {
                    startRound(state, state.round + 1);
                } else {
                    startNewMatch(state);
                }
            }
        }

        ui::updateAnimations(state, uiState, dt);

        std::vector<Card> selected = collectSelectedCards(state);
        ScoreBreakdown previewScore = previewScoreBreakdown(state, selected);

        BeginDrawing();
        ui::drawGame(state, previewScore, uiState);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
