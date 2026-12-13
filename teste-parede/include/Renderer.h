#pragma once

#include "Camera.h"
#include "Framebuffer.h"
#include "Scene.h"

class Renderer {
public:
    void render(const Scene& scene,
                const Camera& camera,
                Framebuffer& fb,
                const Object* selectedRoot = nullptr) const;

    bool pick(const Scene& scene,
              const Camera& camera,
              int px, int py,
              int width, int height,
              HitRecord& outHit) const;
};
