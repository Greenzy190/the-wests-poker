#pragma once

#include "card.hpp"
#include "scoring.hpp"
#include "raylib.h"
#include <array>
#include <cstddef>

struct UiState {
    int hoveredCardIndex = -1;
    int hoveredItemSlot = -1;
    bool showHandGuide = false;
    std::array<float, GameState::MAX_HAND_SIZE> cardLift{};
};

namespace ui {

constexpr int SCREEN_WIDTH = 1200;
constexpr int SCREEN_HEIGHT = 720;

// Updates smooth UI animations (e.g. card hover/selection lift).
void updateAnimations(const GameState& state, UiState& uiState, float dt);

// Hitbox and layout rectangles
Rectangle cardRect(std::size_t index, std::size_t handSize, float liftOffset);
Rectangle inventorySlotRect(int slotIndex);
Rectangle inventoryInspectorRect(int slotIndex);
Rectangle useItemButtonRect(int slotIndex);

Rectangle playButtonRect();
Rectangle discardButtonRect();
Rectangle clearButtonRect();
Rectangle sortRankButtonRect();
Rectangle sortSuitButtonRect();
Rectangle guideButtonRect();
Rectangle doubleDownButtonRect();
Rectangle overlayActionButtonRect();

void drawGame(const GameState& state, const ScoreBreakdown& previewScore, const UiState& uiState);

}  // namespace ui
