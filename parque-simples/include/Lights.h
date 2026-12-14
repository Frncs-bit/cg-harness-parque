#pragma once

#include "Math.h"
#include <algorithm>
#include <cmath>
#include <limits>

struct PointLight {
    Vec3 position;
    Color intensity;
    bool enabled = true;
};

struct SpotLight {
    Vec3 position;
    Vec3 direction; // unitária, aponta para onde a luz ilumina
    float cosCutoff = 0.866f; // ~30 graus
    float exponent = 8.0f;
    Color intensity;
    bool enabled = true;

    float factorAt(const Vec3& point) const {
        Vec3 fromLight = (point - position).normalized();
        float cosGamma = fromLight.dot(direction.normalized());
        if (cosGamma < cosCutoff) return 0.0f;
        // Penumbra suave na borda do cone para evitar anel duro na grama
        float edge = std::min(1.0f, (cosGamma - cosCutoff) / 0.08f);
        float smoothEdge = edge * edge * (3.0f - 2.0f * edge);
        return std::pow(cosGamma, exponent) * smoothEdge;
    }
};

struct DirectionalLight {
    Vec3 direction; // direção para onde os raios de luz viajam (ex.: sol apontando para baixo)
    Color intensity;
    bool enabled = true;
};
