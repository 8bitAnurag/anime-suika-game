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

        if (FileExists("assets/platform.png")) {
            platform_ = LoadTexture("assets/platform.png");
            if (IsTextureValid(platform_)) {
                SetTextureFilter(platform_, TEXTURE_FILTER_BILINEAR);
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
            DrawTexturePro(tex, src, dst, origin, rotationRad * kRadToDeg, Color{255, 255, 255, alpha});
        } else {
            DrawCircleV(Vector2{pos.x, pos.y}, spec.radius,
                        Color{spec.accent.r, spec.accent.g, spec.accent.b, alpha});
        }
    }

    void drawPlatform(float leftX, float rightX, float floorY) const {
        if (IsTextureValid(platform_)) {
            constexpr float kShaftSpanFrac = 0.69f;
            constexpr float kShaftTopFrac = 0.5127f;
            constexpr float kLeftLeadPx = 14.0f;

            const float shaftWidth = (rightX - leftX) + kLeftLeadPx;
            const float drawW = shaftWidth / kShaftSpanFrac;
            const float drawH = drawW * (static_cast<float>(platform_.height) / static_cast<float>(platform_.width));
            const float drawX = leftX - kLeftLeadPx;
            const float drawY = floorY - drawH * kShaftTopFrac;

            const Rectangle src{0.0f, 0.0f, static_cast<float>(platform_.width), static_cast<float>(platform_.height)};
            const Rectangle dst{drawX, drawY, drawW, drawH};
            DrawTexturePro(platform_, src, dst, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
        } else {
            DrawRectangle(static_cast<int>(leftX), static_cast<int>(floorY),
                          static_cast<int>(rightX - leftX), 12, Color{230, 195, 115, 255});
        }
    }

private:
    std::array<Texture2D, kTierCount> textures_{};
    Texture2D platform_{};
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
