#include "Texture.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.hpp"

#include <iostream>

std::shared_ptr<Texture> TextureCache::load(const std::string& path) {
    auto it = cache_.find(path);
    if (it != cache_.end()) {
        return it->second;
    }

    int w = 0, h = 0, channels = 0;
    unsigned char* raw = stbi_load(path.c_str(), &w, &h, &channels, 3);
    if (!raw) {
        std::cerr << "[TextureCache] Falha ao carregar textura: " << path << "\n";
        return nullptr;
    }

    std::vector<uint8_t> pixels(raw, raw + static_cast<size_t>(w) * static_cast<size_t>(h) * 3);
    stbi_image_free(raw); // RAII-safe: libera imediatamente após copiar para std::vector

    auto tex = std::make_shared<Texture>(w, h, std::move(pixels));
    cache_[path] = tex;
    return tex;
}
