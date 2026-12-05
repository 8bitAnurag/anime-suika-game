#pragma once

#include "raylib.h"
#include "raygui.h"
#include "config.hpp"
#include "renderer.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>

struct GameConfig {
    static constexpr float kGravity = 980.0f;
    static constexpr float kBounciness = 0.5f;
    static constexpr float kDropCooldown = 0.45f;
};

struct UiActions {
    bool muteClicked{false};
    bool restartClicked{false};
};

inline void initUiTheme() {
    // Applies a warm dark-wood & gold Infinity Castle theme to raygui controls.
    // Inputs: (control enum, property enum, hex color 0xRRGGBBAA)
    GuiSetStyle(DEFAULT, BASE_COLOR_NORMAL, 0x261812FF);
    GuiSetStyle(DEFAULT, BORDER_COLOR_NORMAL, 0xC88A36FF);
    GuiSetStyle(DEFAULT, TEXT_COLOR_NORMAL, 0xFFF2D6FF);
    GuiSetStyle(DEFAULT, BASE_COLOR_FOCUSED, 0x3A2418FF);
    GuiSetStyle(DEFAULT, BORDER_COLOR_FOCUSED, 0xF5B951FF);
    GuiSetStyle(DEFAULT, TEXT_COLOR_FOCUSED, 0xFFFFFFFF);
    GuiSetStyle(DEFAULT, BASE_COLOR_PRESSED, 0x52311FFF);
    GuiSetStyle(DEFAULT, BORDER_COLOR_PRESSED, 0xFFD27DFF);
    GuiSetStyle(DEFAULT, TEXT_COLOR_PRESSED, 0xFFFFFFFF);
}

inline void drawOpaqueCard(Rectangle rect, Color fill, Color border) {
    DrawRectangleRounded(rect, 0.14f, 8, fill);
    // Draws only the rounded outline border of a rectangle.
    // Inputs: (bounds Rectangle, roundness 0..1, segments, lineThickness, Color)
    DrawRectangleRoundedLinesEx(rect, 0.14f, 8, 2.0f, border);
}

inline void drawScoreCard(int score) {
    const Rectangle card{24.0f, 20.0f, 240.0f, 76.0f};
    drawOpaqueCard(card, Color{24, 16, 13, 255}, Color{205, 145, 62, 255});
    DrawText("SCORE", 40, 30, 16, Color{225, 178, 102, 255});
    DrawText(TextFormat("%d", score), 40, 50, 30, Color{255, 242, 214, 255});
}

inline void drawNextCard(const CharacterAssets& assets, Character nextTierOrb) {
    const Rectangle card{736.0f, 20.0f, 240.0f, 150.0f};
    drawOpaqueCard(card, Color{24, 16, 13, 255}, Color{205, 145, 62, 255});
    DrawText("NEXT", 756, 32, 18, Color{225, 178, 102, 255});

    const Vec2 orbPos{856.0f, 102.0f};
    const float iconRadius = std::min(getSpec(nextTierOrb).radius, 34.0f);
    assets.drawOrbIcon(nextTierOrb, orbPos, iconRadius);

    const char* nameText = getSpec(nextTierOrb).name.data();
    const int tw = MeasureText(nameText, 16);
    DrawText(nameText, 856 - tw / 2, 144, 16, Color{255, 242, 214, 255});
}

inline void drawEvolutionRing(const CharacterAssets& assets, Vector2 mousePos,
                              std::optional<Character>& hoveredTier) {
    const Vector2 center{144.0f, 248.0f};
    constexpr float kRingRadius = 92.0f;
    constexpr float kTrackWidth = 42.0f;
    constexpr float kIconRadius = 16.5f;
    constexpr float kDegToRad = 3.14159265f / 180.0f;

    // Solid opaque dark backing circle with subtle gold rim
    DrawCircleV(center, kRingRadius + kTrackWidth * 0.5f + 12.0f, Color{24, 16, 13, 255});
    DrawRing(center, kRingRadius + kTrackWidth * 0.5f + 10.0f, kRingRadius + kTrackWidth * 0.5f + 12.0f,
             0.0f, 360.0f, 64, Color{205, 145, 62, 255});

    // Curved open C-arc starting behind Gojo (-60 deg) clockwise around to Zeno's arrowhead base (252 deg)
    constexpr float kTrackStartDeg = -60.0f;
    constexpr float kTrackEndDeg = 252.0f;
    const Color trackColor{178, 114, 46, 255};

    // Draws a circular ring arc (used for the Evolution Wheel track).
    // Inputs: (center, innerRadius, outerRadius, startDeg, endDeg, segments, Color)
    DrawRing(center, kRingRadius - kTrackWidth * 0.5f, kRingRadius + kTrackWidth * 0.5f,
             kTrackStartDeg, kTrackEndDeg, 60, trackColor);

    // Flared clockwise arrowhead attached seamlessly to the end of the arc, pointing across the gap to Gojo
    const float baseRad = kTrackEndDeg * kDegToRad;
    const float tipRad = (kTrackEndDeg + 26.0f) * kDegToRad;
    const float innerFlareR = kRingRadius - kTrackWidth * 0.5f - 11.0f;
    const float outerFlareR = kRingRadius + kTrackWidth * 0.5f + 11.0f;
    const Vector2 vOut{center.x + std::cos(baseRad) * outerFlareR, center.y + std::sin(baseRad) * outerFlareR};
    const Vector2 vIn{center.x + std::cos(baseRad) * innerFlareR, center.y + std::sin(baseRad) * innerFlareR};
    const Vector2 vTip{center.x + std::cos(tipRad) * kRingRadius, center.y + std::sin(tipRad) * kRingRadius};

    // Draws a filled triangle in counter-clockwise vertex order.
    // Inputs: (v1, v2, v3 Vector2, Color)
    DrawTriangle(vOut, vIn, vTip, trackColor);

    DrawText("EVOLVE", static_cast<int>(center.x) - MeasureText("EVOLVE", 16) / 2,
             static_cast<int>(center.y) - 16, 16, Color{225, 178, 102, 255});
    const char* powerSub = "Weak -> Strong";
    DrawText(powerSub, static_cast<int>(center.x) - MeasureText(powerSub, 11) / 2,
             static_cast<int>(center.y) + 4, 11, Color{255, 242, 214, 210});

    // Place Gojo (0) at -45 deg clockwise around to Zeno (9) at 236 deg
    constexpr float kFirstIconDeg = -45.0f;
    constexpr float kLastIconDeg = 236.0f;

    for (std::size_t i = 0; i < kTierCount; ++i) {
        const Character c = static_cast<Character>(i);
        const float t = static_cast<float>(i) / static_cast<float>(kTierCount - 1);
        const float angle = (kFirstIconDeg + t * (kLastIconDeg - kFirstIconDeg)) * kDegToRad;
        const Vector2 iconCenter{
            center.x + std::cos(angle) * kRingRadius,
            center.y + std::sin(angle) * kRingRadius
        };

        // Checks whether a 2D point (mousePos) lies inside a circle.
        // Inputs: (point Vector2, circleCenter Vector2, radius)
        const bool isHovered = CheckCollisionPointCircle(mousePos, iconCenter, kIconRadius + 3.0f);
        if (isHovered) {
            hoveredTier = c;
            DrawCircleV(iconCenter, kIconRadius + 3.0f, Color{255, 220, 120, 255});
        }
        assets.drawOrbIcon(c, Vec2{iconCenter.x, iconCenter.y}, kIconRadius);
    }
}

inline void drawCharactersBox(const CharacterAssets& assets, Vector2 mousePos,
                              std::optional<Character>& hoveredTier) {
    // Header pill ("Characters") + opaque 5x2 grid box matching the reference style
    const Rectangle pill{756.0f, 192.0f, 200.0f, 32.0f};
    DrawRectangleRounded(pill, 0.5f, 8, Color{168, 114, 44, 255});
    DrawRectangleRoundedLinesEx(pill, 0.5f, 8, 2.0f, Color{240, 188, 98, 255});
    const int hdrW = MeasureText("Characters", 18);
    DrawText("Characters", 856 - hdrW / 2, 199, 18, Color{255, 245, 224, 255});

    const Rectangle box{730.0f, 234.0f, 252.0f, 162.0f};
    drawOpaqueCard(box, Color{24, 16, 13, 255}, Color{205, 145, 62, 255});

    constexpr float kIconRadius = 19.0f;
    constexpr float kStartX = 764.0f;
    constexpr float kStepX = 46.0f;
    constexpr float kRow0Y = 274.0f;
    constexpr float kRow1Y = 330.0f;

    for (std::size_t i = 0; i < kTierCount; ++i) {
        const Character c = static_cast<Character>(i);
        const std::size_t col = i % 5;
        const std::size_t row = i / 5;
        const Vector2 iconCenter{
            kStartX + static_cast<float>(col) * kStepX,
            (row == 0) ? kRow0Y : kRow1Y
        };

        const bool isHovered = CheckCollisionPointCircle(mousePos, iconCenter, kIconRadius + 3.0f);
        if (isHovered) {
            hoveredTier = c;
            DrawCircleV(iconCenter, kIconRadius + 3.0f, Color{255, 210, 100, 255});
        }
        assets.drawOrbIcon(c, Vec2{iconCenter.x, iconCenter.y}, kIconRadius);
    }

    // Power-order indicator bar ("Weakest  --->  Strongest") at bottom of Characters box
    const Color barGold{225, 178, 102, 235};
    DrawText("Weakest", 744, 369, 13, barGold);
    const int strongW = MeasureText("Strongest", 13);
    DrawText("Strongest", 968 - strongW, 369, 13, barGold);
    DrawLine(810, 375, 886, 375, barGold);
    DrawTriangle(Vector2{893.0f, 375.0f}, Vector2{885.0f, 371.0f}, Vector2{885.0f, 379.0f}, barGold);
}

inline void drawWatermark(int screenW, int screenH) {
    const char* text = "(c) 2026 Anurag Gautam";
    constexpr int kFontSize = 14;
    const int textW = MeasureText(text, kFontSize);
    const float boxW = static_cast<float>(textW) + 20.0f;
    const float boxH = 26.0f;
    const float x = static_cast<float>(screenW) - boxW - 14.0f;
    const float y = static_cast<float>(screenH) - boxH - 12.0f;

    DrawRectangleRounded(Rectangle{x, y, boxW, boxH}, 0.35f, 6, Color{18, 12, 10, 140});
    DrawRectangleRoundedLinesEx(Rectangle{x, y, boxW, boxH}, 0.35f, 6, 1.0f, Color{205, 145, 62, 110});
    DrawText(text, static_cast<int>(x) + 10, static_cast<int>(y) + 6, kFontSize, Color{255, 242, 214, 185});
}

inline void drawHoverTooltip(Vector2 mousePos, Character tier, int screenW) {
    const char* label = getSpec(tier).name.data();

    // Measures the pixel width of a text string in raylib's default font.
    // Inputs: (text C-string, fontSize in px)
    const int textW = MeasureText(label, 18);
    const float boxW = static_cast<float>(textW) + 22.0f;
    const float boxH = 32.0f;
    const float x = std::clamp(mousePos.x - boxW * 0.5f, 10.0f, static_cast<float>(screenW) - boxW - 10.0f);
    const float y = std::max(8.0f, mousePos.y - boxH - 12.0f);

    drawOpaqueCard(Rectangle{x, y, boxW, boxH}, Color{18, 11, 9, 255}, Color{255, 205, 96, 255});
    DrawText(label, static_cast<int>(x) + 11, static_cast<int>(y) + 7, 18, Color{255, 242, 214, 255});
}

inline UiActions drawUiPanel(bool isMuted) {
    UiActions actions{};

    GuiGroupBox(Rectangle{54, 404, 180, 114}, "CONTROLS");

    actions.muteClicked = (GuiButton(Rectangle{66, 424, 156, 34}, isMuted ? "Unmute [M]" : "Mute [M]") != 0);
    actions.restartClicked = (GuiButton(Rectangle{66, 468, 156, 34}, "Restart [R]") != 0);

    return actions;
}
