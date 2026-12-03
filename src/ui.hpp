#pragma once

#include "raylib.h"
#include "raygui.h"

struct GameConfig {
    static constexpr float kGravity = 980.0f;
    static constexpr float kBounciness = 0.5f;
    static constexpr float kDropCooldown = 0.45f;
};

struct UiActions {
    bool muteClicked{false};
    bool restartClicked{false};
};

inline UiActions drawUiPanel(bool isMuted) {
    UiActions actions{};

    GuiGroupBox(Rectangle{16, 90, 160, 112}, "CONTROLS");

    actions.muteClicked = GuiButton(Rectangle{26,110,140,32}, isMuted ? "Unmute [M]" : "Mute [M]");

    GuiButton(Rectangle{26,153,140,32}, "Restart [R]");

    return actions;
}