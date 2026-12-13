#pragma once

#include "Math.h"
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

class Framebuffer {
    int width_ = 0;
    int height_ = 0;
    std::vector<uint8_t> pixels_; // RGB8, alocado uma única vez

public:
    Framebuffer(int width, int height)
        : width_(width), height_(height),
          pixels_(static_cast<size_t>(width) * static_cast<size_t>(height) * 3, 0) {}

    int width() const { return width_; }
    int height() const { return height_; }
    const uint8_t* data() const { return pixels_.data(); }

    void setPixel(int x, int y, const Color& c) {
        Color cl = c.clamped();
        size_t idx = (static_cast<size_t>(y) * static_cast<size_t>(width_) + static_cast<size_t>(x)) * 3;
        pixels_[idx]     = static_cast<uint8_t>(std::lround(cl.r * 255.0f));
        pixels_[idx + 1] = static_cast<uint8_t>(std::lround(cl.g * 255.0f));
        pixels_[idx + 2] = static_cast<uint8_t>(std::lround(cl.b * 255.0f));
    }

    bool savePPM(const std::string& path) const {
        std::ofstream out(path, std::ios::binary);
        if (!out) return false;
        out << "P6\n" << width_ << " " << height_ << "\n255\n";
        out.write(reinterpret_cast<const char*>(pixels_.data()),
                  static_cast<std::streamsize>(pixels_.size()));
        return out.good();
    }
};
