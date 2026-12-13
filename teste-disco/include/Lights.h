#pragma once

#include "Math.h"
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
        return std::pow(cosGamma, exponent);
    }
};

struct DirectionalLight {
    Vec3 direction; // direção para onde os raios de luz viajam (ex.: sol apontando para baixo)
    Color intensity;
    bool enabled = true;
};
