#pragma once

#include "Camera.h"
#include "Framebuffer.h"
#include "Renderer.h"
#include "Scene.h"
#include <GLFW/glfw3.h>
#include <string>

struct CameraPreset {
    Vec3 eye;
    Vec3 at;
    Vec3 up;
};

struct CameraPresets {
    CameraPreset defaultCam;
    CameraPreset vp1;
    CameraPreset vp2;
    CameraPreset vp3;
    float moveStep = 0.45f;
    float rotStep = 0.08f;
};

class GLTexture2D {
    GLuint id_ = 0;
    int width_ = 0;
    int height_ = 0;

public:
    GLTexture2D() = default;
    ~GLTexture2D() { reset(); }

    GLTexture2D(const GLTexture2D&) = delete;
    GLTexture2D& operator=(const GLTexture2D&) = delete;

    GLTexture2D(GLTexture2D&& o) noexcept
        : id_(o.id_), width_(o.width_), height_(o.height_) {
        o.id_ = 0;
        o.width_ = 0;
        o.height_ = 0;
    }

    GLTexture2D& operator=(GLTexture2D&& o) noexcept {
        if (this != &o) {
            reset();
            id_ = o.id_;
            width_ = o.width_;
            height_ = o.height_;
            o.id_ = 0;
            o.width_ = 0;
            o.height_ = 0;
        }
        return *this;
    }

    void allocateOrResize(int w, int h);
    void upload(const uint8_t* rgbData) const;
    void reset();

    GLuint id() const { return id_; }
    int width() const { return width_; }
    int height() const { return height_; }
};

class GLDisplay {
public:
    static int runInteractive(Scene& scene,
                              Camera& camera,
                              const Renderer& renderer,
                              Framebuffer& fb,
                              const std::string& title,
                              const CameraPresets& presets);
};
