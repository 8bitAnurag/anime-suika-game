#pragma once

#include "raylib.h"
#include "config.hpp"
#include "physics.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

class CharacterAssets {
public:
    CharacterAssets() {
        for (std::size_t i = 0; i < kTierCount; ++i) {
            const char* path = TextFormat("assets/characters/%d.png", static_cast<int>(i));

            // Checks on disk whether a file exists at `path` before loading.
            // Inputs: (file path C-string)
            if (FileExists(path)) {
                // Uploads an image file (PNG/JPG) into GPU memory (VRAM) as a Texture2D.
                // Inputs: (file path C-string)
                textures_[i] = LoadTexture(path);

                // Checks whether a Texture2D was successfully loaded onto the GPU.
                // Inputs: (Texture2D)
                if (IsTextureValid(textures_[i])) {
                    // Sets how raylib smooths pixels when scaling a texture up/down.
                    // Inputs: (Texture2D, TextureFilter enum e.g. TEXTURE_FILTER_BILINEAR)
                    SetTextureFilter(textures_[i], TEXTURE_FILTER_BILINEAR);
                }
            }
        }
    }

    ~CharacterAssets() {
        for (Texture2D& tex : textures_) {
            if (IsTextureValid(tex)) {
                // Frees a Texture2D from GPU memory (VRAM).
                // Inputs: (Texture2D)
                UnloadTexture(tex);
            }
        }
    }

    CharacterAssets(const CharacterAssets&) = delete;
    CharacterAssets& operator=(const CharacterAssets&) = delete;

    void drawOrb(Character tier, Vec2 pos, std::uint8_t alpha = 255, float rotationRad = 0.0f) const {
        const CharacterSpec& spec = getSpec(tier);
        const Texture2D& tex = textures_[toIndex(tier)];

        if (IsTextureValid(tex)) {
            constexpr float kRadToDeg = 180.0f / 3.14159265f;
            const float diameter = spec.radius * 2.0f;
            const Rectangle src{0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height)};
            const Rectangle dst{pos.x, pos.y, diameter, diameter};
            const Vector2 origin{spec.radius, spec.radius};

            // Draws a scaled/rotated region of a Texture2D onto the screen.
            // Inputs: (texture, source Rect in texture px, dest Rect on screen,
            //          origin pivot inside dest Rect, rotation deg, tint Color)
            DrawTexturePro(tex, src, dst, origin, rotationRad * kRadToDeg, Color{255, 255, 255, alpha});
        } else {
            DrawCircleV(Vector2{pos.x, pos.y}, spec.radius,
                        Color{spec.accent.r, spec.accent.g, spec.accent.b, alpha});
        }
    }

private:
    std::array<Texture2D, kTierCount> textures_{};
};
