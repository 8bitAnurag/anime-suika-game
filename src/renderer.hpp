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
                    // Generates downscaled GPU mipmap levels so small UI icons stay smooth instead of pixelated.
                    // Inputs: (Texture2D*)
                    GenTextureMipmaps(&textures_[i]);

                    // Sets how raylib smooths pixels when scaling a texture up/down (trilinear blends mipmaps).
                    // Inputs: (Texture2D, TextureFilter enum e.g. TEXTURE_FILTER_TRILINEAR)
                    SetTextureFilter(textures_[i], TEXTURE_FILTER_TRILINEAR);
                }
            }
        }

        if (FileExists("assets/platform.png")) {
            platform_ = LoadTexture("assets/platform.png");
            if (IsTextureValid(platform_)) {
                SetTextureFilter(platform_, TEXTURE_FILTER_BILINEAR);
            }
        }

        if (FileExists("assets/bg.png")) {
            bg_ = LoadTexture("assets/bg.png");
            if (IsTextureValid(bg_)) {
                SetTextureFilter(bg_, TEXTURE_FILTER_BILINEAR);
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
        if (IsTextureValid(platform_)) {
            UnloadTexture(platform_);
        }
        if (IsTextureValid(bg_)) {
            UnloadTexture(bg_);
        }
    }

    CharacterAssets(const CharacterAssets&) = delete;
    CharacterAssets& operator=(const CharacterAssets&) = delete;

    void drawBackground(int screenW, int screenH) const {
        if (!IsTextureValid(bg_)) {
            return;
        }
        const float imgW = static_cast<float>(bg_.width);
        const float imgH = static_cast<float>(bg_.height);
        const float scale = std::max(static_cast<float>(screenW) / imgW,
                                     static_cast<float>(screenH) / imgH);
        const float drawW = imgW * scale;
        const float drawH = imgH * scale;
        const float drawX = (static_cast<float>(screenW) - drawW) * 0.5f;
        const float drawY = (static_cast<float>(screenH) - drawH) * 0.5f;

        DrawTexturePro(bg_, Rectangle{0.0f, 0.0f, imgW, imgH},
                       Rectangle{drawX, drawY, drawW, drawH},
                       Vector2{0.0f, 0.0f}, 0.0f, Color{225, 215, 205, 255});
        DrawRectangle(0, 0, screenW, screenH, Color{10, 6, 4, 70});
    }

    void drawOrbIcon(Character tier, Vec2 pos, float radius, std::uint8_t alpha = 255, float rotationRad = 0.0f) const {
        const CharacterSpec& spec = getSpec(tier);
        const Texture2D& tex = textures_[toIndex(tier)];

        // Solid opaque backing so orbs stay crisp over the Infinity Castle background
        DrawCircleV(Vector2{pos.x, pos.y}, radius, Color{22, 16, 14, alpha});

        if (IsTextureValid(tex)) {
            constexpr float kRadToDeg = 180.0f / 3.14159265f;
            const float diameter = radius * 2.0f;
            const Rectangle src{0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height)};
            const Rectangle dst{pos.x, pos.y, diameter, diameter};
            const Vector2 origin{radius, radius};
            DrawTexturePro(tex, src, dst, origin, rotationRad * kRadToDeg, Color{255, 255, 255, alpha});
        } else {
            DrawCircleV(Vector2{pos.x, pos.y}, radius,
                        Color{spec.accent.r, spec.accent.g, spec.accent.b, alpha});
        }
    }

    void drawOrb(Character tier, Vec2 pos, std::uint8_t alpha = 255, float rotationRad = 0.0f) const {
        drawOrbIcon(tier, pos, getSpec(tier).radius, alpha, rotationRad);
    }

    void drawPlatform(float leftX, float rightX, float floorY) const {
        // Minimal dark-wood + warm-gold Infinity Castle beam ledge while deciding final platform art
        const float w = rightX - leftX;
        DrawRectangleRounded(Rectangle{leftX - 8.0f, floorY, w + 16.0f, 16.0f},
                             0.45f, 8, Color{42, 24, 16, 255});
        DrawRectangleRounded(Rectangle{leftX - 8.0f, floorY, w + 16.0f, 5.0f},
                             0.6f, 6, Color{218, 158, 72, 255});
    }

private:
    std::array<Texture2D, kTierCount> textures_{};
    Texture2D platform_{};
    Texture2D bg_{};
};

class AudioAssets {
public:
    AudioAssets() {
        // Opens the OS audio device and initializes raylib's audio mixer.
        // Inputs: none
        InitAudioDevice();

        // TODO: Load `drop_`, `merge_`, and `shake_` using `loadSoundIfExists(...)`
        //       from "assets/audio/drop.wav", "assets/audio/merge.wav", "assets/audio/shake.wav"
          drop_ = loadSoundIfExists("assets/audio/drop.wav");
          merge_ = loadSoundIfExists("assets/audio/merge.wav");
          shake_ = loadSoundIfExists("assets/audio/shake.wav");

        const char* bgmPath = "assets/audio/bgm.ogg";
        if (FileExists(bgmPath)) {
            // Opens a longer audio file for streaming (played in chunks rather than loaded all into RAM).
            // Inputs: (file path C-string)
            bgm_ = LoadMusicStream(bgmPath);
        }
    }

    ~AudioAssets() {
        // TODO: Unload `drop_`, `merge_`, and `shake_` if valid using `unloadSoundIfValid(...)`
        unloadSoundIfValid(drop_);
        unloadSoundIfValid(merge_);
        unloadSoundIfValid(shake_);
        // Checks whether a Music stream was successfully loaded.
        // Inputs: (Music)
        if (IsMusicValid(bgm_)) {
            // Closes and frees a Music stream's buffers.
            // Inputs: (Music)
            UnloadMusicStream(bgm_);
        }

        // Shuts down the audio device and mixer (MUST run AFTER unloading all sounds/music).
        // Inputs: none
        CloseAudioDevice();
    }

    // TODO: Delete copy constructor and copy assignment (`= delete`)

    AudioAssets(const AudioAssets&) = delete;
    AudioAssets& operator=(const AudioAssets&) = delete;

    void startBgmOnce() {
        if(!bgmStarted_ && IsMusicValid(bgm_)){
            PlayMusicStream(bgm_);
            bgmStarted_ = true;
        }
    }

    void update() const {
        if (!muted_ && bgmStarted_ && IsMusicValid(bgm_)) {
            // Feeds the next chunk of audio data into the streaming Music buffer (must run every frame).
            // Inputs: (Music)
            UpdateMusicStream(bgm_);
        }
    }

    void playDrop() const {
        // TODO: Call `playIfReady(drop_)`
        playIfReady(drop_);
    }

    void playMerge() const {
        // TODO: Call `playIfReady(merge_)`
        playIfReady(merge_);
    }

    void playShake() const {
        // TODO: Call `playIfReady(shake_)`
        playIfReady(shake_);
    }

    void toggleMute() {
        // TODO: Flip `muted_`
        muted_ = !muted_;
    }

    bool isMuted() const {
        // TODO: Return `muted_`
        return muted_;
    }

private:
    static Sound loadSoundIfExists(const char* path) {
        if (FileExists(path)) {
            // Loads a short sound effect (e.g. WAV/OGG) fully into RAM for instant playback.
            // Inputs: (file path C-string)
            return LoadSound(path);
        }
        return Sound{};
    }

    static void unloadSoundIfValid(Sound& sound) {
        // Checks whether a Sound has valid loaded audio data.
        // Inputs: (Sound)
        if (IsSoundValid(sound)) {
            // Frees a Sound's audio buffers from RAM.
            // Inputs: (Sound)
            UnloadSound(sound);
        }
    }

    void playIfReady(const Sound& sound) const {
        // TODO: If `!muted_` AND `IsSoundValid(sound)`:
        //       call `PlaySound(sound);`
        if(!muted_ && IsSoundValid(sound)){
            PlaySound(sound);
        }
        // Plays a loaded Sound effect immediately (can overlap multiple plays).
        // Inputs: (Sound)
        // PlaySound(sound);
    }

      Sound drop_{};
      Sound merge_{};
      Sound shake_{};
      Music bgm_{};
      bool muted_{false};
      bool bgmStarted_{false};
};
