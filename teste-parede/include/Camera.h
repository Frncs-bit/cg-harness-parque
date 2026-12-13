#pragma once

#include "Math.h"
#include <cmath>

enum class ProjectionType {
    Perspective,
    Orthographic,
    Oblique
};

class Camera {
    Vec3 eye_;
    Vec3 at_;
    Vec3 up_;
    Vec3 u_, v_, w_; // base destra: câmera olha em -w
    float d_;
    float xmin_, xmax_, ymin_, ymax_;
    ProjectionType proj_ = ProjectionType::Perspective;
    float obliqueL_ = 0.5f;         // Cabinet default (0.5), Cavalier = 1.0
    float obliqueAlpha_ = 0.785398f; // 45 graus

    void updateBasis() {
        w_ = (eye_ - at_).normalized();
        Vec3 upGuide = up_.normalized();
        if (std::fabs(upGuide.dot(w_)) > 0.999f) {
            upGuide = {0.0f, 0.0f, 1.0f};
        }
        u_ = upGuide.cross(w_).normalized();
        v_ = w_.cross(u_).normalized();
    }

    void reorthonormalize() {
        w_ = w_.normalized();
        u_ = v_.cross(w_).normalized();
        v_ = w_.cross(u_).normalized();
        float dist = (at_ - eye_).length();
        if (dist < 1e-3f) dist = 1.0f;
        at_ = eye_ - w_ * dist;
        up_ = v_;
    }

public:
    Camera(Vec3 eye, Vec3 at, Vec3 up,
           float d = 1.6f,
           float xmin = -1.0f, float xmax = 1.0f,
           float ymin = -1.0f, float ymax = 1.0f)
        : eye_(eye), at_(at), up_(up),
          d_(d), xmin_(xmin), xmax_(xmax), ymin_(ymin), ymax_(ymax) {
        updateBasis();
    }

    void lookAt(const Vec3& eye, const Vec3& at, const Vec3& up) {
        eye_ = eye;
        at_ = at;
        up_ = up;
        updateBasis();
    }

    void lookAtUpPoint(const Vec3& eye, const Vec3& at, const Vec3& upPoint) {
        lookAt(eye, at, upPoint - eye);
    }

    void setFocalDistance(float d) {
        if (d > 1e-3f) d_ = d;
    }

    void setObliqueParams(float L, float alphaRad) {
        obliqueL_ = L;
        obliqueAlpha_ = alphaRad;
    }

    void setWindow(float xmin, float xmax, float ymin, float ymax) {
        xmin_ = xmin; xmax_ = xmax; ymin_ = ymin; ymax_ = ymax;
    }

    void setProjection(ProjectionType type, bool resetWindow = true) {
        proj_ = type;
        if (!resetWindow) return;
        if (type == ProjectionType::Perspective) {
            setWindow(-1.0f, 1.0f, -1.0f, 1.0f);
        } else {
            // Janela em unidades do mundo para ortográfica/oblíqua enquadrar bem o cenário
            setWindow(-5.5f, 5.5f, -5.5f, 5.5f);
        }
    }

    ProjectionType projection() const { return proj_; }

    void zoomIn(float factor = 1.2f) {
        if (factor <= 0.0f) return;
        float cx = 0.5f * (xmin_ + xmax_), cy = 0.5f * (ymin_ + ymax_);
        float hx = 0.5f * (xmax_ - xmin_) / factor;
        float hy = 0.5f * (ymax_ - ymin_) / factor;
        xmin_ = cx - hx; xmax_ = cx + hx;
        ymin_ = cy - hy; ymax_ = cy + hy;
    }

    void zoomOut(float factor = 1.2f) {
        if (factor <= 0.0f) return;
        float cx = 0.5f * (xmin_ + xmax_), cy = 0.5f * (ymin_ + ymax_);
        float hx = 0.5f * (xmax_ - xmin_) * factor;
        float hy = 0.5f * (ymax_ - ymin_) * factor;
        xmin_ = cx - hx; xmax_ = cx + hx;
        ymin_ = cy - hy; ymax_ = cy + hy;
    }

    void moveRight(float step)   { eye_ += u_ * step;   at_ += u_ * step; }
    void moveUp(float step)      { eye_ += v_ * step;   at_ += v_ * step; }
    void moveForward(float step) { eye_ += (-w_) * step; at_ += (-w_) * step; }

    void yaw(float rad) {
        Quaternion q = Quaternion::fromAxisAngle(v_, rad);
        w_ = q.rotate(w_);
        u_ = q.rotate(u_);
        reorthonormalize();
    }

    void pitch(float rad) {
        Quaternion q = Quaternion::fromAxisAngle(u_, rad);
        w_ = q.rotate(w_);
        v_ = q.rotate(v_);
        reorthonormalize();
    }

    void roll(float rad) {
        Quaternion q = Quaternion::fromAxisAngle(-w_, rad);
        u_ = q.rotate(u_);
        v_ = q.rotate(v_);
        reorthonormalize();
    }

    Ray generateRay(int px, int py, int width, int height) const {
        float sx = (static_cast<float>(px) + 0.5f) / static_cast<float>(width);
        float sy = (static_cast<float>(py) + 0.5f) / static_cast<float>(height);
        float x_c = xmin_ + sx * (xmax_ - xmin_);
        float y_c = ymax_ - sy * (ymax_ - ymin_);

        if (proj_ == ProjectionType::Perspective) {
            Vec3 dir = (u_ * x_c + v_ * y_c - w_ * d_).normalized();
            return {eye_, dir};
        }

        Vec3 origin = eye_ + u_ * x_c + v_ * y_c;
        if (proj_ == ProjectionType::Orthographic) {
            return {origin, (-w_).normalized()};
        }

        // Projeção Oblíqua (Cabinet/Cavalier)
        Vec3 dir = (u_ * (-obliqueL_ * std::cos(obliqueAlpha_))
                  + v_ * (-obliqueL_ * std::sin(obliqueAlpha_))
                  - w_).normalized();
        return {origin, dir};
    }

    const Vec3& eye() const { return eye_; }
    const Vec3& at() const { return at_; }
    const Vec3& up() const { return up_; }
    const Vec3& forward() const { return w_; } // -w é direção de visada
    float focalDistance() const { return d_; }
    float xmin() const { return xmin_; }
    float xmax() const { return xmax_; }
    float ymin() const { return ymin_; }
    float ymax() const { return ymax_; }
    float obliqueL() const { return obliqueL_; }
    float obliqueAlpha() const { return obliqueAlpha_; }
};
