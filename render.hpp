#pragma once

#include "card.hpp"
#include "raylib.h"
#include <cstddef>

struct UiState {
    int hoveredCardIndex = -1;
    bool showHandGuide = false;
};

namespace ui {

constexpr int SCREEN_WIDTH = 1000;
constexpr int SCREEN_HEIGHT = 700;

Rectangle cardRect(std::size_t index, std::size_t handSize, bool selected, bool hovered);

Rectangle playButtonRect();
Rectangle discardButtonRect();
Rectangle clearButtonRect();
Rectangle sortRankButtonRect();
Rectangle sortSuitButtonRect();
Rectangle guideButtonRect();
Rectangle overlayActionButtonRect();

void drawGame(const GameState& state, const HandEvalResult& previewEval, const UiState& uiState);

}  // namespace ui
