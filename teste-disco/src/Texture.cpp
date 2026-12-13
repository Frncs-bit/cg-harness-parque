#include "Texture.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace {
inline void setRgb(std::vector<uint8_t>& buf, int w, int x, int y, float r, float g, float b) {
    size_t idx = static_cast<size_t>(y * w + x) * 3;
    buf[idx]     = static_cast<uint8_t>(std::clamp(r, 0.0f, 1.0f) * 255.0f);
    buf[idx + 1] = static_cast<uint8_t>(std::clamp(g, 0.0f, 1.0f) * 255.0f);
    buf[idx + 2] = static_cast<uint8_t>(std::clamp(b, 0.0f, 1.0f) * 255.0f);
}

inline float distPointSeg(float px, float py, float ax, float ay, float bx, float by) {
    float vx = bx - ax, vy = by - ay;
    float wx = px - ax, wy = py - ay;
    float c1 = vx * wx + vy * wy;
    float c2 = vx * vx + vy * vy;
    float t = (c2 > 1e-6f) ? std::clamp(c1 / c2, 0.0f, 1.0f) : 0.0f;
    float dx = px - (ax + t * vx);
    float dy = py - (ay + t * vy);
    return std::hypot(dx, dy);
}
} // namespace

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

// Capa estilo Prisma & Arco-Íris (clássico rock progressivo)
std::shared_ptr<Texture> Texture::makePrismCover(int size) {
    std::vector<uint8_t> rgb(static_cast<size_t>(size) * size * 3, 0);
    const Color rainbow[6] = {
        {0.92f, 0.16f, 0.14f},
        {0.96f, 0.54f, 0.10f},
        {0.96f, 0.86f, 0.12f},
        {0.18f, 0.76f, 0.28f},
        {0.16f, 0.52f, 0.92f},
        {0.56f, 0.22f, 0.82f}
    };

    for (int y = 0; y < size; ++y) {
        float v = 1.0f - (static_cast<float>(y) + 0.5f) / size; // 0 embaixo, 1 em cima
        for (int x = 0; x < size; ++x) {
            float u = (static_cast<float>(x) + 0.5f) / size;
            Color c{0.05f, 0.05f, 0.07f};

            // Feixe branco entrando pela esquerda
            float dBeam = distPointSeg(u, v, 0.0f, 0.42f, 0.42f, 0.52f);
            if (dBeam < 0.011f) {
                c = {0.95f, 0.96f, 0.98f};
            }

            // Leque arco-íris saindo pela direita
            if (u > 0.54f) {
                float t = (u - 0.54f) / 0.46f;
                float yTop = 0.54f - 0.04f * t;
                float yBot = 0.47f - 0.22f * t;
                if (v >= yBot && v <= yTop) {
                    float bandF = (yTop - v) / std::max(0.001f, yTop - yBot) * 6.0f;
                    int bi = std::clamp(static_cast<int>(bandF), 0, 5);
                    c = rainbow[bi];
                }
            }

            // Triângulo do prisma no centro
            float ax = 0.50f, ay = 0.72f;
            float bx = 0.28f, by = 0.30f;
            float cx = 0.72f, cy = 0.30f;
            float d1 = distPointSeg(u, v, ax, ay, bx, by);
            float d2 = distPointSeg(u, v, bx, by, cx, cy);
            float d3 = distPointSeg(u, v, cx, cy, ax, ay);
            float minD = std::min({d1, d2, d3});

            // Interior translúcido sutil do prisma
            float area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay);
            float w1 = ((bx - u) * (cy - v) - (cx - u) * (by - v)) / area;
            float w2 = ((cx - u) * (ay - v) - (ax - u) * (cy - v)) / area;
            float w3 = 1.0f - w1 - w2;
            if (w1 >= 0.0f && w2 >= 0.0f && w3 >= 0.0f) {
                c = {0.10f, 0.12f, 0.16f};
            }
            if (minD < 0.015f) {
                c = {0.92f, 0.94f, 0.98f};
            }

            setRgb(rgb, size, x, y, c.r, c.g, c.b);
        }
    }
    return std::make_shared<Texture>(size, size, std::move(rgb));
}

// Capa retrô anos 70 (Sol laranja/dourado + ondas tropicais)
std::shared_ptr<Texture> Texture::makeRetroSunCover(int size) {
    std::vector<uint8_t> rgb(static_cast<size_t>(size) * size * 3, 0);
    for (int y = 0; y < size; ++y) {
        float v = 1.0f - (static_cast<float>(y) + 0.5f) / size;
        for (int x = 0; x < size; ++x) {
            float u = (static_cast<float>(x) + 0.5f) / size;
            Color c{0.94f, 0.89f, 0.76f}; // fundo creme vintage

            // Borda fina
            if (u < 0.04f || u > 0.96f || v < 0.04f || v > 0.96f) {
                c = {0.96f, 0.93f, 0.85f};
            } else {
                // Sol central
                float r = std::hypot(u - 0.50f, v - 0.58f);
                if (r < 0.25f) {
                    if (v > 0.68f) c = {0.95f, 0.75f, 0.16f};
                    else if (v > 0.58f) c = {0.94f, 0.50f, 0.14f};
                    else c = {0.84f, 0.24f, 0.16f};
                }
                // Listras onduladas na base
                float wave = 0.025f * std::sin(u * 14.0f);
                if (v < 0.36f + wave) c = {0.10f, 0.45f, 0.48f};
                if (v < 0.26f - wave) c = {0.08f, 0.30f, 0.38f};
                if (v < 0.16f + wave * 0.7f) c = {0.86f, 0.42f, 0.15f};
            }
            setRgb(rgb, size, x, y, c.r, c.g, c.b);
        }
    }
    return std::make_shared<Texture>(size, size, std::move(rgb));
}

// Capa estilo Jazz Modernista (Blue Note: blocos azul cobalto, creme e círculos)
std::shared_ptr<Texture> Texture::makeJazzBlueCover(int size) {
    std::vector<uint8_t> rgb(static_cast<size_t>(size) * size * 3, 0);
    for (int y = 0; y < size; ++y) {
        float v = 1.0f - (static_cast<float>(y) + 0.5f) / size;
        for (int x = 0; x < size; ++x) {
            float u = (static_cast<float>(x) + 0.5f) / size;
            Color c{0.07f, 0.16f, 0.34f}; // azul marinho profundo

            // Bloco superior creme
            if (v > 0.76f) {
                c = {0.93f, 0.90f, 0.82f};
                if (u > 0.12f && u < 0.62f && v > 0.83f && v < 0.90f) {
                    c = {0.08f, 0.22f, 0.48f}; // faixa título
                }
            } else {
                // Círculos concêntricos tipo vinil/trompete
                float r1 = std::hypot(u - 0.58f, v - 0.38f);
                if (r1 < 0.29f) c = {0.16f, 0.46f, 0.78f};
                if (r1 < 0.21f) c = {0.93f, 0.90f, 0.82f};
                if (r1 < 0.13f) c = {0.86f, 0.58f, 0.12f};
                if (r1 < 0.045f) c = {0.07f, 0.16f, 0.34f};

                // Barra vertical esquerda
                if (u > 0.10f && u < 0.20f && v > 0.10f && v < 0.68f) {
                    c = {0.92f, 0.88f, 0.78f};
                }
            }
            setRgb(rgb, size, x, y, c.r, c.g, c.b);
        }
    }
    return std::make_shared<Texture>(size, size, std::move(rgb));
}

// Capa estilo Synthwave / Neon 80s
std::shared_ptr<Texture> Texture::makeSynthWaveCover(int size) {
    std::vector<uint8_t> rgb(static_cast<size_t>(size) * size * 3, 0);
    for (int y = 0; y < size; ++y) {
        float v = 1.0f - (static_cast<float>(y) + 0.5f) / size;
        for (int x = 0; x < size; ++x) {
            float u = (static_cast<float>(x) + 0.5f) / size;
            // Céu degradê roxo -> magenta
            Color c{
                0.10f + 0.35f * (1.0f - v),
                0.04f + 0.08f * (1.0f - v),
                0.24f + 0.26f * v
            };

            // Sol neon fatiado
            float r = std::hypot(u - 0.50f, v - 0.56f);
            if (r < 0.26f && v > 0.34f) {
                bool cut = (v < 0.52f) && (std::fmod(v * 28.0f, 1.0f) < 0.28f);
                if (!cut) {
                    float t = std::clamp((v - 0.32f) / 0.50f, 0.0f, 1.0f);
                    c = {0.98f, 0.20f + 0.72f * t, 0.45f * (1.0f - t) + 0.15f};
                }
            }

            // Grade perspectiva na metade inferior
            if (v < 0.34f) {
                c = {0.07f, 0.03f, 0.16f};
                float depth = 0.35f - v;
                float gx = std::fabs(std::fmod((u - 0.5f) / (depth + 0.04f) * 0.45f + 10.0f, 1.0f) - 0.5f);
                float gy = std::fabs(std::fmod(0.28f / (depth + 0.02f), 1.0f) - 0.5f);
                if (gx > 0.44f || gy > 0.43f || v > 0.33f) {
                    c = {0.15f, 0.85f, 0.95f}; // ciano neon
                }
            }

            setRgb(rgb, size, x, y, c.r, c.g, c.b);
        }
    }
    return std::make_shared<Texture>(size, size, std::move(rgb));
}

// Textura suave de reboco/parede quente bege-areia (dá profundidade sem competir com as capas)
std::shared_ptr<Texture> Texture::makeWallPlaster(int size) {
    std::vector<uint8_t> rgb(static_cast<size_t>(size) * size * 3, 0);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float fx = static_cast<float>(x) / size * 6.2831853f;
            float fy = static_cast<float>(y) / size * 6.2831853f;
            float n = 0.5f * std::sin(fx * 3.0f + 0.4f * std::cos(fy * 5.0f))
                    + 0.3f * std::cos(fy * 4.0f - 0.6f * std::sin(fx * 7.0f))
                    + 0.2f * std::sin((fx + fy) * 11.0f);
            float grain = 0.025f * n;
            setRgb(rgb, size, x, y, 0.86f + grain, 0.82f + grain, 0.75f + grain);
        }
    }
    return std::make_shared<Texture>(size, size, std::move(rgb));
}
