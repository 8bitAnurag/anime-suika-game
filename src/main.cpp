#include "raylib.h"
#include "config.hpp"
#include "physics.hpp"
#include "renderer.hpp"
#include <vector>
#include <algorithm>
#include <random>
#include <cstdint>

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
    constexpr int kScreenWidth = 800;
    constexpr int kScreenHeight = 745;
    constexpr float kBoxLeft = 200.0f;
    constexpr float kBoxRight = 600.0f;
    constexpr float kFloorY = 620.0f;
    constexpr float kDropY = 85.0f;
    constexpr float kDangerY = 135.0f;
    constexpr float kDropCooldownSec = 0.45f;
    constexpr float kOverflowGraceSec = 1.5f;

    InitWindow(kScreenWidth, kScreenHeight, "Anime Suika");
    SetTargetFPS(60);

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

        if (state == GameState::Playing) {
            dropCooldown = std::max(0.0f, dropCooldown - dt);

            if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && dropCooldown <= 0.0f){
                orbs.push_back(Orb{.pos{dropX, kDropY}, .tier = currentTier});
                currentTier = nextTierOrb;
                nextTierOrb = pickDropTier(rng);
                dropCooldown = kDropCooldownSec;
                audio.startBgmOnce();
                audio.playDrop();
            }

            stepPhysics(orbs, 980.0f, dt, kBoxLeft, kBoxRight, kFloorY, 0.5f);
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
        } else {
            if (IsKeyPressed(KEY_R)) {
                orbs.clear();
                score = 0;
                dropCooldown = 0.0f;
                overflowTimer = 0.0f;
                currentTier = pickDropTier(rng);
                nextTierOrb = pickDropTier(rng);
                state = GameState::Playing;
            }
        }

        BeginDrawing();
        ClearBackground(Color{18, 18, 28, 255});

        DrawText(TextFormat("Score: %d", score), 24, 24, 28, WHITE);

        
        const Color dangerColor = (overflowTimer > 0.0f) ? Color{255, 70, 70, 220} : Color{255, 90, 90, 90};
        DrawLine(static_cast<int>(kBoxLeft), static_cast<int>(kDangerY),
                 static_cast<int>(kBoxRight), static_cast<int>(kDangerY), dangerColor);

        // Dragon Slayer sword platform (side boundaries stay invisible)
        assets.drawPlatform(kBoxLeft, kBoxRight, kFloorY);

        DrawText("Next:", 640, 24, 24, WHITE);
        assets.drawOrb(nextTierOrb, Vec2{680.0f, 100.0f});

        if (state == GameState::Playing) {
            assets.drawOrb(currentTier, Vec2{dropX, kDropY}, 120);
        }

        for (const Orb& orb : orbs) {
            assets.drawOrb(orb.tier, orb.pos, 255, orb.angle);
        }

        if (state == GameState::GameOver) {
            DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Color{0, 0, 0, 160});
            DrawText("GAME OVER", 275, 290, 44, WHITE);
            DrawText("Press R to Restart", 285, 350, 24, LIGHTGRAY);
        }

        EndDrawing();
    }
    } // `assets` destructor runs here, unloading textures BEFORE CloseWindow()

    CloseWindow();
    return 0;
}
