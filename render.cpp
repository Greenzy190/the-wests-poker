#include "render.hpp"
#include "poker.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace ui {

namespace {

// Palette inspired by Red Dead Redemption 2 & aged saloon wood/parchment
const Color COL_WOOD_DARK     = {29, 17, 10, 255};
const Color COL_WOOD_MID      = {52, 30, 17, 255};
const Color COL_WOOD_LIGHT    = {74, 44, 25, 255};
const Color COL_WOOD_GRAIN    = {38, 22, 13, 180};

const Color COL_FELT_DARK     = {20, 44, 31, 255};
const Color COL_FELT_INNER    = {26, 56, 39, 255};

const Color COL_PANEL_BG      = {24, 16, 12, 245};
const Color COL_PANEL_INSET   = {37, 25, 18, 255};

const Color COL_BRASS         = {194, 148, 68, 255};
const Color COL_BRASS_BRIGHT  = {235, 191, 96, 255};
const Color COL_BRASS_DIM     = {120, 90, 43, 255};

const Color COL_PARCHMENT     = {238, 224, 195, 255};
const Color COL_PARCHMENT_MID = {222, 203, 165, 255};
const Color COL_PARCHMENT_INK = {44, 31, 21, 255};
const Color COL_PARCHMENT_DIM = {138, 114, 80, 255};

const Color COL_CRIMSON       = {152, 38, 34, 255};
const Color COL_CRIMSON_DARK  = {102, 24, 22, 255};
const Color COL_CHIPS_BLUE    = {52, 106, 124, 255};
const Color COL_GREEN_BTN     = {45, 96, 58, 255};
const Color COL_GREEN_HOVER   = {60, 122, 74, 255};
const Color COL_RED_BTN       = {132, 38, 34, 255};
const Color COL_RED_HOVER     = {164, 50, 44, 255};

const Color COL_INK_BLACK     = {28, 24, 21, 255};
const Color COL_INK_RED       = {148, 28, 28, 255};

constexpr float CARD_W = 80.0f;
constexpr float CARD_H = 122.0f;
constexpr float CARD_GAP = 6.0f;
constexpr float TABLE_X = 256.0f;
constexpr float TABLE_W = 716.0f;

void drawTriCCW(Vector2 a, Vector2 b, Vector2 c, Color color) {
    // In screen coordinates (+Y down), CCW requires negative 2D cross product.
    float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (cross > 0.0f) {
        DrawTriangle(a, c, b, color);
    } else {
        DrawTriangle(a, b, c, color);
    }
}

void drawCenteredText(const std::string& text, float centerX, float y, int fontSize, Color color) {
    int width = MeasureText(text.c_str(), fontSize);
    DrawText(text.c_str(), static_cast<int>(centerX - width * 0.5f), static_cast<int>(y), fontSize, color);
}

void drawSuitIcon(Suit suit, float cx, float cy, float size, Color color) {
    switch (suit) {
        case Suit::Hearts: {
            float r = size * 0.28f;
            DrawCircle(static_cast<int>(cx - r * 0.92f), static_cast<int>(cy - r * 0.45f), r, color);
            DrawCircle(static_cast<int>(cx + r * 0.92f), static_cast<int>(cy - r * 0.45f), r, color);
            drawTriCCW(
                {cx - r * 1.85f, cy - r * 0.2f},
                {cx + r * 1.85f, cy - r * 0.2f},
                {cx, cy + size * 0.54f},
                color);
            break;
        }
        case Suit::Diamonds: {
            float hw = size * 0.44f;
            float hh = size * 0.56f;
            drawTriCCW({cx, cy - hh}, {cx + hw, cy}, {cx - hw, cy}, color);
            drawTriCCW({cx - hw, cy}, {cx + hw, cy}, {cx, cy + hh}, color);
            break;
        }
        case Suit::Spades: {
            float r = size * 0.26f;
            drawTriCCW(
                {cx, cy - size * 0.56f},
                {cx + r * 1.82f, cy + r * 0.22f},
                {cx - r * 1.82f, cy + r * 0.22f},
                color);
            DrawCircle(static_cast<int>(cx - r * 0.88f), static_cast<int>(cy + r * 0.38f), r, color);
            DrawCircle(static_cast<int>(cx + r * 0.88f), static_cast<int>(cy + r * 0.38f), r, color);
            drawTriCCW(
                {cx, cy + r * 0.2f},
                {cx + size * 0.20f, cy + size * 0.56f},
                {cx - size * 0.20f, cy + size * 0.56f},
                color);
            break;
        }
        case Suit::Clubs: {
            float r = size * 0.25f;
            DrawCircle(static_cast<int>(cx), static_cast<int>(cy - r * 1.05f), r, color);
            DrawCircle(static_cast<int>(cx - r * 1.0f), static_cast<int>(cy + r * 0.35f), r, color);
            DrawCircle(static_cast<int>(cx + r * 1.0f), static_cast<int>(cy + r * 0.35f), r, color);
            DrawCircle(static_cast<int>(cx), static_cast<int>(cy + r * 0.1f), r * 0.55f, color);
            drawTriCCW(
                {cx, cy + r * 0.15f},
                {cx + size * 0.20f, cy + size * 0.56f},
                {cx - size * 0.20f, cy + size * 0.56f},
                color);
            break;
        }
    }
}

void drawCowboyKingArt(Rectangle artBox, Color suitColor) {
    float cx = artBox.x + artBox.width * 0.5f;
    float cy = artBox.y + artBox.height * 0.5f;

    // Ornate backdrop & crossed frontier line
    DrawRectangleRec(artBox, Color{226, 209, 174, 255});
    DrawRectangleLinesEx(artBox, 1.0f, COL_PARCHMENT_DIM);

    // Coat & shoulders
    Color coatColor = {54, 36, 25, 255};
    drawTriCCW({cx - 21, artBox.y + artBox.height - 2},
               {cx + 21, artBox.y + artBox.height - 2},
               {cx, cy + 8},
               coatColor);

    // Crimson outlaw neckerchief
    drawTriCCW({cx - 10, cy + 12}, {cx + 10, cy + 12}, {cx, cy + 25}, COL_CRIMSON);

    // Face
    Color skin = {216, 173, 134, 255};
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy + 1), 11.5f, skin);

    // Beard & handlebar mustache
    Color hair = {45, 29, 20, 255};
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy + 6.5f), 8.5f, hair);
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy + 1.5f), 8.5f, skin);
    DrawRectangle(static_cast<int>(cx - 9), static_cast<int>(cy + 3), 18, 4, hair);
    DrawRectangle(static_cast<int>(cx - 5), static_cast<int>(cy + 7), 10, 5, hair);

    // Stern eyes
    DrawCircle(static_cast<int>(cx - 4), static_cast<int>(cy - 1), 1.5f, COL_INK_BLACK);
    DrawCircle(static_cast<int>(cx + 4), static_cast<int>(cy - 1), 1.5f, COL_INK_BLACK);

    // Cowboy Stetson hat
    Color hatColor = {68, 40, 22, 255};
    DrawRectangleRounded(Rectangle{cx - 12, cy - 24, 24, 16}, 0.35f, 6, hatColor);
    DrawRectangle(static_cast<int>(cx - 12), static_cast<int>(cy - 12), 24, 3, COL_BRASS);
    // Wide curved brim
    DrawRectangleRounded(Rectangle{cx - 22, cy - 10, 44, 5.5f}, 0.8f, 6, hatColor);

    // Sheriff / King star badge on lapel
    DrawPoly(Vector2{cx + 11, cy + 22}, 5, 4.5f, -90.0f, COL_BRASS_BRIGHT);
    DrawCircleLines(static_cast<int>(cx + 11), static_cast<int>(cy + 22), 4.5f, suitColor);
}

void drawSaloonQueenArt(Rectangle artBox, Color suitColor) {
    float cx = artBox.x + artBox.width * 0.5f;
    float cy = artBox.y + artBox.height * 0.5f;

    DrawRectangleRec(artBox, Color{229, 213, 181, 255});
    DrawRectangleLinesEx(artBox, 1.0f, COL_PARCHMENT_DIM);

    // Velvet frontier bodice
    Color bodice = {74, 28, 38, 255};
    drawTriCCW({cx - 20, artBox.y + artBox.height - 2},
               {cx + 20, artBox.y + artBox.height - 2},
               {cx, cy + 9},
               bodice);

    // Curled hair behind face
    Color hair = {58, 34, 22, 255};
    DrawCircle(static_cast<int>(cx - 9), static_cast<int>(cy + 2), 6.5f, hair);
    DrawCircle(static_cast<int>(cx + 9), static_cast<int>(cy + 2), 6.5f, hair);

    // Face
    Color skin = {230, 192, 160, 255};
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy + 1), 10.5f, skin);

    // Eyes & crimson lips
    DrawCircle(static_cast<int>(cx - 3.8f), static_cast<int>(cy - 1), 1.4f, COL_INK_BLACK);
    DrawCircle(static_cast<int>(cx + 3.8f), static_cast<int>(cy - 1), 1.4f, COL_INK_BLACK);
    DrawRectangle(static_cast<int>(cx - 3), static_cast<int>(cy + 5), 6, 2, COL_CRIMSON);

    // Gold cameo necklace
    DrawLineEx({cx - 7, cy + 12}, {cx, cy + 16}, 1.5f, COL_BRASS);
    DrawLineEx({cx + 7, cy + 12}, {cx, cy + 16}, 1.5f, COL_BRASS);
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy + 17), 3.0f, suitColor);

    // Victorian wide plumed hat
    Color hat = {92, 26, 36, 255};
    DrawRectangleRounded(Rectangle{cx - 11, cy - 21, 22, 12}, 0.4f, 6, hat);
    DrawRectangleRounded(Rectangle{cx - 20, cy - 11, 40, 5}, 0.8f, 6, hat);
    // Feather plume
    DrawCircle(static_cast<int>(cx + 10), static_cast<int>(cy - 20), 4.5f, COL_PARCHMENT);
    DrawCircle(static_cast<int>(cx + 15), static_cast<int>(cy - 17), 3.5f, COL_BRASS_BRIGHT);
}

void drawGunslingerJackArt(Rectangle artBox, Color suitColor) {
    float cx = artBox.x + artBox.width * 0.5f;
    float cy = artBox.y + artBox.height * 0.5f;

    DrawRectangleRec(artBox, Color{224, 207, 172, 255});
    DrawRectangleLinesEx(artBox, 1.0f, COL_PARCHMENT_DIM);

    // Duster coat shoulders
    Color duster = {62, 48, 36, 255};
    drawTriCCW({cx - 20, artBox.y + artBox.height - 2},
               {cx + 20, artBox.y + artBox.height - 2},
               {cx, cy + 9},
               duster);

    // Face
    Color skin = {221, 179, 141, 255};
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy), 10.5f, skin);

    // Outlaw bandana mask over lower face
    drawTriCCW({cx - 10.5f, cy + 2}, {cx + 10.5f, cy + 2}, {cx, cy + 16}, COL_CRIMSON);
    DrawLineEx({cx - 10, cy + 2}, {cx + 10, cy + 2}, 1.5f, COL_BRASS_DIM);

    // Sharp eyes
    DrawCircle(static_cast<int>(cx - 4), static_cast<int>(cy - 2.5f), 1.5f, COL_INK_BLACK);
    DrawCircle(static_cast<int>(cx + 4), static_cast<int>(cy - 2.5f), 1.5f, COL_INK_BLACK);

    // Tilted gambler hat
    Color gamblerHat = {42, 34, 29, 255};
    DrawRectangleRounded(Rectangle{cx - 11, cy - 22, 22, 13}, 0.25f, 4, gamblerHat);
    DrawRectangle(static_cast<int>(cx - 11), static_cast<int>(cy - 12), 22, 2, Color{178, 170, 156, 255});
    DrawRectangleRounded(Rectangle{cx - 19, cy - 10, 38, 4.5f}, 0.7f, 6, gamblerHat);

    // Small suit emblem on corner of coat
    drawSuitIcon(Suit::Spades, cx - 12, cy + 22, 6.0f, suitColor);
}

void drawPipGrid(Rank rank, Suit suit, Rectangle artBox, Color suitColor) {
    int count = static_cast<int>(rank);
    float left = artBox.x + 12.0f;
    float right = artBox.x + artBox.width - 12.0f;
    float midX = artBox.x + artBox.width * 0.5f;

    float top = artBox.y + 11.0f;
    float bot = artBox.y + artBox.height - 11.0f;
    float midY = artBox.y + artBox.height * 0.5f;
    float q1 = top + (bot - top) * 0.33f;
    float q3 = top + (bot - top) * 0.67f;

    float pipSize = 9.5f;

    auto pip = [&](float x, float y) {
        drawSuitIcon(suit, x, y, pipSize, suitColor);
    };

    switch (count) {
        case 2:
            pip(midX, top + 4);
            pip(midX, bot - 4);
            break;
        case 3:
            pip(midX, top + 2);
            pip(midX, midY);
            pip(midX, bot - 2);
            break;
        case 4:
            pip(left, top + 3);
            pip(right, top + 3);
            pip(left, bot - 3);
            pip(right, bot - 3);
            break;
        case 5:
            pip(left, top + 3);
            pip(right, top + 3);
            pip(midX, midY);
            pip(left, bot - 3);
            pip(right, bot - 3);
            break;
        case 6:
            pip(left, top + 2);
            pip(right, top + 2);
            pip(left, midY);
            pip(right, midY);
            pip(left, bot - 2);
            pip(right, bot - 2);
            break;
        case 7:
            pip(left, top + 2);
            pip(right, top + 2);
            pip(midX, (top + midY) * 0.5f);
            pip(left, midY);
            pip(right, midY);
            pip(left, bot - 2);
            pip(right, bot - 2);
            break;
        case 8:
            pip(left, top + 2);
            pip(right, top + 2);
            pip(midX, (top + midY) * 0.5f);
            pip(left, midY);
            pip(right, midY);
            pip(midX, (midY + bot) * 0.5f);
            pip(left, bot - 2);
            pip(right, bot - 2);
            break;
        case 9:
            pip(left, top);
            pip(right, top);
            pip(left, q1);
            pip(right, q1);
            pip(midX, midY);
            pip(left, q3);
            pip(right, q3);
            pip(left, bot);
            pip(right, bot);
            break;
        case 10:
            pip(left, top);
            pip(right, top);
            pip(midX, (top + q1) * 0.5f + 2);
            pip(left, q1);
            pip(right, q1);
            pip(left, q3);
            pip(right, q3);
            pip(midX, (q3 + bot) * 0.5f - 2);
            pip(left, bot);
            pip(right, bot);
            break;
        default:
            break;
    }
}

void drawPlayingCard(const Card& card, Rectangle rect, bool hovered) {
    // Drop shadow on table
    Rectangle shadow = {rect.x + 3.0f, rect.y + 6.0f, rect.width, rect.height};
    DrawRectangleRounded(shadow, 0.12f, 8, Color{0, 0, 0, 115});

    // Card base (aged parchment)
    Color bg = card.selected ? Color{247, 236, 209, 255} : COL_PARCHMENT;
    DrawRectangleRounded(rect, 0.12f, 8, bg);

    // Subtle aged inner tone
    Rectangle inner = {rect.x + 4, rect.y + 4, rect.width - 8, rect.height - 8};
    DrawRectangleRounded(inner, 0.09f, 6, COL_PARCHMENT_MID);

    // Card border (bright gold when selected, warm highlight when hovered)
    Color borderCol = COL_PARCHMENT_DIM;
    float borderThick = 1.6f;
    if (card.selected) {
        borderCol = COL_BRASS_BRIGHT;
        borderThick = 3.0f;
    } else if (hovered) {
        borderCol = COL_BRASS;
        borderThick = 2.4f;
    }
    DrawRectangleRoundedLinesEx(rect, 0.12f, 8, borderThick, borderCol);

    Color suitColor = isRedSuit(card.suit) ? COL_INK_RED : COL_INK_BLACK;
    std::string rStr = rankLabel(card.rank);

    // Top-left corner rank & mini suit
    int cornerFont = (card.rank == Rank::Ten) ? 14 : 16;
    DrawText(rStr.c_str(), static_cast<int>(rect.x + 7), static_cast<int>(rect.y + 6), cornerFont, suitColor);
    drawSuitIcon(card.suit, rect.x + 12.5f, rect.y + 28.0f, 9.0f, suitColor);

    // Bottom-right corner rank & mini suit
    int rW = MeasureText(rStr.c_str(), cornerFont);
    DrawText(rStr.c_str(),
             static_cast<int>(rect.x + rect.width - 7 - rW),
             static_cast<int>(rect.y + rect.height - 22),
             cornerFont,
             suitColor);
    drawSuitIcon(card.suit, rect.x + rect.width - 12.5f, rect.y + rect.height - 29.0f, 9.0f, suitColor);

    // Center artwork box
    Rectangle artBox = {rect.x + 15.0f, rect.y + 24.0f, rect.width - 30.0f, rect.height - 48.0f};
    if (card.rank == Rank::King) {
        drawCowboyKingArt(artBox, suitColor);
    } else if (card.rank == Rank::Queen) {
        drawSaloonQueenArt(artBox, suitColor);
    } else if (card.rank == Rank::Jack) {
        drawGunslingerJackArt(artBox, suitColor);
    } else if (card.rank == Rank::Ace) {
        float cx = artBox.x + artBox.width * 0.5f;
        float cy = artBox.y + artBox.height * 0.5f;
        DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), 22.0f, COL_BRASS_DIM);
        DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), 18.0f, COL_PARCHMENT_DIM);
        drawSuitIcon(card.suit, cx, cy, 24.0f, suitColor);
    } else {
        drawPipGrid(card.rank, card.suit, artBox, suitColor);
    }

    // Small "SEL" tag when selected
    if (card.selected) {
        Rectangle tag = {rect.x + rect.width * 0.5f - 18.0f, rect.y - 10.0f, 36.0f, 15.0f};
        DrawRectangleRounded(tag, 0.5f, 4, COL_BRASS_BRIGHT);
        drawCenteredText("PICK", rect.x + rect.width * 0.5f, rect.y - 8.5f, 10, COL_WOOD_DARK);
    }
}

void drawSaloonBackground() {
    ClearBackground(COL_WOOD_DARK);

    // Vertical wooden plank slats across table
    for (int x = 0; x < SCREEN_WIDTH; x += 64) {
        Color plank = ((x / 64) % 2 == 0) ? COL_WOOD_MID : Color{45, 25, 14, 255};
        DrawRectangle(x, 0, 62, SCREEN_HEIGHT, plank);
        DrawLine(x + 62, 0, x + 62, SCREEN_HEIGHT, COL_WOOD_DARK);
        // Subtle wood grain lines
        DrawLine(x + 18, 0, x + 18, SCREEN_HEIGHT, COL_WOOD_GRAIN);
        DrawLine(x + 41, 0, x + 41, SCREEN_HEIGHT, COL_WOOD_GRAIN);
    }

    // Outer brass frame & corner rivets
    Rectangle outerRim = {12, 12, SCREEN_WIDTH - 24, SCREEN_HEIGHT - 24};
    DrawRectangleRoundedLinesEx(outerRim, 0.02f, 6, 3.0f, COL_BRASS_DIM);

    const Vector2 rivets[4] = {{24, 24}, {SCREEN_WIDTH - 24, 24}, {24, SCREEN_HEIGHT - 24}, {SCREEN_WIDTH - 24, SCREEN_HEIGHT - 24}};
    for (const Vector2& r : rivets) {
        DrawCircle(static_cast<int>(r.x), static_cast<int>(r.y), 5.0f, COL_BRASS);
        DrawCircle(static_cast<int>(r.x - 1), static_cast<int>(r.y - 1), 2.0f, COL_BRASS_BRIGHT);
    }

    // Right playing table area (baize felt inset on dark oak)
    Rectangle tableOuter = {TABLE_X, 28, TABLE_W, 644};
    DrawRectangleRounded(tableOuter, 0.03f, 8, COL_WOOD_LIGHT);
    DrawRectangleRoundedLinesEx(tableOuter, 0.03f, 8, 2.5f, COL_BRASS);

    Rectangle felt = {TABLE_X + 12, 40, TABLE_W - 24, 620};
    DrawRectangleRounded(felt, 0.03f, 8, COL_FELT_DARK);
    Rectangle innerFelt = {TABLE_X + 20, 48, TABLE_W - 40, 604};
    DrawRectangleRounded(innerFelt, 0.03f, 8, COL_FELT_INNER);
    DrawRectangleRoundedLinesEx(innerFelt, 0.03f, 8, 1.5f, COL_BRASS_DIM);
}

void drawButton(Rectangle rect, const std::string& label, Color baseCol, Color hoverCol, bool enabled, int fontSize = 18) {
    Vector2 mouse = GetMousePosition();
    bool hovered = enabled && CheckCollisionPointRec(mouse, rect);

    Color fill = enabled ? (hovered ? hoverCol : baseCol) : Color{48, 38, 32, 220};
    Color border = enabled ? (hovered ? COL_BRASS_BRIGHT : COL_BRASS) : Color{82, 68, 56, 200};
    Color textCol = enabled ? COL_PARCHMENT : Color{140, 126, 110, 200};

    Rectangle shadow = {rect.x + 2, rect.y + 4, rect.width, rect.height};
    DrawRectangleRounded(shadow, 0.18f, 6, Color{0, 0, 0, 110});

    DrawRectangleRounded(rect, 0.18f, 6, fill);
    DrawRectangleRoundedLinesEx(rect, 0.18f, 6, 2.0f, border);

    int textW = MeasureText(label.c_str(), fontSize);
    DrawText(label.c_str(),
             static_cast<int>(rect.x + (rect.width - textW) * 0.5f),
             static_cast<int>(rect.y + (rect.height - fontSize) * 0.5f),
             fontSize,
             textCol);
}

void drawLedgerPanel(const GameState& state, const HandEvalResult& previewEval) {
    Rectangle panel = {28, 28, 216, 644};
    DrawRectangleRounded(panel, 0.03f, 8, COL_PANEL_BG);
    DrawRectangleRoundedLinesEx(panel, 0.03f, 8, 2.5f, COL_BRASS);

    float cx = panel.x + panel.width * 0.5f;

    // Game Title
    drawCenteredText("THE WEST'S", cx, 42, 16, COL_BRASS_BRIGHT);
    drawCenteredText("POKER", cx, 62, 30, COL_PARCHMENT);
    DrawLineEx({panel.x + 22, 100}, {panel.x + panel.width - 22, 100}, 1.5f, COL_BRASS_DIM);

    // Round badge
    Rectangle roundBox = {panel.x + 34, 110, panel.width - 68, 28};
    DrawRectangleRounded(roundBox, 0.35f, 6, COL_CRIMSON_DARK);
    DrawRectangleRoundedLinesEx(roundBox, 0.35f, 6, 1.5f, COL_BRASS);
    drawCenteredText("ROUND " + std::to_string(state.round), cx, 116, 16, COL_PARCHMENT);

    // Target & Score Box
    Rectangle scoreBox = {panel.x + 14, 150, panel.width - 28, 122};
    DrawRectangleRounded(scoreBox, 0.08f, 6, COL_PANEL_INSET);
    DrawRectangleRoundedLinesEx(scoreBox, 0.08f, 6, 1.5f, COL_BRASS_DIM);

    drawCenteredText("TARGET SCORE", cx, 159, 12, COL_BRASS);
    drawCenteredText(std::to_string(state.targetScore), cx, 175, 24, COL_BRASS_BRIGHT);

    drawCenteredText("ROUND SCORE", cx, 206, 12, COL_PARCHMENT_MID);
    Color scoreCol = (state.score >= state.targetScore) ? Color{130, 224, 142, 255} : COL_PARCHMENT;
    drawCenteredText(std::to_string(state.score), cx, 222, 24, scoreCol);

    // Progress bar
    float barX = scoreBox.x + 14;
    float barY = 252;
    float barW = scoreBox.width - 28;
    float barH = 10;
    float progress = (state.targetScore > 0)
                         ? std::min(1.0f, static_cast<float>(state.score) / static_cast<float>(state.targetScore))
                         : 0.0f;
    DrawRectangleRounded({barX, barY, barW, barH}, 0.5f, 4, COL_WOOD_DARK);
    if (progress > 0.0f) {
        DrawRectangleRounded({barX, barY, std::max(8.0f, barW * progress), barH}, 0.5f, 4, COL_BRASS_BRIGHT);
    }

    // Current Hand Evaluation Preview Box
    Rectangle evalBox = {panel.x + 14, 284, panel.width - 28, 122};
    DrawRectangleRounded(evalBox, 0.08f, 6, COL_PANEL_INSET);
    DrawRectangleRoundedLinesEx(evalBox, 0.08f, 6, 1.5f, COL_BRASS_DIM);

    drawCenteredText("POKER HAND", cx, 293, 12, COL_PARCHMENT_DIM);
    int nameFont = (previewEval.name.size() > 13) ? 16 : 18;
    Color nameCol = (previewEval.type == PokerHandType::None) ? COL_PARCHMENT_DIM : COL_BRASS_BRIGHT;
    drawCenteredText(previewEval.name, cx, 311, nameFont, nameCol);

    // Chips x Mult pills
    Rectangle chipsPill = {evalBox.x + 12, 340, 72, 32};
    Rectangle multPill = {evalBox.x + evalBox.width - 84, 340, 72, 32};
    DrawRectangleRounded(chipsPill, 0.25f, 4, COL_CHIPS_BLUE);
    DrawRectangleRounded(multPill, 0.25f, 4, COL_CRIMSON);

    drawCenteredText(std::to_string(previewEval.totalChips), chipsPill.x + chipsPill.width * 0.5f, 347, 18, COL_PARCHMENT);
    drawCenteredText("x", cx, 347, 18, COL_BRASS_BRIGHT);
    drawCenteredText(std::to_string(previewEval.mult), multPill.x + multPill.width * 0.5f, 347, 18, COL_PARCHMENT);

    std::string ptsText = (previewEval.type == PokerHandType::None)
                              ? "= 0 PTS"
                              : "= +" + std::to_string(previewEval.totalScore) + " PTS";
    drawCenteredText(ptsText, cx, 382, 15, COL_PARCHMENT);

    // Hands & Discards counters
    float boxW = (panel.width - 36) * 0.5f;
    Rectangle handsBox = {panel.x + 14, 418, boxW, 74};
    Rectangle discBox = {panel.x + 22 + boxW, 418, boxW, 74};

    DrawRectangleRounded(handsBox, 0.1f, 6, COL_PANEL_INSET);
    DrawRectangleRoundedLinesEx(handsBox, 0.1f, 6, 1.5f, COL_CHIPS_BLUE);
    drawCenteredText("HANDS", handsBox.x + boxW * 0.5f, 428, 13, Color{140, 198, 218, 255});
    drawCenteredText(std::to_string(state.handsRemaining), handsBox.x + boxW * 0.5f, 450, 28, COL_PARCHMENT);

    DrawRectangleRounded(discBox, 0.1f, 6, COL_PANEL_INSET);
    DrawRectangleRoundedLinesEx(discBox, 0.1f, 6, 1.5f, COL_CRIMSON);
    drawCenteredText("DISCARDS", discBox.x + boxW * 0.5f, 428, 13, Color{226, 134, 128, 255});
    drawCenteredText(std::to_string(state.discardsRemaining), discBox.x + boxW * 0.5f, 450, 28, COL_PARCHMENT);

    // Deck count
    std::string deckStr = "DECK: " + std::to_string(state.deck.size()) + " / 52";
    drawCenteredText(deckStr, cx, 512, 16, COL_PARCHMENT_MID);

    // Hand Guide button
    drawButton(guideButtonRect(), "HAND GUIDE", Color{68, 45, 28, 255}, Color{94, 62, 38, 255}, true, 14);

    // Quick controls reminder
    drawCenteredText("CLICK: SELECT (1-5)", cx, 610, 12, COL_PARCHMENT_DIM);
    drawCenteredText("RIGHT-CLICK: CLEAR", cx, 628, 12, COL_PARCHMENT_DIM);
}

void drawHandGuideOverlay() {
    Rectangle modal = {TABLE_X + 64, 70, TABLE_W - 128, 560};
    DrawRectangleRounded({modal.x + 4, modal.y + 6, modal.width, modal.height}, 0.03f, 8, Color{0, 0, 0, 160});
    DrawRectangleRounded(modal, 0.03f, 8, COL_PANEL_BG);
    DrawRectangleRoundedLinesEx(modal, 0.03f, 8, 2.5f, COL_BRASS);

    float cx = modal.x + modal.width * 0.5f;
    drawCenteredText("SALOON POKER HAND PAYOUTS", cx, modal.y + 22, 22, COL_BRASS_BRIGHT);
    drawCenteredText("Score = (Base Chips + Scoring Card Chips) x Mult", cx, modal.y + 52, 14, COL_PARCHMENT_MID);
    DrawLineEx({modal.x + 30, modal.y + 78}, {modal.x + modal.width - 30, modal.y + 78}, 1.5f, COL_BRASS_DIM);

    struct Row {
        const char* name;
        const char* formula;
    };
    const Row rows[] = {
        {"Straight Flush", "100 Chips  x  8 Mult"},
        {"Four of a Kind", " 60 Chips  x  7 Mult"},
        {"Full House",     " 40 Chips  x  4 Mult"},
        {"Flush",          " 35 Chips  x  4 Mult"},
        {"Straight",       " 30 Chips  x  4 Mult"},
        {"Three of a Kind"," 30 Chips  x  3 Mult"},
        {"Two Pair",       " 20 Chips  x  2 Mult"},
        {"Pair",           " 10 Chips  x  2 Mult"},
        {"High Card",      "  5 Chips  x  1 Mult"},
    };

    float y = modal.y + 96;
    for (const Row& r : rows) {
        DrawRectangleRounded({modal.x + 34, y, modal.width - 68, 34}, 0.2f, 4, COL_PANEL_INSET);
        DrawText(r.name, static_cast<int>(modal.x + 50), static_cast<int>(y + 8), 16, COL_PARCHMENT);
        int fw = MeasureText(r.formula, 16);
        DrawText(r.formula, static_cast<int>(modal.x + modal.width - 50 - fw), static_cast<int>(y + 8), 16, COL_BRASS_BRIGHT);
        y += 42;
    }

    drawCenteredText("Card Chips: 2-10 = Face Value  |  J, Q, K = 10  |  A = 11", cx, modal.y + 484, 14, COL_PARCHMENT_MID);
    drawCenteredText("Click 'HAND GUIDE' or press ESC to close", cx, modal.y + 516, 14, COL_PARCHMENT_DIM);
}

void drawRoundOverlay(const GameState& state) {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Color{10, 6, 4, 185});

    Rectangle modal = {SCREEN_WIDTH * 0.5f - 230.0f, SCREEN_HEIGHT * 0.5f - 155.0f, 460.0f, 310.0f};
    DrawRectangleRounded({modal.x + 5, modal.y + 8, modal.width, modal.height}, 0.05f, 8, Color{0, 0, 0, 170});
    DrawRectangleRounded(modal, 0.05f, 8, COL_PANEL_BG);

    bool won = (state.phase == RoundPhase::RoundWon);
    DrawRectangleRoundedLinesEx(modal, 0.05f, 8, 3.0f, won ? COL_BRASS_BRIGHT : COL_CRIMSON);

    float cx = SCREEN_WIDTH * 0.5f;
    if (won) {
        drawCenteredText("ROUND " + std::to_string(state.round) + " CLEARED!", cx, modal.y + 34, 30, COL_BRASS_BRIGHT);
        drawCenteredText("You outplayed the saloon table.", cx, modal.y + 78, 17, COL_PARCHMENT_MID);
    } else {
        drawCenteredText("GAME OVER", cx, modal.y + 34, 34, Color{230, 82, 74, 255});
        drawCenteredText("Out of hands before reaching the target.", cx, modal.y + 78, 17, COL_PARCHMENT_MID);
    }

    DrawLineEx({modal.x + 40, modal.y + 114}, {modal.x + modal.width - 40, modal.y + 114}, 1.5f, COL_BRASS_DIM);

    drawCenteredText("SCORE: " + std::to_string(state.score) + "  /  TARGET: " + std::to_string(state.targetScore),
                     cx, modal.y + 136, 20, COL_PARCHMENT);

    if (won) {
        drawCenteredText("Next Round Target: " + std::to_string(targetForRound(state.round + 1)),
                         cx, modal.y + 174, 17, COL_BRASS);
        drawButton(overlayActionButtonRect(), "NEXT ROUND", COL_GREEN_BTN, COL_GREEN_HOVER, true, 20);
    } else {
        drawCenteredText("Reached Round " + std::to_string(state.round), cx, modal.y + 174, 17, COL_BRASS);
        drawButton(overlayActionButtonRect(), "PLAY AGAIN", COL_RED_BTN, COL_RED_HOVER, true, 20);
    }
}

}  // namespace

Rectangle cardRect(std::size_t index, std::size_t handSize, bool selected, bool hovered) {
    if (handSize == 0) {
        return Rectangle{0, 0, 0, 0};
    }
    float totalW = static_cast<float>(handSize) * CARD_W + static_cast<float>(handSize - 1) * CARD_GAP;
    float startX = TABLE_X + (TABLE_W - totalW) * 0.5f;
    float x = startX + static_cast<float>(index) * (CARD_W + CARD_GAP);
    float y = 306.0f;
    if (selected) {
        y -= 22.0f;
    } else if (hovered) {
        y -= 6.0f;
    }
    return Rectangle{x, y, CARD_W, CARD_H};
}

Rectangle playButtonRect() {
    return Rectangle{342, 492, 206, 54};
}

Rectangle clearButtonRect() {
    return Rectangle{564, 497, 100, 44};
}

Rectangle discardButtonRect() {
    return Rectangle{680, 492, 206, 54};
}

Rectangle sortRankButtonRect() {
    return Rectangle{468, 566, 138, 38};
}

Rectangle sortSuitButtonRect() {
    return Rectangle{622, 566, 138, 38};
}

Rectangle guideButtonRect() {
    return Rectangle{48, 550, 176, 40};
}

Rectangle overlayActionButtonRect() {
    return Rectangle{SCREEN_WIDTH * 0.5f - 110.0f, SCREEN_HEIGHT * 0.5f + 68.0f, 220.0f, 52.0f};
}

void drawGame(const GameState& state, const HandEvalResult& previewEval, const UiState& uiState) {
    drawSaloonBackground();
    drawLedgerPanel(state, previewEval);

    float tableCx = TABLE_X + TABLE_W * 0.5f;

    // Saloon table header plaque
    drawCenteredText("THE WEST'S POKER  -  SALOON TABLE", tableCx, 68, 16, Color{180, 165, 132, 175});
    DrawLineEx({TABLE_X + 120, 94}, {TABLE_X + TABLE_W - 120, 94}, 1.0f, Color{120, 90, 43, 140});

    // Selected count & breakdown bar
    int selCount = countSelected(state);
    std::string selPrompt = "SELECTED: " + std::to_string(selCount) + " / 5";
    drawCenteredText(selPrompt, tableCx, 112, 18, COL_PARCHMENT);

    if (previewEval.type != PokerHandType::None) {
        std::string breakdown = previewEval.name + "  |  Base " + std::to_string(previewEval.baseChips) +
                                " + Cards " + std::to_string(previewEval.cardChips) +
                                " = " + std::to_string(previewEval.totalChips) +
                                " x " + std::to_string(previewEval.mult) +
                                " = +" + std::to_string(previewEval.totalScore) + " pts";
        drawCenteredText(breakdown, tableCx, 142, 16, COL_BRASS_BRIGHT);
    } else {
        drawCenteredText("Select 1 to 5 cards to Play Hand or Discard", tableCx, 142, 16, COL_PARCHMENT_MID);
    }

    // Floating last action banner
    if (state.bannerTimer > 0.0f && !state.lastActionBanner.empty()) {
        Rectangle banner = {tableCx - 170.0f, 186.0f, 340.0f, 44.0f};
        DrawRectangleRounded(banner, 0.25f, 6, COL_PANEL_BG);
        DrawRectangleRoundedLinesEx(banner, 0.25f, 6, 2.0f, COL_BRASS_BRIGHT);
        drawCenteredText(state.lastActionBanner, tableCx, 198, 20, COL_BRASS_BRIGHT);
    }

    // Draw player's hand cards
    for (std::size_t i = 0; i < state.hand.size(); ++i) {
        bool hovered = (static_cast<int>(i) == uiState.hoveredCardIndex);
        Rectangle r = cardRect(i, state.hand.size(), state.hand[i].selected, hovered);
        drawPlayingCard(state.hand[i], r, hovered);
    }

    // Action Buttons
    bool canPlay = (state.phase == RoundPhase::Playing && selCount >= 1 && selCount <= 5 && state.handsRemaining > 0);
    bool canDiscard = (state.phase == RoundPhase::Playing && selCount >= 1 && selCount <= 5 && state.discardsRemaining > 0);
    bool canClear = (state.phase == RoundPhase::Playing && selCount > 0);

    drawButton(playButtonRect(), "PLAY HAND", COL_GREEN_BTN, COL_GREEN_HOVER, canPlay, 20);
    drawButton(clearButtonRect(), "CLEAR", Color{68, 52, 38, 255}, Color{94, 72, 52, 255}, canClear, 16);
    drawButton(discardButtonRect(), "DISCARD", COL_RED_BTN, COL_RED_HOVER, canDiscard, 20);

    Color sortRankCol = state.sortByRank ? Color{88, 60, 32, 255} : Color{52, 36, 24, 255};
    Color sortSuitCol = !state.sortByRank ? Color{88, 60, 32, 255} : Color{52, 36, 24, 255};
    drawButton(sortRankButtonRect(), "SORT: RANK", sortRankCol, Color{110, 76, 42, 255}, true, 14);
    drawButton(sortSuitButtonRect(), "SORT: SUIT", sortSuitCol, Color{110, 76, 42, 255}, true, 14);

    if (uiState.showHandGuide && state.phase == RoundPhase::Playing) {
        drawHandGuideOverlay();
    }

    if (state.phase == RoundPhase::RoundWon || state.phase == RoundPhase::GameOver) {
        drawRoundOverlay(state);
    }
}

}  // namespace ui
