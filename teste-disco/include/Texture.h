#pragma once

#include "Math.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

class Texture {
    int width_ = 0;
    int height_ = 0;
    std::vector<uint8_t> rgb_; // RAII: sem raw pointers

public:
    Texture() = default;
    Texture(int w, int h, std::vector<uint8_t> rgb)
        : width_(w), height_(h), rgb_(std::move(rgb)) {}

    bool valid() const { return width_ > 0 && height_ > 0 && !rgb_.empty(); }
    int width() const { return width_; }
    int height() const { return height_; }

    // Amostragem com tiling seguro (fmod + std::clamp evitando out-of-bounds)
    Color sampleTiled(float u, float v) const {
        if (!valid()) return {1.0f, 0.0f, 1.0f};
        float ut = std::fmod(u, 1.0f);
        if (ut < 0.0f) ut += 1.0f;
        float vt = std::fmod(v, 1.0f);
        if (vt < 0.0f) vt += 1.0f;

        int px = std::clamp(static_cast<int>(ut * width_), 0, width_ - 1);
        int py = std::clamp(static_cast<int>((1.0f - vt) * height_), 0, height_ - 1);
        size_t idx = static_cast<size_t>(py * width_ + px) * 3;
        return {
            rgb_[idx] / 255.0f,
            rgb_[idx + 1] / 255.0f,
            rgb_[idx + 2] / 255.0f
        };
    }

    // Amostragem sem repetição (ideal para capas de álbum e quadros)
    Color sampleClamped(float u, float v) const {
        if (!valid()) return {1.0f, 0.0f, 1.0f};
        float uc = std::clamp(u, 0.0f, 1.0f);
        float vc = std::clamp(v, 0.0f, 1.0f);

        int px = std::clamp(static_cast<int>(uc * (width_ - 1) + 0.5f), 0, width_ - 1);
        int py = std::clamp(static_cast<int>((1.0f - vc) * (height_ - 1) + 0.5f), 0, height_ - 1);
        size_t idx = static_cast<size_t>(py * width_ + px) * 3;
        return {
            rgb_[idx] / 255.0f,
            rgb_[idx + 1] / 255.0f,
            rgb_[idx + 2] / 255.0f
        };
    }

    // Texturas procedurais nítidas para capas de vinil e acabamentos
    static std::shared_ptr<Texture> makePrismCover(int size = 256);
    static std::shared_ptr<Texture> makeRetroSunCover(int size = 256);
    static std::shared_ptr<Texture> makeJazzBlueCover(int size = 256);
    static std::shared_ptr<Texture> makeSynthWaveCover(int size = 256);
    static std::shared_ptr<Texture> makeWallPlaster(int size = 256);
};

class TextureCache {
    std::unordered_map<std::string, std::shared_ptr<Texture>> cache_;

public:
    std::shared_ptr<Texture> load(const std::string& path);
};
