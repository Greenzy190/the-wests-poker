#include "render.hpp"
#include "poker.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace ui {

namespace {

// Old West Saloon Palette: Dark Oak, Warm Brown, Aged Parchment, Brass, Muted Gold, Subdued Burgundy
const Color COL_OAK_DEEP      = {24, 14, 8, 255};
const Color COL_OAK_DARK      = {38, 22, 12, 255};
const Color COL_OAK_MID       = {58, 34, 19, 255};
const Color COL_OAK_LIGHT     = {78, 47, 27, 255};
const Color COL_OAK_GRAIN     = {30, 17, 9, 175};

const Color COL_FELT_BASE     = {22, 48, 34, 255};
const Color COL_FELT_WARM     = {30, 62, 43, 255};
const Color COL_FELT_SHADOW   = {14, 32, 22, 255};
const Color COL_FELT_STITCH   = {138, 108, 56, 140};

const Color COL_BRASS_DARK    = {110, 82, 38, 255};
const Color COL_BRASS         = {168, 128, 60, 255};
const Color COL_GOLD_MUTED    = {206, 168, 92, 255};
const Color COL_GOLD_LIGHT    = {232, 198, 124, 255};

const Color COL_PARCHMENT     = {234, 220, 188, 255};
const Color COL_PARCHMENT_MID = {216, 196, 156, 255};
const Color COL_PARCHMENT_EDGE= {184, 158, 114, 255};
const Color COL_PARCHMENT_INK = {44, 30, 20, 255};
const Color COL_INK_FADED     = {108, 86, 58, 255};

const Color COL_BURGUNDY_DARK = {68, 20, 22, 255};
const Color COL_BURGUNDY      = {108, 32, 34, 255};
const Color COL_BURGUNDY_WARM = {134, 44, 44, 255};

const Color COL_INK_BLACK     = {32, 25, 20, 255};
const Color COL_INK_RED       = {132, 30, 28, 255};

constexpr float CARD_W = 90.0f;
constexpr float CARD_H = 136.0f;
constexpr float CARD_GAP = 10.0f;
constexpr float FELT_X = 38.0f;
constexpr float FELT_Y = 38.0f;
constexpr float FELT_W = 924.0f;
constexpr float FELT_H = 624.0f;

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

void drawBrassRivet(float x, float y, float radius = 3.5f) {
    DrawCircle(static_cast<int>(x + 0.5f), static_cast<int>(y + 1.0f), radius, COL_OAK_DEEP);
    DrawCircle(static_cast<int>(x), static_cast<int>(y), radius, COL_BRASS);
    DrawCircle(static_cast<int>(x - radius * 0.25f), static_cast<int>(y - radius * 0.25f), radius * 0.4f, COL_GOLD_LIGHT);
}

void drawCornerRivets(Rectangle rect, float inset = 8.0f, float radius = 3.2f) {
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
    DrawRectangleLinesEx(artBox, 1.5f, inkColor);

    Rectangle inner = {artBox.x + 3.0f, artBox.y + 3.0f, artBox.width - 6.0f, artBox.height - 6.0f};
    DrawRectangleLinesEx(inner, 1.0f, COL_PARCHMENT_EDGE);

    // Engraved woodcut corner notches
    const float n = 5.0f;
    DrawLineEx({artBox.x, artBox.y + n}, {artBox.x + n, artBox.y}, 1.5f, inkColor);
    DrawLineEx({artBox.x + artBox.width - n, artBox.y}, {artBox.x + artBox.width, artBox.y + n}, 1.5f, inkColor);
    DrawLineEx({artBox.x, artBox.y + artBox.height - n}, {artBox.x + n, artBox.y + artBox.height}, 1.5f, inkColor);
    DrawLineEx({artBox.x + artBox.width - n, artBox.y + artBox.height}, {artBox.x + artBox.width, artBox.y + artBox.height - n}, 1.5f, inkColor);

    // Subtle vintage horizontal woodcut hatch lines in upper corners
    for (int i = 0; i < 4; ++i) {
        float y = artBox.y + 7.0f + i * 3.0f;
        DrawLineEx({artBox.x + 5.0f, y}, {artBox.x + 12.0f - i, y}, 1.0f, Color{138, 114, 80, 120});
        DrawLineEx({artBox.x + artBox.width - 12.0f + i, y}, {artBox.x + artBox.width - 5.0f, y}, 1.0f, Color{138, 114, 80, 120});
    }
}

// Draws a crisp pixel-art sprite centered inside artBox at integer pixel scale.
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
        (artBox.width - 4.0f) / static_cast<float>(colCount),
        (artBox.height - 6.0f) / static_cast<float>(rowCount))));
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
        case 'H': return Color{92, 38, 25, 255};     // Cowboy hat brown
        case 'h': return Color{122, 54, 36, 255};    // Cowboy hat highlight
        case 'D': return Color{52, 20, 14, 255};     // Deep shadow / crease
        case 'B': return Color{24, 16, 14, 255};     // Dark leather hatband
        case 'R': return Color{158, 24, 24, 255};    // Crimson bandana
        case 'r': return Color{190, 42, 36, 255};    // Crimson highlight
        case 'K': return Color{108, 16, 18, 255};    // Deep crimson shadow
        default:  return Color{0, 0, 0, 0};
    }
}

// Floating pixel-art cowboy hat & bandana (no head, face, or body)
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

    // Corset & shawl shoulder silhouette
    drawTriCCW({cx - 22, bottom}, {cx + 22, bottom}, {cx, cy + 9}, sil);
    DrawRectangle(static_cast<int>(cx - 14), static_cast<int>(cy + 22), 28, static_cast<int>(bottom - (cy + 22)), sil);

    // Victorian shawl neckline & bodice lace outlines
    DrawLineEx({cx - 15, cy + 20}, {cx, cy + 29}, 1.5f, COL_PARCHMENT_MID);
    DrawLineEx({cx + 15, cy + 20}, {cx, cy + 29}, 1.5f, COL_PARCHMENT_MID);
    DrawLineEx({cx, cy + 24}, {cx, bottom - 2}, 1.2f, COL_GOLD_MUTED);

    // Cameo brooch outline
    DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy + 22), 4.0f, COL_GOLD_LIGHT);
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy + 22), 2.0f, accent);

    // Swept-up hair & blank head/neck silhouette (no facial details)
    DrawRectangle(static_cast<int>(cx - 4), static_cast<int>(cy + 6), 8, 9, sil);
    DrawCircle(static_cast<int>(cx - 8), static_cast<int>(cy + 1), 6.0f, sil);
    DrawCircle(static_cast<int>(cx + 8), static_cast<int>(cy + 1), 6.0f, sil);
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy - 2), 10.0f, sil);
    DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy - 2), 10.5f, COL_PARCHMENT_INK);

    // Victorian plumed saloon hat silhouette + layered feather outline
    DrawRectangleRounded(Rectangle{cx - 12, cy - 23, 24, 12}, 0.45f, 6, accent);
    DrawRectangleRoundedLinesEx(Rectangle{cx - 12, cy - 23, 24, 12}, 0.45f, 6, 1.2f, COL_INK_BLACK);
    DrawRectangleRounded(Rectangle{cx - 23, cy - 13, 46, 5.0f}, 0.8f, 6, sil);
    DrawLineEx({cx - 20, cy - 10.5f}, {cx + 20, cy - 10.5f}, 1.0f, COL_GOLD_MUTED);

    // Sweeping ostrich plume silhouette & outline
    DrawCircle(static_cast<int>(cx + 9), static_cast<int>(cy - 24), 5.5f, COL_PARCHMENT);
    DrawCircleLines(static_cast<int>(cx + 9), static_cast<int>(cy - 24), 5.5f, sil);
    DrawCircle(static_cast<int>(cx + 16), static_cast<int>(cy - 20), 4.5f, COL_PARCHMENT);
    DrawCircleLines(static_cast<int>(cx + 16), static_cast<int>(cy - 20), 4.5f, sil);
    DrawLineEx({cx - 4, cy - 16}, {cx + 18, cy - 24}, 1.4f, COL_INK_BLACK);
}

void drawDeputyJackArt(Rectangle artBox, Color suitColor) {
    drawEngravedPortraitFrame(artBox, COL_PARCHMENT_INK);

    float cx = artBox.x + artBox.width * 0.5f;
    float cy = artBox.y + artBox.height * 0.5f;
    float bottom = artBox.y + artBox.height - 4.0f;

    Color sil = COL_INK_BLACK;
    Color accent = (suitColor.r > 90) ? COL_BURGUNDY : COL_BRASS_DARK;

    // Vest & shirt shoulder silhouette
    drawTriCCW({cx - 22, bottom}, {cx + 22, bottom}, {cx, cy + 8}, sil);
    DrawRectangle(static_cast<int>(cx - 16), static_cast<int>(cy + 19), 32, static_cast<int>(bottom - (cy + 19)), sil);

    // Vest V-neck & button line outlines
    DrawLineEx({cx - 9, cy + 13}, {cx, cy + 28}, 1.4f, COL_PARCHMENT_MID);
    DrawLineEx({cx + 9, cy + 13}, {cx, cy + 28}, 1.4f, COL_PARCHMENT_MID);
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy + 31), 1.5f, COL_GOLD_MUTED);
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy + 36), 1.5f, COL_GOLD_MUTED);

    // Deputy neckerchief outline
    drawTriCCW({cx - 8, cy + 11}, {cx + 8, cy + 11}, {cx, cy + 20}, accent);
    DrawLineEx({cx - 8, cy + 11}, {cx, cy + 20}, 1.0f, COL_PARCHMENT);
    DrawLineEx({cx + 8, cy + 11}, {cx, cy + 20}, 1.0f, COL_PARCHMENT);

    // Blank head & neck silhouette (zero facial details)
    DrawRectangle(static_cast<int>(cx - 4.5f), static_cast<int>(cy + 5), 9, 8, sil);
    DrawCircle(static_cast<int>(cx), static_cast<int>(cy - 2), 10.0f, sil);
    DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy - 2), 10.5f, COL_PARCHMENT_INK);

    // Tilted Deputy campaign hat with upturned side brim outline
    DrawRectangleRounded(Rectangle{cx - 12, cy - 25, 24, 14}, 0.3f, 5, sil);
    DrawRectangle(static_cast<int>(cx - 12), static_cast<int>(cy - 14), 24, 3, COL_GOLD_MUTED);
    DrawRectangleRounded(Rectangle{cx - 21, cy - 12, 42, 4.5f}, 0.7f, 6, sil);
    // Upturned left brim accent line
    DrawLineEx({cx - 21, cy - 11}, {cx - 14, cy - 16}, 2.5f, sil);
    DrawLineEx({cx - 20, cy - 11}, {cx - 14, cy - 15}, 1.0f, COL_PARCHMENT_EDGE);

    // 6-point Deputy Sheriff Star outline on left chest
    DrawPolyLinesEx(Vector2{cx - 10, cy + 25}, 6, 5.2f, 0.0f, 1.5f, COL_GOLD_LIGHT);
}

void drawPipGrid(Rank rank, Suit suit, Rectangle artBox, Color suitColor) {
    int count = static_cast<int>(rank);
    float left = artBox.x + 13.0f;
    float right = artBox.x + artBox.width - 13.0f;
    float midX = artBox.x + artBox.width * 0.5f;

    float top = artBox.y + 12.0f;
    float bot = artBox.y + artBox.height - 12.0f;
    float midY = artBox.y + artBox.height * 0.5f;
    float q1 = top + (bot - top) * 0.33f;
    float q3 = top + (bot - top) * 0.67f;

    float pipSize = 10.5f;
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
    // Cast soft shadow onto the green felt away from overhead saloon lamp
    Rectangle shadow = {rect.x + 4.0f, rect.y + 7.0f, rect.width, rect.height};
    DrawRectangleRounded(shadow, 0.10f, 8, Color{6, 12, 8, 130});

    // Aged parchment card stock
    Color cardFill = card.selected ? Color{244, 232, 202, 255} : COL_PARCHMENT;
    DrawRectangleRounded(rect, 0.10f, 8, cardFill);

    // Subtle weathered parchment inner inset
    Rectangle innerMargin = {rect.x + 4.0f, rect.y + 4.0f, rect.width - 8.0f, rect.height - 8.0f};
    DrawRectangleRoundedLinesEx(innerMargin, 0.08f, 6, 1.0f, COL_PARCHMENT_EDGE);

    // Card outline (brass-gold glow when selected, warm bronze on hover)
    Color borderCol = COL_PARCHMENT_EDGE;
    float borderThick = 1.6f;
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

    // Traditional card corner typography + suit pips
    int cornerFont = (card.rank == Rank::Ten) ? 15 : 17;
    DrawText(rStr.c_str(), static_cast<int>(rect.x + 8), static_cast<int>(rect.y + 6), cornerFont, suitColor);
    drawSuitIcon(card.suit, rect.x + 13.5f, rect.y + 30.0f, 9.5f, suitColor);

    int rW = MeasureText(rStr.c_str(), cornerFont);
    DrawText(rStr.c_str(),
             static_cast<int>(rect.x + rect.width - 8 - rW),
             static_cast<int>(rect.y + rect.height - 23),
             cornerFont,
             suitColor);
    drawSuitIcon(card.suit, rect.x + rect.width - 13.5f, rect.y + rect.height - 31.0f, 9.5f, suitColor);

    // Center Western artwork frame
    Rectangle artBox = {rect.x + 16.0f, rect.y + 26.0f, rect.width - 32.0f, rect.height - 52.0f};
    if (card.rank == Rank::King) {
        drawCowboyKingArt(artBox, suitColor);
    } else if (card.rank == Rank::Queen) {
        drawSaloonQueenArt(artBox, suitColor);
    } else if (card.rank == Rank::Jack) {
        drawDeputyJackArt(artBox, suitColor);
    } else if (card.rank == Rank::Ace) {
        float cx = artBox.x + artBox.width * 0.5f;
        float cy = artBox.y + artBox.height * 0.5f;
        DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), 24.0f, COL_BRASS_DARK);
        DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), 19.0f, COL_PARCHMENT_EDGE);
        DrawPolyLinesEx(Vector2{cx, cy}, 4, 27.0f, 0.0f, 1.0f, COL_BRASS_DARK);
        drawSuitIcon(card.suit, cx, cy, 26.0f, suitColor);
    } else {
        drawPipGrid(card.rank, card.suit, artBox, suitColor);
    }

    // Engraved brass pin indicator when card is selected
    if (card.selected) {
        Rectangle tag = {rect.x + rect.width * 0.5f - 20.0f, rect.y - 10.0f, 40.0f, 16.0f};
        DrawRectangleRounded(tag, 0.45f, 4, COL_BURGUNDY);
        DrawRectangleRoundedLinesEx(tag, 0.45f, 4, 1.4f, COL_GOLD_LIGHT);
        drawCenteredText("HELD", rect.x + rect.width * 0.5f, rect.y - 7.5f, 10, COL_GOLD_LIGHT);
    }
}

void drawSaloonTableEnvironment() {
    ClearBackground(COL_OAK_DEEP);

    // Rustic dark oak table outer planks (horizontal & vertical carved rail)
    for (int y = 0; y < SCREEN_HEIGHT; y += 36) {
        Color band = ((y / 36) % 2 == 0) ? COL_OAK_DARK : Color{32, 18, 10, 255};
        DrawRectangle(0, y, SCREEN_WIDTH, 35, band);
        DrawLine(0, y + 35, SCREEN_WIDTH, y + 35, COL_OAK_DEEP);
        DrawLine(0, y + 11, SCREEN_WIDTH, y + 11, COL_OAK_GRAIN);
        DrawLine(0, y + 23, SCREEN_WIDTH, y + 23, COL_OAK_GRAIN);
    }

    // Carved wooden poker table rim framing the felt
    Rectangle woodRail = {18, 18, SCREEN_WIDTH - 36, SCREEN_HEIGHT - 36};
    DrawRectangleRounded(woodRail, 0.05f, 10, COL_OAK_MID);
    DrawRectangleRoundedLinesEx(woodRail, 0.05f, 10, 3.0f, COL_OAK_LIGHT);
    DrawRectangleRoundedLinesEx({24, 24, SCREEN_WIDTH - 48, SCREEN_HEIGHT - 48}, 0.045f, 10, 2.0f, COL_BRASS_DARK);

    // Brass corner brackets on the wooden table rim
    drawBrassRivet(32, 32, 4.5f);
    drawBrassRivet(SCREEN_WIDTH - 32, 32, 4.5f);
    drawBrassRivet(32, SCREEN_HEIGHT - 32, 4.5f);
    drawBrassRivet(SCREEN_WIDTH - 32, SCREEN_HEIGHT - 32, 4.5f);

    // Flat dark saloon green felt surface
    Rectangle felt = {FELT_X, FELT_Y, FELT_W, FELT_H};
    DrawRectangleRounded(felt, 0.045f, 10, COL_FELT_BASE);

    // Inner bevel shadow from the oak rail onto the felt
    DrawRectangleRoundedLinesEx(felt, 0.045f, 10, 5.0f, COL_FELT_SHADOW);

    // Subtle warm overhead oil-lamp lighting pool in the center of the felt
    float flicker = 0.5f + 0.5f * std::sin(static_cast<float>(GetTime()) * 2.7f);
    unsigned char glowA1 = static_cast<unsigned char>(26 + flicker * 6);
    unsigned char glowA2 = static_cast<unsigned char>(16 + flicker * 4);
    DrawCircle(500, 330, 360.0f, Color{48, 86, 54, glowA1});
    DrawCircle(500, 310, 230.0f, Color{198, 152, 74, glowA2});

    // Decorative gold-ochre stitched table line inside felt
    Rectangle stitch = {FELT_X + 12, FELT_Y + 12, FELT_W - 24, FELT_H - 24};
    DrawRectangleRoundedLinesEx(stitch, 0.04f, 10, 1.5f, COL_FELT_STITCH);

    // Faint etched suits in the four corners of the felt
    Color etched = Color{14, 34, 23, 140};
    drawSuitIcon(Suit::Spades, FELT_X + 34, FELT_Y + 106, 16.0f, etched);
    drawSuitIcon(Suit::Hearts, FELT_X + FELT_W - 34, FELT_Y + 106, 16.0f, etched);
    drawSuitIcon(Suit::Clubs, FELT_X + 34, FELT_Y + FELT_H - 34, 16.0f, etched);
    drawSuitIcon(Suit::Diamonds, FELT_X + FELT_W - 34, FELT_Y + FELT_H - 34, 16.0f, etched);
}

void drawWoodenSignHeader(const GameState& state) {
    // Hanging oak saloon sign (top-left)
    Rectangle sign = {54, 48, 286, 82};
    DrawRectangleRounded({sign.x + 3, sign.y + 5, sign.width, sign.height}, 0.08f, 6, Color{8, 14, 10, 150});
    DrawRectangleRounded(sign, 0.08f, 6, COL_OAK_DARK);
    DrawRectangleRoundedLinesEx(sign, 0.08f, 6, 2.5f, COL_BRASS);
    DrawRectangleRoundedLinesEx({sign.x + 4, sign.y + 4, sign.width - 8, sign.height - 8}, 0.06f, 6, 1.0f, COL_OAK_LIGHT);
    drawCornerRivets(sign, 9.0f, 3.0f);

    float cx = sign.x + sign.width * 0.5f;
    drawCenteredText("THE WEST'S POKER", cx, sign.y + 16, 21, COL_GOLD_LIGHT);

    // Engraved brass plate for Round
    Rectangle plate = {cx - 66.0f, sign.y + 46, 132.0f, 24.0f};
    DrawRectangleRounded(plate, 0.25f, 4, COL_BURGUNDY_DARK);
    DrawRectangleRoundedLinesEx(plate, 0.25f, 4, 1.5f, COL_BRASS);
    drawCenteredText("ROUND " + std::to_string(state.round), cx, sign.y + 51, 15, COL_PARCHMENT);
}

void drawLedgerPlaque(const GameState& state) {
    // Open leather-bound saloon ledger (top-center)
    Rectangle cover = {356, 48, 336, 82};
    DrawRectangleRounded({cover.x + 3, cover.y + 5, cover.width, cover.height}, 0.08f, 6, Color{8, 14, 10, 150});
    DrawRectangleRounded(cover, 0.08f, 6, COL_OAK_DARK);
    DrawRectangleRoundedLinesEx(cover, 0.08f, 6, 2.2f, COL_BRASS);

    // Two aged parchment pages inside the ledger
    Rectangle leftPage = {cover.x + 8, cover.y + 7, cover.width * 0.5f - 11, cover.height - 20};
    Rectangle rightPage = {cover.x + cover.width * 0.5f + 3, cover.y + 7, cover.width * 0.5f - 11, cover.height - 20};
    DrawRectangleRounded(leftPage, 0.06f, 4, COL_PARCHMENT);
    DrawRectangleRounded(rightPage, 0.06f, 4, COL_PARCHMENT);
    DrawLineEx({cover.x + cover.width * 0.5f, cover.y + 6}, {cover.x + cover.width * 0.5f, cover.y + cover.height - 12}, 2.0f, COL_OAK_MID);

    // Target page
    float leftCx = leftPage.x + leftPage.width * 0.5f;
    drawCenteredText("TARGET SCORE", leftCx, leftPage.y + 7, 11, COL_INK_FADED);
    drawCenteredText(std::to_string(state.targetScore), leftCx, leftPage.y + 24, 24, COL_BURGUNDY);

    // Current Score page
    float rightCx = rightPage.x + rightPage.width * 0.5f;
    drawCenteredText("YOUR SCORE", rightCx, rightPage.y + 7, 11, COL_INK_FADED);
    Color scoreCol = (state.score >= state.targetScore) ? Color{32, 92, 46, 255} : COL_PARCHMENT_INK;
    drawCenteredText(std::to_string(state.score), rightCx, rightPage.y + 24, 24, scoreCol);

    // Brass tally progress bar along bottom edge of ledger
    float barX = cover.x + 12;
    float barY = cover.y + cover.height - 9;
    float barW = cover.width - 24;
    float progress = (state.targetScore > 0)
                         ? std::min(1.0f, static_cast<float>(state.score) / static_cast<float>(state.targetScore))
                         : 0.0f;
    DrawRectangleRounded({barX, barY, barW, 5}, 0.5f, 4, COL_OAK_DEEP);
    if (progress > 0.0f) {
        DrawRectangleRounded({barX, barY, std::max(6.0f, barW * progress), 5}, 0.5f, 4, COL_GOLD_MUTED);
    }
}

void drawResourceTokenTray(const GameState& state) {
    // Oak & brass token rack (top-right)
    Rectangle tray = {708, 48, 238, 82};
    DrawRectangleRounded({tray.x + 3, tray.y + 5, tray.width, tray.height}, 0.08f, 6, Color{8, 14, 10, 150});
    DrawRectangleRounded(tray, 0.08f, 6, COL_OAK_DARK);
    DrawRectangleRoundedLinesEx(tray, 0.08f, 6, 2.2f, COL_BRASS);
    drawCornerRivets(tray, 8.0f, 2.8f);

    float halfW = (tray.width - 24) * 0.5f;
    Rectangle handsSlot = {tray.x + 9, tray.y + 9, halfW, tray.height - 18};
    Rectangle discSlot = {tray.x + 15 + halfW, tray.y + 9, halfW, tray.height - 18};

    DrawRectangleRounded(handsSlot, 0.10f, 4, COL_OAK_DEEP);
    DrawRectangleRoundedLinesEx(handsSlot, 0.10f, 4, 1.2f, COL_BRASS_DARK);
    DrawRectangleRounded(discSlot, 0.10f, 4, COL_OAK_DEEP);
    DrawRectangleRoundedLinesEx(discSlot, 0.10f, 4, 1.2f, COL_BRASS_DARK);

    // Hands counter + stacked brass chip graphic
    float hCx = handsSlot.x + halfW * 0.5f;
    drawCenteredText("HANDS", hCx, handsSlot.y + 6, 12, COL_GOLD_MUTED);
    drawCenteredText(std::to_string(state.handsRemaining), hCx - 12, handsSlot.y + 25, 26, COL_PARCHMENT);
    for (int i = 0; i < std::min(state.handsRemaining, 4); ++i) {
        DrawCircle(static_cast<int>(hCx + 20), static_cast<int>(handsSlot.y + 44 - i * 4), 7.5f, COL_BRASS);
        DrawCircleLines(static_cast<int>(hCx + 20), static_cast<int>(handsSlot.y + 44 - i * 4), 7.5f, COL_GOLD_LIGHT);
    }

    // Discards counter + stacked burgundy wax token graphic
    float dCx = discSlot.x + halfW * 0.5f;
    drawCenteredText("DISCARDS", dCx, discSlot.y + 6, 12, Color{208, 146, 138, 255});
    drawCenteredText(std::to_string(state.discardsRemaining), dCx - 12, discSlot.y + 25, 26, COL_PARCHMENT);
    for (int i = 0; i < std::min(state.discardsRemaining, 3); ++i) {
        DrawCircle(static_cast<int>(dCx + 20), static_cast<int>(discSlot.y + 44 - i * 4), 7.5f, COL_BURGUNDY);
        DrawCircleLines(static_cast<int>(dCx + 20), static_cast<int>(discSlot.y + 44 - i * 4), 7.5f, COL_GOLD_MUTED);
    }
}

void drawPhysicalDeckStack(const GameState& state) {
    float x = 66.0f;
    float y = 152.0f;
    float w = 64.0f;
    float h = 92.0f;

    int layers = state.deck.empty() ? 0 : std::max(1, static_cast<int>(state.deck.size() / 11) + 1);
    for (int i = 0; i < layers; ++i) {
        float ox = x + i * 2.0f;
        float oy = y - i * 2.0f;
        DrawRectangleRounded({ox + 3, oy + 4, w, h}, 0.10f, 6, Color{8, 14, 10, 120});
        DrawRectangleRounded({ox, oy, w, h}, 0.10f, 6, COL_PARCHMENT_MID);
        DrawRectangleRoundedLinesEx({ox, oy, w, h}, 0.10f, 6, 1.4f, COL_PARCHMENT_INK);
        if (i == layers - 1) {
            Rectangle back = {ox + 5, oy + 5, w - 10, h - 10};
            DrawRectangleRounded(back, 0.08f, 4, COL_BURGUNDY_DARK);
            DrawRectangleRoundedLinesEx(back, 0.08f, 4, 1.2f, COL_GOLD_MUTED);
            DrawPolyLinesEx(Vector2{ox + w * 0.5f, oy + h * 0.5f}, 4, 16.0f, 0.0f, 1.2f, COL_GOLD_MUTED);
            drawSuitIcon(Suit::Spades, ox + w * 0.5f, oy + h * 0.5f, 11.0f, COL_GOLD_LIGHT);
        }
    }

    // Small engraved brass tag under the deck stack
    Rectangle tag = {x - 4, y + h + 6, w + 14, 22};
    DrawRectangleRounded(tag, 0.25f, 4, COL_OAK_DARK);
    DrawRectangleRoundedLinesEx(tag, 0.25f, 4, 1.2f, COL_BRASS);
    drawCenteredText("DECK " + std::to_string(state.deck.size()), tag.x + tag.width * 0.5f, tag.y + 4, 12, COL_PARCHMENT);
}

void drawParchmentHandRibbon(const GameState& state, const HandEvalResult& previewEval) {
    Rectangle slip = {174, 152, 652, 74};
    DrawRectangleRounded({slip.x + 3, slip.y + 4, slip.width, slip.height}, 0.08f, 6, Color{8, 14, 10, 130});
    DrawRectangleRounded(slip, 0.08f, 6, COL_PARCHMENT);
    DrawRectangleRoundedLinesEx(slip, 0.08f, 6, 2.0f, COL_BRASS_DARK);
    DrawRectangleRoundedLinesEx({slip.x + 4, slip.y + 4, slip.width - 8, slip.height - 8}, 0.06f, 6, 1.0f, COL_PARCHMENT_EDGE);
    drawCornerRivets(slip, 9.0f, 2.5f);

    int selCount = countSelected(state);
    if (previewEval.type != PokerHandType::None) {
        // Left: Hand Name & selected count
        DrawText(("SELECTED " + std::to_string(selCount) + "/5").c_str(),
                 static_cast<int>(slip.x + 22), static_cast<int>(slip.y + 12), 12, COL_INK_FADED);
        DrawText(previewEval.name.c_str(),
                 static_cast<int>(slip.x + 22), static_cast<int>(slip.y + 30), 24, COL_PARCHMENT_INK);

        // Right: Brass Chips Seal x Burgundy Mult Seal = Score
        Rectangle chipsSeal = {slip.x + 298, slip.y + 16, 128, 42};
        DrawRectangleRounded(chipsSeal, 0.16f, 4, COL_OAK_DARK);
        DrawRectangleRoundedLinesEx(chipsSeal, 0.16f, 4, 1.5f, COL_BRASS);
        drawCenteredText("CHIPS", chipsSeal.x + 64, chipsSeal.y + 4, 10, COL_GOLD_MUTED);
        std::string chipStr = std::to_string(previewEval.baseChips) + "+" + std::to_string(previewEval.cardChips) +
                              "=" + std::to_string(previewEval.totalChips);
        drawCenteredText(chipStr, chipsSeal.x + 64, chipsSeal.y + 18, 16, COL_PARCHMENT);

        drawCenteredText("x", slip.x + 440, slip.y + 27, 20, COL_PARCHMENT_INK);

        Rectangle multSeal = {slip.x + 454, slip.y + 16, 76, 42};
        DrawRectangleRounded(multSeal, 0.16f, 4, COL_BURGUNDY);
        DrawRectangleRoundedLinesEx(multSeal, 0.16f, 4, 1.5f, COL_GOLD_MUTED);
        drawCenteredText("MULT", multSeal.x + 38, multSeal.y + 4, 10, COL_PARCHMENT_MID);
        drawCenteredText(std::to_string(previewEval.mult), multSeal.x + 38, multSeal.y + 18, 18, COL_GOLD_LIGHT);

        drawCenteredText("=", slip.x + 544, slip.y + 27, 20, COL_PARCHMENT_INK);
        drawCenteredText("+" + std::to_string(previewEval.totalScore), slip.x + 596, slip.y + 24, 24, COL_BURGUNDY);
    } else {
        drawCenteredText("SALOON TABLE  -  SELECT 1 TO 5 CARDS", slip.x + slip.width * 0.5f, slip.y + 16, 17, COL_PARCHMENT_INK);
        drawCenteredText("Click cards to hold them, then Play Hand or Discard", slip.x + slip.width * 0.5f, slip.y + 42, 14, COL_INK_FADED);
    }

    // Floating stamped result ribbon below the slip when an action just happened
    if (state.bannerTimer > 0.0f && !state.lastActionBanner.empty()) {
        Rectangle banner = {500.0f - 165.0f, 232.0f, 330.0f, 30.0f};
        DrawRectangleRounded(banner, 0.30f, 6, COL_BURGUNDY_DARK);
        DrawRectangleRoundedLinesEx(banner, 0.30f, 6, 1.8f, COL_GOLD_LIGHT);
        drawCenteredText(state.lastActionBanner, 500.0f, banner.y + 7, 16, COL_GOLD_LIGHT);
    }
}

void drawSaloonPlaqueButton(Rectangle rect, const std::string& label, Color faceCol, Color hoverCol, bool enabled, int fontSize = 18) {
    Vector2 mouse = GetMousePosition();
    bool hovered = enabled && CheckCollisionPointRec(mouse, rect);

    Color fill = enabled ? (hovered ? hoverCol : faceCol) : Color{40, 29, 22, 220};
    Color outerRim = enabled ? (hovered ? COL_GOLD_LIGHT : COL_BRASS) : COL_OAK_LIGHT;
    Color textCol = enabled ? COL_PARCHMENT : Color{122, 106, 88, 200};

    // Beveled oak drop shadow
    DrawRectangleRounded({rect.x + 3, rect.y + 5, rect.width, rect.height}, 0.16f, 6, Color{6, 12, 8, 145});
    // Outer brass casing
    DrawRectangleRounded(rect, 0.16f, 6, fill);
    DrawRectangleRoundedLinesEx(rect, 0.16f, 6, 2.4f, outerRim);
    // Inner engraved brass rule
    DrawRectangleRoundedLinesEx({rect.x + 4, rect.y + 4, rect.width - 8, rect.height - 8}, 0.12f, 6, 1.0f,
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

void drawBrassTokenButton(Rectangle rect, const std::string& label, bool enabled) {
    Vector2 mouse = GetMousePosition();
    bool hovered = enabled && CheckCollisionPointRec(mouse, rect);

    Color fill = enabled ? (hovered ? COL_BRASS : COL_OAK_MID) : Color{38, 28, 22, 210};
    Color rim = enabled ? (hovered ? COL_GOLD_LIGHT : COL_BRASS) : COL_OAK_LIGHT;
    Color textCol = enabled ? (hovered ? COL_OAK_DEEP : COL_GOLD_LIGHT) : Color{118, 104, 88, 190};

    DrawRectangleRounded({rect.x + 2, rect.y + 4, rect.width, rect.height}, 0.45f, 8, Color{6, 12, 8, 130});
    DrawRectangleRounded(rect, 0.45f, 8, fill);
    DrawRectangleRoundedLinesEx(rect, 0.45f, 8, 2.2f, rim);

    int textW = MeasureText(label.c_str(), 15);
    DrawText(label.c_str(),
             static_cast<int>(rect.x + (rect.width - textW) * 0.5f),
             static_cast<int>(rect.y + (rect.height - 15) * 0.5f),
             15,
             textCol);
}

void drawHandGuideOverlay() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Color{10, 6, 4, 165});

    Rectangle modal = {200, 74, 600, 552};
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
                         cx, parchment.y + 150, 17, COL_BURGUNDY);
        drawSaloonPlaqueButton(overlayActionButtonRect(), "NEXT ROUND", COL_FELT_BASE, COL_FELT_WARM, true, 19);
    } else {
        drawCenteredText("Reached Round " + std::to_string(state.round), cx, parchment.y + 150, 17, COL_BURGUNDY);
        drawSaloonPlaqueButton(overlayActionButtonRect(), "PLAY AGAIN", COL_BURGUNDY, COL_BURGUNDY_WARM, true, 19);
    }
}

}  // namespace

Rectangle cardRect(std::size_t index, std::size_t handSize, bool selected, bool hovered) {
    if (handSize == 0) {
        return Rectangle{0, 0, 0, 0};
    }
    float totalW = static_cast<float>(handSize) * CARD_W + static_cast<float>(handSize - 1) * CARD_GAP;
    float startX = (SCREEN_WIDTH - totalW) * 0.5f;
    float x = startX + static_cast<float>(index) * (CARD_W + CARD_GAP);

    // Gentle fan arc across the table
    float mid = (static_cast<float>(handSize) - 1.0f) * 0.5f;
    float dist = std::abs(static_cast<float>(index) - mid);
    float norm = (mid > 0.0f) ? (dist / mid) : 0.0f;
    float arcOffset = norm * norm * 8.0f;

    float y = 286.0f + arcOffset;
    if (selected) {
        y -= 22.0f;
    } else if (hovered) {
        y -= 6.0f;
    }
    return Rectangle{x, y, CARD_W, CARD_H};
}

Rectangle playButtonRect() {
    return Rectangle{228, 496, 216, 56};
}

Rectangle clearButtonRect() {
    return Rectangle{456, 502, 88, 44};
}

Rectangle discardButtonRect() {
    return Rectangle{556, 496, 216, 56};
}

Rectangle sortRankButtonRect() {
    return Rectangle{356, 574, 136, 38};
}

Rectangle sortSuitButtonRect() {
    return Rectangle{508, 574, 136, 38};
}

Rectangle guideButtonRect() {
    return Rectangle{846, 162, 96, 54};
}

Rectangle overlayActionButtonRect() {
    return Rectangle{SCREEN_WIDTH * 0.5f - 110.0f, SCREEN_HEIGHT * 0.5f + 62.0f, 220.0f, 52.0f};
}

void drawGame(const GameState& state, const HandEvalResult& previewEval, const UiState& uiState) {
    drawSaloonTableEnvironment();
    drawWoodenSignHeader(state);
    drawLedgerPlaque(state);
    drawResourceTokenTray(state);
    drawPhysicalDeckStack(state);
    drawParchmentHandRibbon(state, previewEval);

    // Saloon Rulebook / Hand Guide button resting on upper-right felt
    drawSaloonPlaqueButton(guideButtonRect(), "RULES", COL_OAK_MID, COL_OAK_LIGHT, true, 15);

    // Player's 8-card hand fanned across the green felt
    for (std::size_t i = 0; i < state.hand.size(); ++i) {
        bool hovered = (static_cast<int>(i) == uiState.hoveredCardIndex);
        Rectangle r = cardRect(i, state.hand.size(), state.hand[i].selected, hovered);
        drawPlayingCard(state.hand[i], r, hovered);
    }

    int selCount = countSelected(state);
    bool canPlay = (state.phase == RoundPhase::Playing && selCount >= 1 && selCount <= 5 && state.handsRemaining > 0);
    bool canDiscard = (state.phase == RoundPhase::Playing && selCount >= 1 && selCount <= 5 && state.discardsRemaining > 0);
    bool canClear = (state.phase == RoundPhase::Playing && selCount > 0);

    // Physical saloon controls along the lower table
    drawSaloonPlaqueButton(playButtonRect(), "PLAY HAND", COL_FELT_WARM, Color{42, 86, 58, 255}, canPlay, 19);
    drawBrassTokenButton(clearButtonRect(), "CLEAR", canClear);
    drawSaloonPlaqueButton(discardButtonRect(), "DISCARD", COL_BURGUNDY, COL_BURGUNDY_WARM, canDiscard, 19);

    Color sortRankCol = state.sortByRank ? COL_OAK_LIGHT : COL_OAK_DARK;
    Color sortSuitCol = !state.sortByRank ? COL_OAK_LIGHT : COL_OAK_DARK;
    drawSaloonPlaqueButton(sortRankButtonRect(), "SORT: RANK", sortRankCol, COL_OAK_MID, true, 13);
    drawSaloonPlaqueButton(sortSuitButtonRect(), "SORT: SUIT", sortSuitCol, COL_OAK_MID, true, 13);

    drawCenteredText("Left-click cards to hold (1-5)   |   Right-click table to clear",
                     SCREEN_WIDTH * 0.5f, 626, 13, Color{198, 178, 138, 175});

    if (uiState.showHandGuide && state.phase == RoundPhase::Playing) {
        drawHandGuideOverlay();
    }

    if (state.phase == RoundPhase::RoundWon || state.phase == RoundPhase::GameOver) {
        drawRoundOverlay(state);
    }
}

}  // namespace ui
