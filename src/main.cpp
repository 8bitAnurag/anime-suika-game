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

enum class GameState : std::uint8_t { Playing, GameOver };

static_assert(canMerge(Character::Gojo, Character::Gojo));
static_assert(!canMerge(Character::Zeno, Character::Zeno));
static_assert(nextTier(Character::Gojo) == Character::Luffy);
static_assert(getSpec(Character::Zeno).name == "Zeno");

inline Character pickDropTier(std::mt19937& rng) {
    std::uniform_int_distribution<int> dist(0, 4);
    return static_cast<Character>(dist(rng));
}

int main() {
    constexpr int kScreenWidth = 1000;
    constexpr int kScreenHeight = 745;
    constexpr float kBoxLeft = 300.0f;
    constexpr float kBoxRight = 700.0f;
    constexpr float kFloorY = 620.0f;
    constexpr float kDangerY = 135.0f;
    constexpr float kDropY = 85.0f;
    constexpr float kOverflowGraceSec = 1.5f;

    InitWindow(kScreenWidth, kScreenHeight, "Anime Suika");
    SetTargetFPS(60);
    initUiTheme();

    {
        CharacterAssets assets;
        AudioAssets audio;

        std::mt19937 rng{std::random_device{}()};
    std::vector<Orb> orbs;
    int score = 0;
    GameState state = GameState::Playing;

    Character currentTier = pickDropTier(rng);
    Character nextTierOrb = pickDropTier(rng);
    float dropCooldown = 0.0f;
    float overflowTimer = 0.0f;

    while (!WindowShouldClose()) {
        const float dt = GetFrameTime();

        audio.update();
        if(IsKeyPressed(KEY_M)){
            audio.toggleMute();
        }

        const float dropRadius = getSpec(currentTier).radius;
        const float dropX = std::clamp(GetMousePosition().x, kBoxLeft + dropRadius, kBoxRight - dropRadius);
        const float mouseX = GetMousePosition().x;

        if (state == GameState::Playing) {
            dropCooldown = std::max(0.0f, dropCooldown - dt);

            if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && dropCooldown <= 0.0f && mouseX >= kBoxLeft && mouseX <= kBoxRight){
                orbs.push_back(Orb{.pos{dropX, kDropY}, .tier = currentTier});
                currentTier = nextTierOrb;
                nextTierOrb = pickDropTier(rng);
                dropCooldown = GameConfig::kDropCooldown;
                audio.startBgmOnce();
                audio.playDrop();
            }

            stepPhysics(orbs, GameConfig::kGravity, dt, kBoxLeft, kBoxRight, kFloorY, GameConfig::kBounciness);
            const int gained = mergeOrbs(orbs);
            if(gained > 0){
                score += gained;
                audio.playMerge();
            }

            if(isOverflowing(orbs, kDangerY)){
                overflowTimer += dt;
                if(overflowTimer >= kOverflowGraceSec){
                    state = GameState::GameOver;
                }
            } else {
                overflowTimer = 0.0f;
            }
        }
        BeginDrawing();
        ClearBackground(Color{18, 12, 10, 255});
        assets.drawBackground(kScreenWidth, kScreenHeight);

        const Vector2 mousePos = GetMousePosition();
        std::optional<Character> hoveredTier;

        drawScoreCard(score);
        drawEvolutionRing(assets, mousePos, hoveredTier);
        drawNextCard(assets, nextTierOrb);
        drawCharactersBox(assets, mousePos, hoveredTier);

        const Color dangerColor = (overflowTimer > 0.0f) ? Color{255, 70, 70, 220} : Color{255, 120, 80, 120};
        DrawLine(static_cast<int>(kBoxLeft), static_cast<int>(kDangerY),
                 static_cast<int>(kBoxRight), static_cast<int>(kDangerY), dangerColor);

        assets.drawPlatform(kBoxLeft, kBoxRight, kFloorY);

        const UiActions ui = drawUiPanel(audio.isMuted());
        if (ui.muteClicked) {
            audio.toggleMute();
        }
        if (ui.restartClicked || IsKeyPressed(KEY_R)) {
            orbs.clear();
            score = 0;
            dropCooldown = 0.0f;
            overflowTimer = 0.0f;
            currentTier = pickDropTier(rng);
            nextTierOrb = pickDropTier(rng);
            state = GameState::Playing;
        }

        if (state == GameState::Playing) {
            assets.drawOrb(currentTier, Vec2{dropX, kDropY}, 255);
        }

        for (const Orb& orb : orbs) {
            assets.drawOrb(orb.tier, orb.pos, 255, orb.angle);
        }

        if (hoveredTier.has_value()) {
            drawHoverTooltip(mousePos, *hoveredTier, kScreenWidth);
        }

        if (state == GameState::GameOver) {
            DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Color{0, 0, 0, 175});
            DrawText("GAME OVER", 375, 290, 44, WHITE);
            DrawText("Press R to Restart", 385, 350, 24, LIGHTGRAY);
        }

        EndDrawing();
    }
    } // `assets` destructor runs here, unloading textures BEFORE CloseWindow()

    CloseWindow();
    return 0;
}
