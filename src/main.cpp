#include "raylib.h"
#include "config.hpp"
#include "physics.hpp"
#include "renderer.hpp"
#define RAYGUI_IMPLEMENTATION
#include "ui.hpp"
#include <vector>
#include <algorithm>
#include <random>
#include <cstdint>
#include <optional>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

enum class GameState : std::uint8_t { Playing, GameOver };

static_assert(canMerge(Character::Gojo, Character::Gojo));
static_assert(!canMerge(Character::Zeno, Character::Zeno));
static_assert(nextTier(Character::Gojo) == Character::Luffy);
static_assert(getSpec(Character::Zeno).name == "Zeno");

inline Character pickDropTier(std::mt19937& rng) {
    std::uniform_int_distribution<int> dist(0, 4);
    return static_cast<Character>(dist(rng));
}

struct GameApp {
    static constexpr int kScreenWidth = 1000;
    static constexpr int kScreenHeight = 745;
    static constexpr float kBoxLeft = 300.0f;
    static constexpr float kBoxRight = 700.0f;
    static constexpr float kFloorY = 620.0f;
    static constexpr float kDangerY = 135.0f;
    static constexpr float kDropY = 85.0f;
    static constexpr float kOverflowGraceSec = 1.5f;

    CharacterAssets assets{};
    AudioAssets audio{};
    std::mt19937 rng{std::random_device{}()};
    std::vector<Orb> orbs{};
    int score{0};
    GameState state{GameState::Playing};
    Character currentTier{pickDropTier(rng)};
    Character nextTierOrb{pickDropTier(rng)};
    float dropCooldown{0.0f};
    float overflowTimer{0.0f};
};

inline void resetGame(GameApp& app) {
    app.orbs.clear();
    app.score = 0;
    app.dropCooldown = 0.0f;
    app.overflowTimer = 0.0f;
    app.currentTier = pickDropTier(app.rng);
    app.nextTierOrb = pickDropTier(app.rng);
    app.state = GameState::Playing;
}

inline void runFrame(void* arg) {
    auto* app = static_cast<GameApp*>(arg);
    const float dt = GetFrameTime();

    app->audio.update();
    if (IsKeyPressed(KEY_M)) {
        app->audio.toggleMute();
    }

    const Vector2 mousePos = GetMousePosition();
    const float dropRadius = getSpec(app->currentTier).radius;
    const float dropX = std::clamp(mousePos.x, GameApp::kBoxLeft + dropRadius, GameApp::kBoxRight - dropRadius);

    if (app->state == GameState::Playing) {
        app->dropCooldown = std::max(0.0f, app->dropCooldown - dt);

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && app->dropCooldown <= 0.0f &&
            mousePos.x >= GameApp::kBoxLeft && mousePos.x <= GameApp::kBoxRight) {
            app->orbs.push_back(Orb{.pos{dropX, GameApp::kDropY}, .tier = app->currentTier});
            app->currentTier = app->nextTierOrb;
            app->nextTierOrb = pickDropTier(app->rng);
            app->dropCooldown = GameConfig::kDropCooldown;
            app->audio.startBgmOnce();
            app->audio.playDrop();
        }

        stepPhysics(app->orbs, GameConfig::kGravity, dt,
                    GameApp::kBoxLeft, GameApp::kBoxRight, GameApp::kFloorY, GameConfig::kBounciness);
        const int gained = mergeOrbs(app->orbs);
        if (gained > 0) {
            app->score += gained;
            app->audio.playMerge();
        }

        if (isOverflowing(app->orbs, GameApp::kDangerY)) {
            app->overflowTimer += dt;
            if (app->overflowTimer >= GameApp::kOverflowGraceSec) {
                app->state = GameState::GameOver;
            }
        } else {
            app->overflowTimer = 0.0f;
        }
    }

    BeginDrawing();
    ClearBackground(Color{18, 12, 10, 255});
    app->assets.drawBackground(GameApp::kScreenWidth, GameApp::kScreenHeight);

    std::optional<Character> hoveredTier;
    drawScoreCard(app->score);
    drawEvolutionRing(app->assets, mousePos, hoveredTier);
    drawNextCard(app->assets, app->nextTierOrb);
    drawCharactersBox(app->assets, mousePos, hoveredTier);

    const Color dangerColor = (app->overflowTimer > 0.0f) ? Color{255, 70, 70, 220} : Color{255, 120, 80, 120};
    DrawLine(static_cast<int>(GameApp::kBoxLeft), static_cast<int>(GameApp::kDangerY),
             static_cast<int>(GameApp::kBoxRight), static_cast<int>(GameApp::kDangerY), dangerColor);

    app->assets.drawPlatform(GameApp::kBoxLeft, GameApp::kBoxRight, GameApp::kFloorY);

    const UiActions ui = drawUiPanel(app->audio.isMuted());
    if (ui.muteClicked) {
        app->audio.toggleMute();
    }
    if (ui.restartClicked || IsKeyPressed(KEY_R)) {
        resetGame(*app);
    }

    if (app->state == GameState::Playing) {
        app->assets.drawOrb(app->currentTier, Vec2{dropX, GameApp::kDropY}, 255);
    }

    for (const Orb& orb : app->orbs) {
        app->assets.drawOrb(orb.tier, orb.pos, 255, orb.angle);
    }

    if (hoveredTier.has_value()) {
        drawHoverTooltip(mousePos, *hoveredTier, GameApp::kScreenWidth);
    }

    if (app->state == GameState::GameOver) {
        DrawRectangle(0, 0, GameApp::kScreenWidth, GameApp::kScreenHeight, Color{0, 0, 0, 175});
        DrawText("GAME OVER", 375, 290, 44, WHITE);
        DrawText("Press R to Restart", 385, 350, 24, LIGHTGRAY);
    }

    EndDrawing();
}

int main() {
    InitWindow(GameApp::kScreenWidth, GameApp::kScreenHeight, "Anime Suika");
    SetTargetFPS(60);
    initUiTheme();

    {
        GameApp app;

#ifdef __EMSCRIPTEN__
        // Hands control of the frame loop to the browser's requestAnimationFrame (~60 FPS)
        // without blocking the main browser thread.
        emscripten_set_main_loop_arg(runFrame, &app, 0, 1);
#else
        while (!WindowShouldClose()) {
            runFrame(&app);
        }
#endif
    }

    CloseWindow();
    return 0;
}
