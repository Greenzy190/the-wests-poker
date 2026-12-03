#include "render.hpp"
#include "poker.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace ui {

namespace {

// Antique Old West Saloon Palette
const Color COL_OAK_DEEP      = {22, 13, 8, 255};
const Color COL_OAK_DARK      = {38, 22, 12, 255};
const Color COL_OAK_MID       = {58, 34, 19, 255};
const Color COL_OAK_LIGHT     = {82, 50, 29, 255};
const Color COL_OAK_GRAIN     = {28, 16, 8, 180};

const Color COL_FELT_BASE     = {20, 46, 32, 255};
const Color COL_FELT_WARM     = {28, 60, 42, 255};
const Color COL_FELT_SHADOW   = {12, 28, 19, 255};
const Color COL_FELT_STITCH   = {142, 112, 58, 135};

const Color COL_BRASS_DARK    = {108, 80, 36, 255};
const Color COL_BRASS         = {168, 128, 60, 255};
const Color COL_GOLD_MUTED    = {206, 168, 92, 255};
const Color COL_GOLD_LIGHT    = {234, 200, 126, 255};

const Color COL_PARCHMENT     = {234, 220, 188, 255};
const Color COL_PARCHMENT_MID = {216, 196, 156, 255};
const Color COL_PARCHMENT_EDGE= {182, 156, 112, 255};
const Color COL_PARCHMENT_INK = {44, 30, 20, 255};
const Color COL_INK_FADED     = {108, 86, 58, 255};

const Color COL_BURGUNDY_DARK = {68, 20, 22, 255};
const Color COL_BURGUNDY      = {108, 32, 34, 255};
const Color COL_BURGUNDY_WARM = {138, 44, 44, 255};

const Color COL_INK_BLACK     = {32, 25, 20, 255};
const Color COL_INK_RED       = {132, 30, 28, 255};

constexpr float CARD_W = 84.0f;
constexpr float CARD_H = 130.0f;
constexpr float CARD_GAP = 6.0f;
constexpr float PLAY_AREA_X = 242.0f;
constexpr float PLAY_AREA_W = 716.0f;

void drawTriCCW(Vector2 a, Vector2 b, Vector2 c, Color color) {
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

void drawWrappedText(const std::string& text, float x, float y, float maxW, int fontSize, float lineHeight, Color color) {
    std::string line;
    std::string word;
    float curY = y;

    auto flushWord = [&](const std::string& w) {
        if (w.empty()) return;
        std::string candidate = line.empty() ? w : (line + " " + w);
        if (MeasureText(candidate.c_str(), fontSize) > static_cast<int>(maxW) && !line.empty()) {
            DrawText(line.c_str(), static_cast<int>(x), static_cast<int>(curY), fontSize, color);
            curY += lineHeight;
            line = w;
        } else {
            line = candidate;
        }
    };

    for (char ch : text) {
        if (ch == ' ' || ch == '\n') {
            flushWord(word);
            word.clear();
            if (ch == '\n' && !line.empty()) {
                DrawText(line.c_str(), static_cast<int>(x), static_cast<int>(curY), fontSize, color);
                curY += lineHeight;
                line.clear();
            }
        } else {
            word.push_back(ch);
        }
    }
    flushWord(word);
    if (!line.empty()) {
        DrawText(line.c_str(), static_cast<int>(x), static_cast<int>(curY), fontSize, color);
    }
}

void drawBrassRivet(float x, float y, float radius = 3.2f) {
    DrawCircle(static_cast<int>(x + 0.5f), static_cast<int>(y + 1.0f), radius, COL_OAK_DEEP);
    DrawCircle(static_cast<int>(x), static_cast<int>(y), radius, COL_BRASS);
    DrawCircle(static_cast<int>(x - radius * 0.25f), static_cast<int>(y - radius * 0.25f), radius * 0.4f, COL_GOLD_LIGHT);
}

void drawCornerRivets(Rectangle rect, float inset = 8.0f, float radius = 3.0f) {
    drawBrassRivet(rect.x + inset, rect.y + inset, radius);
    drawBrassRivet(rect.x + rect.width - inset, rect.y + inset, radius);
    drawBrassRivet(rect.x + inset, rect.y + rect.height - inset, radius);
    drawBrassRivet(rect.x + rect.width - inset, rect.y + rect.height - inset, radius);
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

void drawEngravedPortraitFrame(Rectangle artBox, Color inkColor) {
    DrawRectangleRec(artBox, COL_PARCHMENT_MID);
    DrawRectangleLinesEx(artBox, 1.4f, inkColor);

    Rectangle inner = {artBox.x + 2.5f, artBox.y + 2.5f, artBox.width - 5.0f, artBox.height - 5.0f};
    DrawRectangleLinesEx(inner, 1.0f, COL_PARCHMENT_EDGE);

    const float n = 4.5f;
    DrawLineEx({artBox.x, artBox.y + n}, {artBox.x + n, artBox.y}, 1.3f, inkColor);
    DrawLineEx({artBox.x + artBox.width - n, artBox.y}, {artBox.x + artBox.width, artBox.y + n}, 1.3f, inkColor);
    DrawLineEx({artBox.x, artBox.y + artBox.height - n}, {artBox.x + n, artBox.y + artBox.height}, 1.3f, inkColor);
    DrawLineEx({artBox.x + artBox.width - n, artBox.y + artBox.height}, {artBox.x + artBox.width, artBox.y + artBox.height - n}, 1.3f, inkColor);
}

template <typename PaletteFn>
void drawPixelSprite(Rectangle artBox, const char* const* rows, int rowCount, PaletteFn&& paletteFn) {
    int colCount = 0;
    for (int r = 0; r < rowCount; ++r) {
        int len = 0;
        while (rows[r][len] != '\0') {
            ++len;
        }
        if (len > colCount) {
            colCount = len;
        }
    }
    if (colCount == 0 || rowCount == 0) {
        return;
    }

    const int scale = std::max(1, static_cast<int>(std::min(
        (artBox.width - 2.0f) / static_cast<float>(colCount),
        (artBox.height - 4.0f) / static_cast<float>(rowCount))));
    const int spriteW = colCount * scale;
    const int spriteH = rowCount * scale;
    const int startX = static_cast<int>(artBox.x + (artBox.width - spriteW) * 0.5f);
    const int startY = static_cast<int>(artBox.y + (artBox.height - spriteH) * 0.5f);

    for (int r = 0; r < rowCount; ++r) {
        for (int c = 0; rows[r][c] != '\0'; ++c) {
            Color col = paletteFn(rows[r][c]);
            if (col.a == 0) {
                continue;
            }
            DrawRectangle(startX + c * scale, startY + r * scale, scale, scale, col);
        }
    }
}

Color kingSpritePalette(char ch) {
    switch (ch) {
        case 'H': return Color{92, 38, 25, 255};
        case 'h': return Color{122, 54, 36, 255};
        case 'D': return Color{52, 20, 14, 255};
        case 'B': return Color{24, 16, 14, 255};
        case 'R': return Color{158, 24, 24, 255};
        case 'r': return Color{190, 42, 36, 255};
        case 'K': return Color{108, 16, 18, 255};
        default:  return Color{0, 0, 0, 0};
    }
}

void drawCowboyKingArt(Rectangle artBox, Color /*suitColor*/) {
    drawEngravedPortraitFrame(artBox, COL_PARCHMENT_INK);

    static constexpr const char* kKingRows[32] = {
        "..........................",
        "........HHHH..HHHH........",
        ".......HHHHDDDDHHHH.......",
        ".......HHHDDDDDDHHH.......",
        "HH....HHHHhDDDDhHHHH....HH",
        "HHH...HHHHhDDDDhHHHH...HHH",
        "HHHH..HHHHhhhhhhHHHH..HHHH",
        "HHHHh.HHHHBBBBBBHHHH.hHHHH",
        ".HHHHhHHHBBBBBBBBHHHhHHHH.",
        "..HHHHHHHHBBBBBBHHHHHHHH..",
        "...HHHHHHHHHHHHHHHHHHHH...",
        "....HHHHHHHHHHHHHHHHHH....",
        "......DDDDHHHHHHDDDD......",
        "........DDDDDDDDDD........",
        "..........................",
        "..........................",
        "..........................",
        "......KKKKKKKKKKKK........",
        "......RRRRRRRRRRRR.KK..RR.",
        "......RRrrrrRRRRRRKKKRRRR.",
        "......RRrrrrRRRRRRRRRRRR..",
        "......RRRRRRRRRRRRKKKRRRR.",
        "......RRRRRRRRRRRR...KKRR.",
        ".......RRRRrRRRRR.........",
        ".......RRRRrRRRRR.........",
        "........RRRRRRRR..........",
        "........KKRRRRKK..........",
        ".........KKRRKK...........",
        "..........KKKK............",
        "..........KKKK............",
        "...........KK.............",
        ".........................."
    };
    drawPixelSprite(artBox, kKingRows, 32, kingSpritePalette);
}

void drawSaloonQueenArt(Rectangle artBox, Color suitColor) {
    drawEngravedPortraitFrame(artBox, COL_PARCHMENT_INK);

    float cx = artBox.x + artBox.width * 0.5f;
    float cy = artBox.y + artBox.height * 0.5f;
    float bottom = artBox.y + artBox.height - 4.0f;

    Color sil = COL_INK_BLACK;
    Color accent = (suitColor.r > 90) ? COL_BURGUNDY : COL_BRASS_DARK;

    drawTriCCW({cx - 20, bottom}, {cx + 20, bottom}, {cx, cy + 9}, sil);
    DrawRectangle(static_cast<int>(cx - 13), static_cast<int>(cy + 21), 26, static_cast<int>(bottom - (cy + 21)), sil);

    DrawLineEx({cx - 14, cy + 19}, {cx, cy + 28}, 1.4f, COL_PARCHMENT_MID);
    DrawLineEx({cx + 14, cy + 19}, {cx, cy + 28}, 1.4f, COL_PARCHMENT_MID);
    DrawLineEx({cx, cy + 23}, {cx, bottom - 2}, 1.2f, COL_GOLD_MUTED);

    DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy + 21), 3.8f, COL_GOLD_LIGHT);
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy + 21), 1.8f, accent);

    DrawRectangle(static_cast<int>(cx - 4), static_cast<int>(cy + 6), 8, 8, sil);
    DrawCircle(static_cast<int>(cx - 7.5f), static_cast<int>(cy + 1), 5.5f, sil);
    DrawCircle(static_cast<int>(cx + 7.5f), static_cast<int>(cy + 1), 5.5f, sil);
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy - 2), 9.5f, sil);
    DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy - 2), 10.0f, COL_PARCHMENT_INK);

    DrawRectangleRounded(Rectangle{cx - 11, cy - 22, 22, 11}, 0.45f, 6, accent);
    DrawRectangleRoundedLinesEx(Rectangle{cx - 11, cy - 22, 22, 11}, 0.45f, 6, 1.2f, COL_INK_BLACK);
    DrawRectangleRounded(Rectangle{cx - 21, cy - 12, 42, 4.5f}, 0.8f, 6, sil);
    DrawLineEx({cx - 18, cy - 10.0f}, {cx + 18, cy - 10.0f}, 1.0f, COL_GOLD_MUTED);

    DrawCircle(static_cast<int>(cx + 8), static_cast<int>(cy - 23), 5.0f, COL_PARCHMENT);
    DrawCircleLines(static_cast<int>(cx + 8), static_cast<int>(cy - 23), 5.0f, sil);
    DrawCircle(static_cast<int>(cx + 15), static_cast<int>(cy - 19), 4.0f, COL_PARCHMENT);
    DrawCircleLines(static_cast<int>(cx + 15), static_cast<int>(cy - 19), 4.0f, sil);
    DrawLineEx({cx - 4, cy - 15}, {cx + 16, cy - 23}, 1.3f, COL_INK_BLACK);
}

void drawDeputyJackArt(Rectangle artBox, Color suitColor) {
    drawEngravedPortraitFrame(artBox, COL_PARCHMENT_INK);

    float cx = artBox.x + artBox.width * 0.5f;
    float cy = artBox.y + artBox.height * 0.5f;
    float bottom = artBox.y + artBox.height - 4.0f;

    Color sil = COL_INK_BLACK;
    Color accent = (suitColor.r > 90) ? COL_BURGUNDY : COL_BRASS_DARK;

    drawTriCCW({cx - 20, bottom}, {cx + 20, bottom}, {cx, cy + 8}, sil);
    DrawRectangle(static_cast<int>(cx - 15), static_cast<int>(cy + 18), 30, static_cast<int>(bottom - (cy + 18)), sil);

    DrawLineEx({cx - 8, cy + 12}, {cx, cy + 26}, 1.3f, COL_PARCHMENT_MID);
    DrawLineEx({cx + 8, cy + 12}, {cx, cy + 26}, 1.3f, COL_PARCHMENT_MID);
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy + 29), 1.4f, COL_GOLD_MUTED);
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy + 34), 1.4f, COL_GOLD_MUTED);

    drawTriCCW({cx - 7, cy + 10}, {cx + 7, cy + 10}, {cx, cy + 19}, accent);
    DrawLineEx({cx - 7, cy + 10}, {cx, cy + 19}, 1.0f, COL_PARCHMENT);
    DrawLineEx({cx + 7, cy + 10}, {cx, cy + 19}, 1.0f, COL_PARCHMENT);

    DrawRectangle(static_cast<int>(cx - 4), static_cast<int>(cy + 5), 8, 8, sil);
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy - 2), 9.5f, sil);
    DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy - 2), 10.0f, COL_PARCHMENT_INK);

    DrawRectangleRounded(Rectangle{cx - 11, cy - 24, 22, 13}, 0.3f, 5, sil);
    DrawRectangle(static_cast<int>(cx - 11), static_cast<int>(cy - 13), 22, 3, COL_GOLD_MUTED);
    DrawRectangleRounded(Rectangle{cx - 19, cy - 11, 38, 4.2f}, 0.7f, 6, sil);
    DrawLineEx({cx - 19, cy - 10}, {cx - 13, cy - 15}, 2.2f, sil);
    DrawLineEx({cx - 18, cy - 10}, {cx - 13, cy - 14}, 1.0f, COL_PARCHMENT_EDGE);

    DrawPolyLinesEx(Vector2{cx - 9, cy + 24}, 6, 4.8f, 0.0f, 1.4f, COL_GOLD_LIGHT);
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
    Rectangle shadow = {rect.x + 4.0f, rect.y + 7.0f, rect.width, rect.height};
    DrawRectangleRounded(shadow, 0.10f, 8, Color{6, 12, 8, 130});

    Color cardFill = card.selected ? Color{244, 232, 202, 255} : COL_PARCHMENT;
    DrawRectangleRounded(rect, 0.10f, 8, cardFill);

    Rectangle innerMargin = {rect.x + 4.0f, rect.y + 4.0f, rect.width - 8.0f, rect.height - 8.0f};
    DrawRectangleRoundedLinesEx(innerMargin, 0.08f, 6, 1.0f, COL_PARCHMENT_EDGE);

    Color borderCol = COL_PARCHMENT_EDGE;
    float borderThick = 1.5f;
    if (card.selected) {
        borderCol = COL_GOLD_LIGHT;
        borderThick = 3.0f;
    } else if (hovered) {
        borderCol = COL_BRASS;
        borderThick = 2.4f;
    }
    DrawRectangleRoundedLinesEx(rect, 0.10f, 8, borderThick, borderCol);

    Color suitColor = isRedSuit(card.suit) ? COL_INK_RED : COL_INK_BLACK;
    std::string rStr = rankLabel(card.rank);

    int cornerFont = (card.rank == Rank::Ten) ? 14 : 16;
    DrawText(rStr.c_str(), static_cast<int>(rect.x + 7), static_cast<int>(rect.y + 6), cornerFont, suitColor);
    drawSuitIcon(card.suit, rect.x + 12.5f, rect.y + 28.0f, 9.0f, suitColor);

    int rW = MeasureText(rStr.c_str(), cornerFont);
    DrawText(rStr.c_str(),
             static_cast<int>(rect.x + rect.width - 7 - rW),
             static_cast<int>(rect.y + rect.height - 22),
             cornerFont,
             suitColor);
    drawSuitIcon(card.suit, rect.x + rect.width - 12.5f, rect.y + rect.height - 29.0f, 9.0f, suitColor);

    Rectangle artBox = {rect.x + 15.0f, rect.y + 25.0f, rect.width - 30.0f, rect.height - 50.0f};
    if (card.rank == Rank::King) {
        drawCowboyKingArt(artBox, suitColor);
    } else if (card.rank == Rank::Queen) {
        drawSaloonQueenArt(artBox, suitColor);
    } else if (card.rank == Rank::Jack) {
        drawDeputyJackArt(artBox, suitColor);
    } else if (card.rank == Rank::Ace) {
        float cx = artBox.x + artBox.width * 0.5f;
        float cy = artBox.y + artBox.height * 0.5f;
        DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), 22.0f, COL_BRASS_DARK);
        DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), 17.0f, COL_PARCHMENT_EDGE);
        DrawPolyLinesEx(Vector2{cx, cy}, 4, 24.0f, 0.0f, 1.0f, COL_BRASS_DARK);
        drawSuitIcon(card.suit, cx, cy, 24.0f, suitColor);
    } else {
        drawPipGrid(card.rank, card.suit, artBox, suitColor);
    }

    if (card.selected) {
        Rectangle tag = {rect.x + rect.width * 0.5f - 19.0f, rect.y - 10.0f, 38.0f, 15.0f};
        DrawRectangleRounded(tag, 0.45f, 4, COL_BURGUNDY);
        DrawRectangleRoundedLinesEx(tag, 0.45f, 4, 1.3f, COL_GOLD_LIGHT);
        drawCenteredText("HELD", rect.x + rect.width * 0.5f, rect.y - 7.5f, 10, COL_GOLD_LIGHT);
    }
}

void drawSaloonTableEnvironment() {
    ClearBackground(COL_OAK_DEEP);

    // Rustic dark oak table planks
    for (int y = 0; y < SCREEN_HEIGHT; y += 36) {
        Color band = ((y / 36) % 2 == 0) ? COL_OAK_DARK : Color{32, 18, 10, 255};
        DrawRectangle(0, y, SCREEN_WIDTH, 35, band);
        DrawLine(0, y + 35, SCREEN_WIDTH, y + 35, COL_OAK_DEEP);
        DrawLine(0, y + 11, SCREEN_WIDTH, y + 11, COL_OAK_GRAIN);
        DrawLine(0, y + 23, SCREEN_WIDTH, y + 23, COL_OAK_GRAIN);
    }

    // Carved wooden poker table rim framing the felt
    Rectangle woodRail = {14, 14, SCREEN_WIDTH - 28, SCREEN_HEIGHT - 28};
    DrawRectangleRounded(woodRail, 0.04f, 10, COL_OAK_MID);
    DrawRectangleRoundedLinesEx(woodRail, 0.04f, 10, 3.0f, COL_OAK_LIGHT);
    DrawRectangleRoundedLinesEx({20, 20, SCREEN_WIDTH - 40, SCREEN_HEIGHT - 40}, 0.035f, 10, 2.0f, COL_BRASS_DARK);

    drawBrassRivet(28, 28, 4.5f);
    drawBrassRivet(SCREEN_WIDTH - 28, 28, 4.5f);
    drawBrassRivet(28, SCREEN_HEIGHT - 28, 4.5f);
    drawBrassRivet(SCREEN_WIDTH - 28, SCREEN_HEIGHT - 28, 4.5f);

    // Flat deep green saloon poker felt
    Rectangle felt = {28, 28, SCREEN_WIDTH - 56, SCREEN_HEIGHT - 56};
    DrawRectangleRounded(felt, 0.035f, 10, COL_FELT_BASE);
    DrawRectangleRoundedLinesEx(felt, 0.035f, 10, 5.0f, COL_FELT_SHADOW);

    // Subtle warm overhead oil-lamp lighting pool
    float flicker = 0.5f + 0.5f * std::sin(static_cast<float>(GetTime()) * 2.5f);
    unsigned char glowA1 = static_cast<unsigned char>(24 + flicker * 5);
    unsigned char glowA2 = static_cast<unsigned char>(14 + flicker * 4);
    DrawCircle(600, 340, 410.0f, Color{48, 86, 54, glowA1});
    DrawCircle(600, 320, 250.0f, Color{198, 152, 74, glowA2});

    Rectangle stitch = {36, 36, SCREEN_WIDTH - 72, SCREEN_HEIGHT - 72};
    DrawRectangleRoundedLinesEx(stitch, 0.03f, 10, 1.4f, COL_FELT_STITCH);
}

void drawSaloonPlaqueButton(Rectangle rect, const std::string& label, Color faceCol, Color hoverCol, bool enabled, int fontSize = 18) {
    Vector2 mouse = GetMousePosition();
    bool hovered = enabled && CheckCollisionPointRec(mouse, rect);

    Color fill = enabled ? (hovered ? hoverCol : faceCol) : Color{40, 29, 22, 220};
    Color outerRim = enabled ? (hovered ? COL_GOLD_LIGHT : COL_BRASS) : COL_OAK_LIGHT;
    Color textCol = enabled ? COL_PARCHMENT : Color{122, 106, 88, 200};

    DrawRectangleRounded({rect.x + 3, rect.y + 5, rect.width, rect.height}, 0.14f, 6, Color{6, 12, 8, 145});
    DrawRectangleRounded(rect, 0.14f, 6, fill);
    DrawRectangleRoundedLinesEx(rect, 0.14f, 6, 2.4f, outerRim);
    DrawRectangleRoundedLinesEx({rect.x + 4, rect.y + 4, rect.width - 8, rect.height - 8}, 0.10f, 6, 1.0f,
                                enabled ? COL_BRASS_DARK : Color{64, 52, 42, 180});

    if (enabled) {
        drawCornerRivets(rect, 8.0f, 2.3f);
    }

    int textW = MeasureText(label.c_str(), fontSize);
    DrawText(label.c_str(),
             static_cast<int>(rect.x + (rect.width - textW) * 0.5f),
             static_cast<int>(rect.y + (rect.height - fontSize) * 0.5f),
             fontSize,
             textCol);
}

void drawTopLeftGameInfo(const GameState& state) {
    // Title & Round # plaque (x=42, y=42, w=184, h=86)
    Rectangle sign = {42, 42, 184, 86};
    DrawRectangleRounded({sign.x + 3, sign.y + 4, sign.width, sign.height}, 0.08f, 6, Color{8, 14, 10, 145});
    DrawRectangleRounded(sign, 0.08f, 6, COL_OAK_DARK);
    DrawRectangleRoundedLinesEx(sign, 0.08f, 6, 2.4f, COL_BRASS);
    drawCornerRivets(sign, 8.0f, 2.6f);

    float cx = sign.x + sign.width * 0.5f;
    drawCenteredText("THE WEST'S", cx, sign.y + 11, 14, COL_GOLD_MUTED);
    drawCenteredText("POKER", cx, sign.y + 27, 22, COL_GOLD_LIGHT);

    Rectangle roundPlate = {cx - 58.0f, sign.y + 55, 116.0f, 22.0f};
    DrawRectangleRounded(roundPlate, 0.25f, 4, COL_BURGUNDY_DARK);
    DrawRectangleRoundedLinesEx(roundPlate, 0.25f, 4, 1.3f, COL_BRASS);
    drawCenteredText("ROUND " + std::to_string(state.round), cx, sign.y + 59, 13, COL_PARCHMENT);

    // Deck / Cards Left box (x=42, y=136, w=184, h=74)
    Rectangle deckBox = {42, 136, 184, 74};
    DrawRectangleRounded({deckBox.x + 3, deckBox.y + 4, deckBox.width, deckBox.height}, 0.08f, 6, Color{8, 14, 10, 140});
    DrawRectangleRounded(deckBox, 0.08f, 6, COL_OAK_DARK);
    DrawRectangleRoundedLinesEx(deckBox, 0.08f, 6, 2.0f, COL_BRASS_DARK);

    // Mini physical deck stack icon inside deck box
    float dx = deckBox.x + 18.0f;
    float dy = deckBox.y + 16.0f;
    int layers = state.deck.empty() ? 0 : std::max(1, static_cast<int>(state.deck.size() / 13) + 1);
    for (int i = 0; i < layers; ++i) {
        float ox = dx + i * 1.5f;
        float oy = dy - i * 1.5f;
        DrawRectangleRounded({ox, oy, 34, 46}, 0.12f, 4, COL_PARCHMENT_MID);
        DrawRectangleRoundedLinesEx({ox, oy, 34, 46}, 0.12f, 4, 1.0f, COL_PARCHMENT_INK);
        if (i == layers - 1) {
            DrawRectangleRounded({ox + 3, oy + 3, 28, 40}, 0.10f, 4, COL_BURGUNDY_DARK);
            DrawRectangleRoundedLinesEx({ox + 3, oy + 3, 28, 40}, 0.10f, 4, 1.0f, COL_GOLD_MUTED);
            drawSuitIcon(Suit::Spades, ox + 17, oy + 23, 9.0f, COL_GOLD_LIGHT);
        }
    }

    float textCx = deckBox.x + 124.0f;
    drawCenteredText("DECK LEFT", textCx, deckBox.y + 15, 11, COL_GOLD_MUTED);
    drawCenteredText(std::to_string(state.deck.size()) + " / 52", textCx, deckBox.y + 34, 20, COL_PARCHMENT);
}

void drawSpecialCardArt(SpecialCardId id, Rectangle box) {
    const SpecialCardDef& def = getSpecialCardDef(id);
    const bool isLegendary = (def.rarity == ItemRarity::Legendary);

    // Card stock: Legendary uses crimson with faded dark edges; Standard uses aged parchment
    if (isLegendary) {
        DrawRectangleRounded(box, 0.12f, 6, Color{84, 20, 22, 255});
        DrawRectangleRoundedLinesEx(box, 0.12f, 6, 3.0f, Color{48, 12, 14, 230});
        DrawRectangleRoundedLinesEx({box.x + 2, box.y + 2, box.width - 4, box.height - 4},
                                    0.10f, 6, 1.5f, Color{144, 38, 36, 200});
        DrawRectangleRoundedLinesEx({box.x + 4, box.y + 4, box.width - 8, box.height - 8},
                                    0.08f, 6, 1.0f, COL_GOLD_MUTED);
    } else {
        DrawRectangleRounded(box, 0.12f, 6, COL_PARCHMENT);
        DrawRectangleRoundedLinesEx(box, 0.12f, 6, 1.6f, COL_PARCHMENT_INK);
        DrawRectangleRoundedLinesEx({box.x + 3, box.y + 3, box.width - 6, box.height - 6},
                                    0.09f, 6, 1.0f, COL_PARCHMENT_EDGE);
    }

    float cx = box.x + box.width * 0.5f;
    float cy = box.y + box.height * 0.5f;
    float s = std::min(box.width, box.height) / 48.0f;

    // Subtle radial burst lines behind the icon
    Color rayCol = isLegendary ? Color{206, 168, 92, 55} : Color{138, 114, 80, 55};
    for (int i = 0; i < 8; ++i) {
        float ang = static_cast<float>(i) * 0.785398f;
        DrawLineEx({cx, cy}, {cx + std::cos(ang) * 16.0f * s, cy + std::sin(ang) * 16.0f * s}, 1.0f, rayCol);
    }

    switch (id) {
        case SpecialCardId::ICountTwo: {
            int fs = std::max(16, static_cast<int>(26 * s));
            int w = MeasureText("2", fs);
            DrawText("2", static_cast<int>(cx - w * 0.5f + 2), static_cast<int>(cy - fs * 0.5f + 2), fs, COL_BURGUNDY);
            DrawText("2", static_cast<int>(cx - w * 0.5f), static_cast<int>(cy - fs * 0.5f), fs, COL_PARCHMENT_INK);
            break;
        }
        case SpecialCardId::HighNoon: {
            // Antique pocket watch showing 12:00
            DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy - 13.0f * s), 3.0f * s, COL_PARCHMENT_INK);
            DrawRectangle(static_cast<int>(cx - 2.0f * s), static_cast<int>(cy - 11.0f * s),
                          static_cast<int>(4.0f * s), static_cast<int>(3.0f * s), COL_BRASS_DARK);
            DrawCircle(static_cast<int>(cx), static_cast<int>(cy + 1.0f * s), 10.5f * s, COL_PARCHMENT_MID);
            DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy + 1.0f * s), 10.5f * s, COL_PARCHMENT_INK);
            DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy + 1.0f * s), 8.5f * s, COL_BRASS_DARK);
            DrawLineEx({cx, cy + 1.0f * s}, {cx, cy - 6.5f * s}, 2.0f, COL_PARCHMENT_INK);
            DrawLineEx({cx, cy + 1.0f * s}, {cx + 1.0f * s, cy - 4.5f * s}, 1.5f, COL_BURGUNDY);
            break;
        }
        case SpecialCardId::ThirstyCanteen: {
            // Stitched leather frontier canteen with strap
            DrawCircleLines(static_cast<int>(cx + 5.0f * s), static_cast<int>(cy - 2.0f * s), 9.5f * s, COL_OAK_MID);
            DrawCircle(static_cast<int>(cx - 1.0f * s), static_cast<int>(cy + 2.0f * s), 9.5f * s, COL_OAK_MID);
            DrawCircleLines(static_cast<int>(cx - 1.0f * s), static_cast<int>(cy + 2.0f * s), 9.5f * s, COL_PARCHMENT_INK);
            DrawCircleLines(static_cast<int>(cx - 1.0f * s), static_cast<int>(cy + 2.0f * s), 7.0f * s, COL_GOLD_MUTED);
            DrawRectangle(static_cast<int>(cx - 3.5f * s), static_cast<int>(cy - 11.0f * s),
                          static_cast<int>(5.0f * s), static_cast<int>(4.0f * s), COL_OAK_DARK);
            break;
        }
        case SpecialCardId::CrossedPaths: {
            // Crossed revolvers over a frontier star
            DrawLineEx({cx - 11.0f * s, cy - 9.0f * s}, {cx + 11.0f * s, cy + 8.0f * s}, 2.6f * s, COL_INK_BLACK);
            DrawLineEx({cx + 11.0f * s, cy - 9.0f * s}, {cx - 11.0f * s, cy + 8.0f * s}, 2.6f * s, COL_INK_BLACK);
            DrawCircle(static_cast<int>(cx), static_cast<int>(cy - 1.0f * s), 3.0f * s, COL_BRASS_DARK);
            DrawPoly(Vector2{cx, cy + 11.0f * s}, 5, 3.8f * s, -90.0f, COL_PARCHMENT_INK);
            break;
        }
        case SpecialCardId::EyeTarget: {
            // Crimson bullseye target reticle
            DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), 11.5f * s, COL_BURGUNDY);
            DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), 7.5f * s, COL_BURGUNDY);
            DrawCircle(static_cast<int>(cx), static_cast<int>(cy), 3.0f * s, COL_BURGUNDY);
            DrawLineEx({cx - 14.0f * s, cy}, {cx - 4.0f * s, cy}, 1.8f * s, COL_BURGUNDY);
            DrawLineEx({cx + 4.0f * s, cy}, {cx + 14.0f * s, cy}, 1.8f * s, COL_BURGUNDY);
            DrawLineEx({cx, cy - 14.0f * s}, {cx, cy - 4.0f * s}, 1.8f * s, COL_BURGUNDY);
            DrawLineEx({cx, cy + 4.0f * s}, {cx, cy + 14.0f * s}, 1.8f * s, COL_BURGUNDY);
            break;
        }
        case SpecialCardId::Gold: {
            // Gleaming gold bullion bar
            drawTriCCW({cx - 12.0f * s, cy + 6.0f * s}, {cx + 4.0f * s, cy + 10.0f * s}, {cx + 12.0f * s, cy - 2.0f * s}, COL_BRASS);
            drawTriCCW({cx - 12.0f * s, cy + 6.0f * s}, {cx + 12.0f * s, cy - 2.0f * s}, {cx - 2.0f * s, cy - 8.0f * s}, COL_GOLD_LIGHT);
            DrawLineEx({cx - 12.0f * s, cy + 6.0f * s}, {cx - 2.0f * s, cy - 8.0f * s}, 1.4f, COL_OAK_DEEP);
            DrawLineEx({cx - 2.0f * s, cy - 8.0f * s}, {cx + 12.0f * s, cy - 2.0f * s}, 1.4f, COL_OAK_DEEP);
            DrawLineEx({cx + 12.0f * s, cy - 2.0f * s}, {cx + 4.0f * s, cy + 10.0f * s}, 1.4f, COL_OAK_DEEP);
            break;
        }
        case SpecialCardId::FistOfDollars: {
            // Fanned bills + clenched gauntlet silhouette
            DrawRectanglePro(Rectangle{cx, cy - 2.0f * s, 18.0f * s, 10.0f * s}, {9.0f * s, 5.0f * s}, -22.0f, Color{112, 138, 92, 255});
            DrawRectanglePro(Rectangle{cx, cy - 1.0f * s, 18.0f * s, 10.0f * s}, {9.0f * s, 5.0f * s}, 18.0f, Color{140, 168, 114, 255});
            DrawRectangleRounded({cx - 6.0f * s, cy - 5.0f * s, 12.0f * s, 11.0f * s}, 0.35f, 4, COL_GOLD_LIGHT);
            DrawRectangleRoundedLinesEx({cx - 6.0f * s, cy - 5.0f * s, 12.0f * s, 11.0f * s}, 0.35f, 4, 1.3f, COL_OAK_DEEP);
            DrawRectangle(static_cast<int>(cx - 3.5f * s), static_cast<int>(cy + 6.0f * s),
                          static_cast<int>(7.0f * s), static_cast<int>(7.0f * s), COL_GOLD_MUTED);
            break;
        }
        default:
            break;
    }
}

void drawLeftInventorySidebar(const GameState& state, const UiState& uiState) {
    // Persistent Items / Power-Ups sidebar (x=42, y=218, w=184, h=398)
    Rectangle panel = {42, 218, 184, 398};
    DrawRectangleRounded({panel.x + 3, panel.y + 4, panel.width, panel.height}, 0.05f, 6, Color{8, 14, 10, 145});
    DrawRectangleRounded(panel, 0.05f, 6, COL_OAK_DARK);
    DrawRectangleRoundedLinesEx(panel, 0.05f, 6, 2.2f, COL_BRASS);
    drawCornerRivets(panel, 8.0f, 2.6f);

    float cx = panel.x + panel.width * 0.5f;
    drawCenteredText("ITEMS / POWER-UPS", cx, panel.y + 14, 13, COL_GOLD_LIGHT);
    DrawLineEx({panel.x + 14, panel.y + 35}, {panel.x + panel.width - 14, panel.y + 35}, 1.2f, COL_BRASS_DARK);

    for (int i = 0; i < InventoryState::MAX_SLOTS; ++i) {
        Rectangle slot = inventorySlotRect(i);
        if (i < static_cast<int>(state.inventory.items.size())) {
            const InventoryItem& item = state.inventory.items[static_cast<std::size_t>(i)];
            const SpecialCardDef& def = getSpecialCardDef(item.id);
            const bool isLegendary = (def.rarity == ItemRarity::Legendary);
            const bool isHovered = (uiState.hoveredItemSlot == i);
            const bool isSelected = (state.inventory.selectedSlot == i);

            Color slotBg = isLegendary ? Color{68, 18, 20, 255} : Color{48, 30, 18, 255};
            Color borderCol = isSelected ? COL_GOLD_LIGHT : (isHovered ? COL_BRASS : (isLegendary ? COL_BURGUNDY_WARM : COL_BRASS_DARK));
            float borderThick = (isSelected || isHovered) ? 2.2f : 1.3f;

            DrawRectangleRounded(slot, 0.12f, 4, slotBg);
            DrawRectangleRoundedLinesEx(slot, 0.12f, 4, borderThick, borderCol);

            // Illustrated miniature card icon on left
            Rectangle iconBox = {slot.x + 6, slot.y + 5, 36, 48};
            drawSpecialCardArt(item.id, iconBox);

            // Item name + uses/passive badge on right
            float textX = slot.x + 48;
            int nameFont = (std::string(def.name).size() > 13) ? 10 : 11;
            DrawText(def.name, static_cast<int>(textX), static_cast<int>(slot.y + 10), nameFont,
                     isLegendary ? COL_GOLD_LIGHT : COL_PARCHMENT);

            std::string badge = (def.activation == ItemActivation::Passive)
                                    ? "PASSIVE"
                                    : ("USES: " + std::to_string(item.usesRemaining));
            Color badgeCol = (def.activation == ItemActivation::Passive) ? COL_GOLD_MUTED : COL_PARCHMENT_MID;
            DrawText(badge.c_str(), static_cast<int>(textX), static_cast<int>(slot.y + 30), 10, badgeCol);

            if (isLegendary) {
                DrawText("LEGENDARY", static_cast<int>(textX), static_cast<int>(slot.y + 43), 9, Color{234, 150, 134, 255});
            }
        } else {
            DrawRectangleRounded(slot, 0.12f, 4, COL_OAK_DEEP);
            DrawRectangleRoundedLinesEx(slot, 0.12f, 4, 1.2f, COL_BRASS_DARK);
            drawCenteredText("Empty Slot", cx, slot.y + 22, 12, Color{138, 114, 80, 140});
        }
    }
}

void drawInventoryInspector(const GameState& state, const UiState& uiState) {
    int inspectIdx = (state.inventory.selectedSlot >= 0) ? state.inventory.selectedSlot : uiState.hoveredItemSlot;
    if (inspectIdx < 0 || inspectIdx >= static_cast<int>(state.inventory.items.size())) {
        return;
    }

    const InventoryItem& item = state.inventory.items[static_cast<std::size_t>(inspectIdx)];
    const SpecialCardDef& def = getSpecialCardDef(item.id);
    const bool isLegendary = (def.rarity == ItemRarity::Legendary);

    Rectangle box = inventoryInspectorRect(inspectIdx);
    DrawRectangleRounded({box.x + 4, box.y + 6, box.width, box.height}, 0.06f, 6, Color{0, 0, 0, 165});
    DrawRectangleRounded(box, 0.06f, 6, isLegendary ? COL_BURGUNDY_DARK : COL_OAK_DARK);
    DrawRectangleRoundedLinesEx(box, 0.06f, 6, 2.5f, isLegendary ? COL_GOLD_LIGHT : COL_BRASS);

    Rectangle inner = {box.x + 8, box.y + 8, box.width - 16, box.height - 16};
    DrawRectangleRounded(inner, 0.05f, 4, isLegendary ? Color{82, 22, 24, 255} : COL_PARCHMENT);
    DrawRectangleRoundedLinesEx(inner, 0.05f, 4, 1.2f, isLegendary ? COL_GOLD_MUTED : COL_PARCHMENT_EDGE);

    // Larger illustrated card preview
    Rectangle artBox = {inner.x + 10, inner.y + 10, 62, 84};
    drawSpecialCardArt(item.id, artBox);

    float infoX = inner.x + 82;
    float infoW = inner.width - 92;
    Color titleCol = isLegendary ? COL_GOLD_LIGHT : COL_PARCHMENT_INK;
    Color bodyCol = isLegendary ? COL_PARCHMENT : COL_PARCHMENT_INK;
    Color subCol = isLegendary ? COL_GOLD_MUTED : COL_INK_FADED;

    DrawText(def.name, static_cast<int>(infoX), static_cast<int>(inner.y + 12), 16, titleCol);
    std::string rarityStr = isLegendary ? "LEGENDARY" : "STANDARD";
    std::string typeStr = (def.activation == ItemActivation::Passive) ? "PASSIVE" : "CONSUMABLE";
    DrawText((rarityStr + "  |  " + typeStr).c_str(), static_cast<int>(infoX), static_cast<int>(inner.y + 33), 11, subCol);

    drawWrappedText(def.description, infoX, inner.y + 52, infoW, 12, 16.0f, bodyCol);
    drawWrappedText(def.conditionText, inner.x + 10, inner.y + 114, inner.width - 20, 11, 14.0f, subCol);

    if (state.inventory.selectedSlot == inspectIdx) {
        if (def.activation == ItemActivation::Consumable) {
            drawSaloonPlaqueButton(useItemButtonRect(inspectIdx), "USE (STAGE 5)", COL_OAK_MID, COL_OAK_LIGHT, false, 12);
        } else {
            drawCenteredText("Auto-triggers if you would bust", inner.x + inner.width * 0.5f, inner.y + 150, 12, COL_GOLD_LIGHT);
        }
    } else {
        drawCenteredText("Click item to pin / inspect", inner.x + inner.width * 0.5f, inner.y + 152, 11, subCol);
    }
}

void drawTopPlayerResources(const GameState& state) {
    // Top-right player resources rack (x=896, y=42, w=262, h=86)
    Rectangle tray = {896, 42, 262, 86};
    DrawRectangleRounded({tray.x + 3, tray.y + 4, tray.width, tray.height}, 0.08f, 6, Color{8, 14, 10, 145});
    DrawRectangleRounded(tray, 0.08f, 6, COL_OAK_DARK);
    DrawRectangleRoundedLinesEx(tray, 0.08f, 6, 2.2f, COL_BRASS);
    drawCornerRivets(tray, 8.0f, 2.6f);

    float halfW = (tray.width - 26) * 0.5f;
    Rectangle handsSlot = {tray.x + 9, tray.y + 9, halfW, tray.height - 18};
    Rectangle discSlot = {tray.x + 17 + halfW, tray.y + 9, halfW, tray.height - 18};

    DrawRectangleRounded(handsSlot, 0.10f, 4, COL_OAK_DEEP);
    DrawRectangleRoundedLinesEx(handsSlot, 0.10f, 4, 1.2f, COL_BRASS_DARK);
    DrawRectangleRounded(discSlot, 0.10f, 4, COL_OAK_DEEP);
    DrawRectangleRoundedLinesEx(discSlot, 0.10f, 4, 1.2f, COL_BRASS_DARK);

    // Hands remaining + brass poker chip stack
    float hCx = handsSlot.x + halfW * 0.5f;
    drawCenteredText("HANDS", hCx, handsSlot.y + 7, 12, COL_GOLD_MUTED);
    drawCenteredText(std::to_string(state.handsRemaining), hCx - 14, handsSlot.y + 27, 26, COL_PARCHMENT);
    for (int i = 0; i < std::min(state.handsRemaining, 5); ++i) {
        DrawCircle(static_cast<int>(hCx + 20), static_cast<int>(handsSlot.y + 47 - i * 4), 7.5f, COL_BRASS);
        DrawCircleLines(static_cast<int>(hCx + 20), static_cast<int>(handsSlot.y + 47 - i * 4), 7.5f, COL_GOLD_LIGHT);
    }

    // Discards remaining + burgundy wax token stack
    float dCx = discSlot.x + halfW * 0.5f;
    drawCenteredText("DISCARDS", dCx, discSlot.y + 7, 12, Color{208, 146, 138, 255});
    drawCenteredText(std::to_string(state.discardsRemaining), dCx - 14, discSlot.y + 27, 26, COL_PARCHMENT);
    for (int i = 0; i < std::min(state.discardsRemaining, 5); ++i) {
        DrawCircle(static_cast<int>(dCx + 20), static_cast<int>(discSlot.y + 47 - i * 4), 7.5f, COL_BURGUNDY);
        DrawCircleLines(static_cast<int>(dCx + 20), static_cast<int>(discSlot.y + 47 - i * 4), 7.5f, COL_GOLD_MUTED);
    }
}

void drawTopHandPreviewSlip(const GameState& state, const ScoreBreakdown& previewScore) {
    // Aged parchment hand evaluation slip (x=242, y=42, w=638, h=86)
    Rectangle slip = {242, 42, 638, 86};
    DrawRectangleRounded({slip.x + 3, slip.y + 4, slip.width, slip.height}, 0.08f, 6, Color{8, 14, 10, 135});
    DrawRectangleRounded(slip, 0.08f, 6, COL_PARCHMENT);
    DrawRectangleRoundedLinesEx(slip, 0.08f, 6, 2.0f, COL_BRASS_DARK);
    DrawRectangleRoundedLinesEx({slip.x + 4, slip.y + 4, slip.width - 8, slip.height - 8}, 0.06f, 6, 1.0f, COL_PARCHMENT_EDGE);
    drawCornerRivets(slip, 9.0f, 2.4f);

    int selCount = countSelected(state);
    const HandEvalResult& eval = previewScore.eval;
    if (eval.type != PokerHandType::None) {
        std::string subLine = "SELECTED " + std::to_string(selCount) + " / 5";
        if (previewScore.multiGain > 0) {
            subLine += "   [+" + std::to_string(previewScore.multiGain) + " MULTI!]";
        }
        DrawText(subLine.c_str(),
                 static_cast<int>(slip.x + 22), static_cast<int>(slip.y + 14), 12,
                 (previewScore.multiGain > 0) ? COL_BURGUNDY : COL_INK_FADED);
        DrawText(eval.name.c_str(),
                 static_cast<int>(slip.x + 22), static_cast<int>(slip.y + 34), 25, COL_PARCHMENT_INK);

        Rectangle chipsSeal = {slip.x + 292, slip.y + 18, 126, 48};
        DrawRectangleRounded(chipsSeal, 0.16f, 4, COL_OAK_DARK);
        DrawRectangleRoundedLinesEx(chipsSeal, 0.16f, 4, 1.5f, COL_BRASS);
        drawCenteredText("CHIPS", chipsSeal.x + 63, chipsSeal.y + 5, 11, COL_GOLD_MUTED);
        std::string chipStr = std::to_string(eval.baseChips) + "+" + std::to_string(eval.cardChips) +
                              "=" + std::to_string(eval.totalChips);
        drawCenteredText(chipStr, chipsSeal.x + 63, chipsSeal.y + 21, 17, COL_PARCHMENT);

        drawCenteredText("x", slip.x + 432, slip.y + 31, 20, COL_PARCHMENT_INK);

        Rectangle multSeal = {slip.x + 446, slip.y + 18, 76, 48};
        DrawRectangleRounded(multSeal, 0.16f, 4, COL_BURGUNDY);
        DrawRectangleRoundedLinesEx(multSeal, 0.16f, 4, 1.5f, COL_GOLD_MUTED);
        drawCenteredText("MULT", multSeal.x + 38, multSeal.y + 5, 11, COL_PARCHMENT_MID);
        drawCenteredText(std::to_string(previewScore.finalMult), multSeal.x + 38, multSeal.y + 21, 19, COL_GOLD_LIGHT);

        drawCenteredText("=", slip.x + 536, slip.y + 31, 20, COL_PARCHMENT_INK);
        if (state.scoring.doubleDownArmed && !previewScore.doubleDownWon) {
            drawCenteredText("-" + std::to_string(previewScore.doubleDownPenalty),
                             slip.x + 586, slip.y + 28, 22, COL_BURGUNDY);
        } else {
            drawCenteredText("+" + std::to_string(previewScore.finalHandScore),
                             slip.x + 586, slip.y + 28, 24, COL_BURGUNDY);
        }
    } else {
        drawCenteredText("CARDS IN PLAY  -  CHOOSE UP TO FIVE", slip.x + slip.width * 0.5f, slip.y + 20, 18, COL_PARCHMENT_INK);
        drawCenteredText("Left-click cards to hold, right-click felt to clear selection", slip.x + slip.width * 0.5f, slip.y + 48, 14, COL_INK_FADED);
    }
}

void drawCenterCardsZone(const GameState& state, const UiState& uiState) {
    // Subtle stitched playing area frame (x=242, y=140, w=716, h=398)
    Rectangle zone = {PLAY_AREA_X, 140, PLAY_AREA_W, 398};
    DrawRectangleRoundedLinesEx(zone, 0.04f, 8, 1.4f, Color{142, 112, 58, 95});

    float centerX = PLAY_AREA_X + PLAY_AREA_W * 0.5f;
    int selCount = countSelected(state);
    std::string header = "CARDS IN PLAY  (" + std::to_string(selCount) + " / 5 SELECTED)";
    drawCenteredText(header, centerX, 152, 14, Color{208, 190, 152, 200});

    if (state.bannerTimer > 0.0f && !state.lastActionBanner.empty()) {
        Rectangle banner = {centerX - 165.0f, 178.0f, 330.0f, 32.0f};
        DrawRectangleRounded(banner, 0.30f, 6, COL_BURGUNDY_DARK);
        DrawRectangleRoundedLinesEx(banner, 0.30f, 6, 1.8f, COL_GOLD_LIGHT);
        drawCenteredText(state.lastActionBanner, centerX, banner.y + 8, 16, COL_GOLD_LIGHT);
    }

    for (std::size_t i = 0; i < state.hand.size(); ++i) {
        bool hovered = (static_cast<int>(i) == uiState.hoveredCardIndex);
        float lift = (i < uiState.cardLift.size()) ? uiState.cardLift[i] : 0.0f;
        Rectangle r = cardRect(i, state.hand.size(), lift);
        drawPlayingCard(state.hand[i], r, hovered);
    }

    bool canClear = (state.phase == RoundPhase::Playing && selCount > 0);
    drawSaloonPlaqueButton(clearButtonRect(), "CLEAR", COL_OAK_MID, COL_OAK_LIGHT, canClear, 14);

    Color sortRankCol = state.sortByRank ? COL_OAK_LIGHT : COL_OAK_DARK;
    Color sortSuitCol = !state.sortByRank ? COL_OAK_LIGHT : COL_OAK_DARK;
    drawSaloonPlaqueButton(sortRankButtonRect(), "SORT: RANK", sortRankCol, COL_OAK_MID, true, 13);
    drawSaloonPlaqueButton(sortSuitButtonRect(), "SORT: SUIT", sortSuitCol, COL_OAK_MID, true, 13);
}

void drawBottomScoringLedger(const GameState& state, const ScoreBreakdown& previewScore) {
    // Open leather & parchment scoring ledger at bottom center (x=242, y=552, w=716, h=128)
    Rectangle cover = {242, 552, 716, 128};
    DrawRectangleRounded({cover.x + 3, cover.y + 5, cover.width, cover.height}, 0.06f, 6, Color{8, 14, 10, 150});
    DrawRectangleRounded(cover, 0.06f, 6, COL_OAK_DARK);
    DrawRectangleRoundedLinesEx(cover, 0.06f, 6, 2.4f, COL_BRASS);
    drawCornerRivets(cover, 8.0f, 2.8f);

    // Three aged parchment ledger panels inside the bottom scoreboard
    Rectangle scorePage = {cover.x + 12, cover.y + 10, 196, 94};
    Rectangle targetPage = {cover.x + 216, cover.y + 10, 196, 94};
    Rectangle bonusPage = {cover.x + 420, cover.y + 10, 284, 94};

    DrawRectangleRounded(scorePage, 0.06f, 4, COL_PARCHMENT);
    DrawRectangleRounded(targetPage, 0.06f, 4, COL_PARCHMENT);
    DrawRectangleRounded(bonusPage, 0.06f, 4, COL_PARCHMENT_MID);

    // Current Score
    float sCx = scorePage.x + scorePage.width * 0.5f;
    drawCenteredText("CURRENT SCORE", sCx, scorePage.y + 12, 12, COL_INK_FADED);
    Color scoreCol = (state.score >= state.targetScore) ? Color{28, 92, 44, 255} : COL_PARCHMENT_INK;
    drawCenteredText(std::to_string(state.score), sCx, scorePage.y + 38, 32, scoreCol);

    // Target Score
    float tCx = targetPage.x + targetPage.width * 0.5f;
    drawCenteredText("TARGET SCORE", tCx, targetPage.y + 12, 12, COL_INK_FADED);
    drawCenteredText(std::to_string(state.targetScore), tCx, targetPage.y + 38, 32, COL_BURGUNDY);

    // Current Multi & Active Scoring Bonuses
    float bCx = bonusPage.x + bonusPage.width * 0.5f;
    drawCenteredText("MULTI & ACTIVE BONUSES", bCx, bonusPage.y + 8, 11, COL_INK_FADED);

    std::string multiLine = "ROUND MULTI: +" + std::to_string(state.scoring.roundMultiBonus);
    if (previewScore.eval.type != PokerHandType::None) {
        multiLine += "  |  HAND MULT: x" + std::to_string(previewScore.finalMult);
    }
    drawCenteredText(multiLine, bCx, bonusPage.y + 27, 13, COL_BURGUNDY);

    std::string bonusText;
    if (state.scoring.doubleDownArmed) {
        bonusText = "WAGER: Beat " + std::to_string(state.scoring.previousHandValue) + " (2x Mult / -15%)";
    } else if (state.scoring.nextHandMultMultiplier > 1) {
        bonusText = "Fist of Dollars: x" + std::to_string(state.scoring.nextHandMultMultiplier) + " Mult!";
    } else if (state.scoring.nextHandBonusMult > 0) {
        bonusText = "Next Hand Bonus: +" + std::to_string(state.scoring.nextHandBonusMult) + " Mult";
    } else if (state.scoring.iCountTwoBonus > 0) {
        bonusText = "I Count Two: +" + std::to_string(state.scoring.iCountTwoBonus) + " pts";
    } else if (previewScore.multiGain > 0) {
        bonusText = previewScore.consecutiveHandTriggered && previewScore.faceCardsTriggered
                        ? "Multi Trigger: Repeat + 3+ Face!"
                        : (previewScore.consecutiveHandTriggered ? "Multi Trigger: Repeat Hand (+1)"
                                                                 : "Multi Trigger: 3+ Face/Ace (+1)");
    } else if (state.scoring.hasPreviousHand) {
        bonusText = "Prev Hand Value: " + std::to_string(state.scoring.previousHandValue) + " pts";
    } else {
        bonusText = "Repeat hand or 3+ Face/Ace -> +1 Multi";
    }
    drawCenteredText(bonusText, bCx, bonusPage.y + 56, 12, COL_PARCHMENT_INK);

    // Brass progress bar spanning bottom of the ledger
    float barX = cover.x + 14;
    float barY = cover.y + cover.height - 14;
    float barW = cover.width - 28;
    float progress = (state.targetScore > 0)
                         ? std::min(1.0f, static_cast<float>(state.score) / static_cast<float>(state.targetScore))
                         : 0.0f;
    DrawRectangleRounded({barX, barY, barW, 7}, 0.5f, 4, COL_OAK_DEEP);
    if (progress > 0.0f) {
        DrawRectangleRounded({barX, barY, std::max(8.0f, barW * progress), 7}, 0.5f, 4, COL_GOLD_MUTED);
    }
}

void drawDoubleDownPanel(const GameState& state) {
    // Bottom-right Double Down! wager plaque (x=974, y=552, w=184, h=128)
    Rectangle rect = doubleDownButtonRect();
    Vector2 mouse = GetMousePosition();
    bool canArm = (state.phase == RoundPhase::Playing && state.handsRemaining > 0 && state.scoring.hasPreviousHand);
    bool hovered = canArm && CheckCollisionPointRec(mouse, rect);
    bool armed = state.scoring.doubleDownArmed;

    Color fill = armed ? COL_BURGUNDY : (canArm ? (hovered ? COL_OAK_LIGHT : COL_BURGUNDY_DARK) : Color{40, 26, 22, 220});
    Color border = armed ? COL_GOLD_LIGHT : (hovered ? COL_GOLD_MUTED : (canArm ? COL_BRASS : COL_OAK_LIGHT));

    DrawRectangleRounded({rect.x + 3, rect.y + 5, rect.width, rect.height}, 0.08f, 6, Color{8, 14, 10, 150});
    DrawRectangleRounded(rect, 0.08f, 6, fill);
    DrawRectangleRoundedLinesEx(rect, 0.08f, 6, armed ? 3.0f : 2.4f, border);
    DrawRectangleRoundedLinesEx({rect.x + 5, rect.y + 5, rect.width - 10, rect.height - 10}, 0.06f, 6, 1.0f,
                                armed ? COL_GOLD_MUTED : Color{120, 72, 62, 180});
    drawCornerRivets(rect, 9.0f, 2.8f);

    float cx = rect.x + rect.width * 0.5f;
    drawCenteredText("DOUBLE DOWN!", cx, rect.y + 18, 18, armed ? COL_GOLD_LIGHT : COL_PARCHMENT);
    DrawLineEx({rect.x + 20, rect.y + 46}, {rect.x + rect.width - 20, rect.y + 46}, 1.2f,
               armed ? COL_GOLD_MUTED : COL_BRASS_DARK);

    if (armed) {
        drawCenteredText("ACTIVE WAGER", cx, rect.y + 56, 14, COL_GOLD_LIGHT);
        drawCenteredText("Beat " + std::to_string(state.scoring.previousHandValue) + " pts", cx, rect.y + 78, 14, COL_PARCHMENT);
        drawCenteredText("Win: 2x | Lose: -15%", cx, rect.y + 98, 11, COL_PARCHMENT_MID);
    } else if (state.scoring.hasPreviousHand) {
        drawCenteredText("Click to Wager", cx, rect.y + 58, 13, COL_GOLD_MUTED);
        drawCenteredText("Beat " + std::to_string(state.scoring.previousHandValue) + " pts", cx, rect.y + 79, 13, COL_PARCHMENT);
        drawCenteredText("Win: 2x | Lose: -15%", cx, rect.y + 99, 11, COL_PARCHMENT_MID);
    } else {
        drawCenteredText("No active wager", cx, rect.y + 62, 13, COL_PARCHMENT_MID);
        drawCenteredText("Play 1 hand first", cx, rect.y + 84, 12, Color{198, 168, 128, 175});
    }
}

void drawHandGuideOverlay() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Color{10, 6, 4, 170});

    Rectangle modal = {300, 84, 600, 552};
    DrawRectangleRounded({modal.x + 5, modal.y + 7, modal.width, modal.height}, 0.04f, 8, Color{0, 0, 0, 175});
    DrawRectangleRounded(modal, 0.04f, 8, COL_OAK_DARK);
    DrawRectangleRoundedLinesEx(modal, 0.04f, 8, 3.0f, COL_BRASS);

    Rectangle page = {modal.x + 14, modal.y + 14, modal.width - 28, modal.height - 28};
    DrawRectangleRounded(page, 0.03f, 6, COL_PARCHMENT);
    DrawRectangleRoundedLinesEx(page, 0.03f, 6, 1.5f, COL_PARCHMENT_EDGE);
    drawCornerRivets(modal, 10.0f, 3.5f);

    float cx = modal.x + modal.width * 0.5f;
    drawCenteredText("SALOON HOUSE RULES & PAYOUTS", cx, page.y + 18, 21, COL_PARCHMENT_INK);
    drawCenteredText("Score = (Base Chips + Scoring Card Chips) x Mult", cx, page.y + 46, 14, COL_INK_FADED);
    DrawLineEx({page.x + 28, page.y + 68}, {page.x + page.width - 28, page.y + 68}, 1.5f, COL_BRASS_DARK);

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

    float y = page.y + 82;
    for (const Row& r : rows) {
        DrawRectangleRounded({page.x + 28, y, page.width - 56, 33}, 0.2f, 4, COL_PARCHMENT_MID);
        DrawRectangleRoundedLinesEx({page.x + 28, y, page.width - 56, 33}, 0.2f, 4, 1.0f, COL_PARCHMENT_EDGE);
        DrawText(r.name, static_cast<int>(page.x + 44), static_cast<int>(y + 8), 16, COL_PARCHMENT_INK);
        int fw = MeasureText(r.formula, 16);
        DrawText(r.formula, static_cast<int>(page.x + page.width - 44 - fw), static_cast<int>(y + 8), 16, COL_BURGUNDY);
        y += 40;
    }

    drawCenteredText("Card Chips: 2-10 = Face Value  |  J, Q, K = 10  |  A = 11", cx, page.y + 452, 14, COL_PARCHMENT_INK);
    drawCenteredText("Click anywhere to return to the table", cx, page.y + 482, 14, COL_INK_FADED);
}

void drawRoundOverlay(const GameState& state) {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Color{10, 6, 4, 185});

    Rectangle modal = {SCREEN_WIDTH * 0.5f - 235.0f, SCREEN_HEIGHT * 0.5f - 160.0f, 470.0f, 320.0f};
    DrawRectangleRounded({modal.x + 5, modal.y + 8, modal.width, modal.height}, 0.05f, 8, Color{0, 0, 0, 180});
    DrawRectangleRounded(modal, 0.05f, 8, COL_OAK_DARK);

    bool won = (state.phase == RoundPhase::RoundWon);
    DrawRectangleRoundedLinesEx(modal, 0.05f, 8, 3.0f, won ? COL_GOLD_MUTED : COL_BURGUNDY_WARM);

    Rectangle parchment = {modal.x + 14, modal.y + 14, modal.width - 28, modal.height - 28};
    DrawRectangleRounded(parchment, 0.04f, 6, COL_PARCHMENT);
    DrawRectangleRoundedLinesEx(parchment, 0.04f, 6, 1.5f, COL_PARCHMENT_EDGE);
    drawCornerRivets(modal, 10.0f, 3.5f);

    float cx = SCREEN_WIDTH * 0.5f;
    if (won) {
        drawCenteredText("ROUND " + std::to_string(state.round) + " CLEARED", cx, parchment.y + 24, 28, COL_PARCHMENT_INK);
        drawCenteredText("You took the pot at the saloon table.", cx, parchment.y + 62, 16, COL_INK_FADED);
    } else {
        drawCenteredText("BUSTED - GAME OVER", cx, parchment.y + 24, 28, COL_BURGUNDY);
        drawCenteredText("Out of hands before reaching the target.", cx, parchment.y + 62, 16, COL_INK_FADED);
    }

    DrawLineEx({parchment.x + 34, parchment.y + 94}, {parchment.x + parchment.width - 34, parchment.y + 94}, 1.5f, COL_BRASS_DARK);

    drawCenteredText("SCORE: " + std::to_string(state.score) + "  /  TARGET: " + std::to_string(state.targetScore),
                     cx, parchment.y + 114, 20, COL_PARCHMENT_INK);

    if (won) {
        drawCenteredText("Next Round Target: " + std::to_string(targetForRound(state.round + 1)),
                         cx, parchment.y + 142, 16, COL_BURGUNDY);

        if (state.hasRoundReward) {
            const SpecialCardDef& reward = getSpecialCardDef(state.lastRoundReward);
            Rectangle rewardBox = {parchment.x + 42, parchment.y + 168, parchment.width - 84, 58};
            DrawRectangleRounded(rewardBox, 0.12f, 4, COL_PARCHMENT_MID);
            DrawRectangleRoundedLinesEx(rewardBox, 0.12f, 4, 1.4f, COL_BRASS_DARK);
            drawSpecialCardArt(state.lastRoundReward, {rewardBox.x + 10, rewardBox.y + 5, 34, 48});
            DrawText("SPOILS ACQUIRED:", static_cast<int>(rewardBox.x + 54), static_cast<int>(rewardBox.y + 10), 11, COL_INK_FADED);
            DrawText(reward.name, static_cast<int>(rewardBox.x + 54), static_cast<int>(rewardBox.y + 26), 16,
                     (reward.rarity == ItemRarity::Legendary) ? COL_BURGUNDY : COL_PARCHMENT_INK);
        } else {
            drawCenteredText("Inventory Full (5 / 5 items)", cx, parchment.y + 186, 14, COL_INK_FADED);
        }

        drawSaloonPlaqueButton(overlayActionButtonRect(), "NEXT ROUND", COL_FELT_BASE, COL_FELT_WARM, true, 19);
    } else {
        drawCenteredText("Reached Round " + std::to_string(state.round), cx, parchment.y + 150, 17, COL_BURGUNDY);
        drawSaloonPlaqueButton(overlayActionButtonRect(), "PLAY AGAIN", COL_BURGUNDY, COL_BURGUNDY_WARM, true, 19);
    }
}

}  // namespace

void updateAnimations(const GameState& state, UiState& uiState, float dt) {
    const float speed = std::min(1.0f, 14.0f * dt);
    for (std::size_t i = 0; i < uiState.cardLift.size(); ++i) {
        float target = 0.0f;
        if (i < state.hand.size()) {
            if (state.hand[i].selected) {
                target = 22.0f;
            } else if (static_cast<int>(i) == uiState.hoveredCardIndex) {
                target = 7.0f;
            }
        }
        uiState.cardLift[i] += (target - uiState.cardLift[i]) * speed;
    }
}

Rectangle cardRect(std::size_t index, std::size_t handSize, float liftOffset) {
    if (handSize == 0) {
        return Rectangle{0, 0, 0, 0};
    }
    float totalW = static_cast<float>(handSize) * CARD_W + static_cast<float>(handSize - 1) * CARD_GAP;
    float startX = PLAY_AREA_X + (PLAY_AREA_W - totalW) * 0.5f;
    float x = startX + static_cast<float>(index) * (CARD_W + CARD_GAP);

    float mid = (static_cast<float>(handSize) - 1.0f) * 0.5f;
    float dist = std::abs(static_cast<float>(index) - mid);
    float norm = (mid > 0.0f) ? (dist / mid) : 0.0f;
    float arcOffset = norm * norm * 7.0f;

    float y = 266.0f + arcOffset - liftOffset;
    return Rectangle{x, y, CARD_W, CARD_H};
}

Rectangle inventorySlotRect(int slotIndex) {
    return Rectangle{56.0f, 264.0f + static_cast<float>(slotIndex) * 67.0f, 156.0f, 58.0f};
}

Rectangle inventoryInspectorRect(int slotIndex) {
    Rectangle slot = inventorySlotRect(slotIndex);
    float y = std::clamp(slot.y - 24.0f, 144.0f, static_cast<float>(SCREEN_HEIGHT) - 210.0f);
    return Rectangle{236.0f, y, 340.0f, 190.0f};
}

Rectangle useItemButtonRect(int slotIndex) {
    Rectangle box = inventoryInspectorRect(slotIndex);
    return Rectangle{box.x + box.width - 144.0f, box.y + box.height - 42.0f, 126.0f, 28.0f};
}

Rectangle playButtonRect() {
    return Rectangle{974, 240, 184, 68};
}

Rectangle discardButtonRect() {
    return Rectangle{974, 326, 184, 68};
}

Rectangle clearButtonRect() {
    return Rectangle{378, 456, 128, 42};
}

Rectangle sortRankButtonRect() {
    return Rectangle{524, 456, 144, 42};
}

Rectangle sortSuitButtonRect() {
    return Rectangle{686, 456, 144, 42};
}

Rectangle guideButtonRect() {
    return Rectangle{42, 624, 184, 56};
}

Rectangle doubleDownButtonRect() {
    return Rectangle{974, 552, 184, 128};
}

Rectangle overlayActionButtonRect() {
    return Rectangle{SCREEN_WIDTH * 0.5f - 110.0f, SCREEN_HEIGHT * 0.5f + 62.0f, 220.0f, 52.0f};
}

void drawGame(const GameState& state, const ScoreBreakdown& previewScore, const UiState& uiState) {
    drawSaloonTableEnvironment();
    drawTopLeftGameInfo(state);
    drawLeftInventorySidebar(state, uiState);
    drawSaloonPlaqueButton(guideButtonRect(), "RULES", COL_OAK_MID, COL_OAK_LIGHT, true, 18);

    drawTopHandPreviewSlip(state, previewScore);
    drawTopPlayerResources(state);
    drawCenterCardsZone(state, uiState);

    int selCount = countSelected(state);
    bool canPlay = (state.phase == RoundPhase::Playing && selCount >= 1 && selCount <= 5 && state.handsRemaining > 0);
    bool canDiscard = (state.phase == RoundPhase::Playing && selCount >= 1 && selCount <= 5 && state.discardsRemaining > 0);

    drawSaloonPlaqueButton(playButtonRect(), "PLAY HAND", COL_FELT_WARM, Color{42, 88, 58, 255}, canPlay, 19);
    drawSaloonPlaqueButton(discardButtonRect(), "DISCARD", COL_BURGUNDY, COL_BURGUNDY_WARM, canDiscard, 19);

    drawBottomScoringLedger(state, previewScore);
    drawDoubleDownPanel(state);

    if (state.phase == RoundPhase::Playing && !uiState.showHandGuide) {
        drawInventoryInspector(state, uiState);
    }

    if (uiState.showHandGuide && state.phase == RoundPhase::Playing) {
        drawHandGuideOverlay();
    }

    if (state.phase == RoundPhase::RoundWon || state.phase == RoundPhase::GameOver) {
        drawRoundOverlay(state);
    }
}

}  // namespace ui
