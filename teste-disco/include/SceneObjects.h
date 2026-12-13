#pragma once

#include "Math.h"
#include "Texture.h"
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

struct Material {
    Color ka{0.25f, 0.25f, 0.25f};
    Color kd{0.80f, 0.80f, 0.80f};
    Color ks{0.25f, 0.25f, 0.25f};
    float shininess = 32.0f;
    std::shared_ptr<Texture> texture;
    float tileScale = 1.0f;
    bool repeat = true;

    Color diffuseAt(float u, float v) const {
        if (texture && texture->valid()) {
            if (repeat) {
                return texture->sampleTiled(u * tileScale, v * tileScale);
            }
            return texture->sampleClamped(u * tileScale, v * tileScale);
        }
        return kd;
    }
};

class Object;

struct HitRecord {
    float t = 0.0f;
    Vec3 point;
    Vec3 normal;
    float u = 0.0f;
    float v = 0.0f;
    const Object* object = nullptr;
    const Object* rootObject = nullptr;
};

class Object {
protected:
    std::string name_;
    Material material_;
    Mat4 model_ = Mat4::identity();
    Mat4 invModel_ = Mat4::identity();
    Mat4 normalMat_ = Mat4::identity();
    float detSign_ = 1.0f;
    AABB worldBounds_;

    virtual AABB localBounds() const = 0;
    virtual bool intersectLocal(const Ray& localRay, float tMin, float tMax, HitRecord& hit) const = 0;

    void updateMatrices() {
        invModel_ = model_.inverseAffine();
        normalMat_ = invModel_.transposed();
        detSign_ = (model_.det3x3() < 0.0f) ? -1.0f : 1.0f;
        worldBounds_ = model_.transformAABB(localBounds());
    }

public:
    Object(std::string name, Material mat)
        : name_(std::move(name)), material_(std::move(mat)) {}
    virtual ~Object() = default;

    const std::string& name() const { return name_; }
    const Material& material() const { return material_; }
    const AABB& worldBounds() const { return worldBounds_; }

    virtual void setTransform(const Mat4& M) {
        model_ = M;
        updateMatrices();
    }

    virtual void applyTransform(const Mat4& M) {
        model_ = M * model_;
        updateMatrices();
    }

    virtual bool intersect(const Ray& worldRay, float tMin, float tMax, HitRecord& hit) const {
        if (!worldBounds_.intersect(worldRay, tMin, tMax)) return false;

        // Mantém localRay.dir sem normalizar para que t local == t mundo
        Ray localRay{
            invModel_.transformPoint(worldRay.origin),
            invModel_.transformVector(worldRay.dir)
        };

        HitRecord localHit;
        if (!intersectLocal(localRay, tMin, tMax, localHit)) return false;

        hit.t = localHit.t;
        hit.point = worldRay.at(localHit.t);
        Vec3 nWorld = normalMat_.transformVector(localHit.normal).normalized();
        if (nWorld.dot(worldRay.dir) > 0.0f) {
            nWorld = -nWorld;
        }
        hit.normal = nWorld;
        hit.u = localHit.u;
        hit.v = localHit.v;
        hit.object = this;
        hit.rootObject = this;
        return true;
    }

    virtual bool anyHit(const Ray& worldRay, float tMin, float tMax) const {
        HitRecord tmp;
        return intersect(worldRay, tMin, tMax, tmp);
    }
};

// Esfera canônica: centro (0, 0, 0), raio 1
class Sphere : public Object {
protected:
    AABB localBounds() const override {
        return {{-1.0f, -1.0f, -1.0f}, {1.0f, 1.0f, 1.0f}};
    }

    bool intersectLocal(const Ray& r, float tMin, float tMax, HitRecord& hit) const override {
        float a = r.dir.dot(r.dir);
        float b = r.origin.dot(r.dir);
        float c = r.origin.dot(r.origin) - 1.0f;
        float disc = b * b - a * c;
        if (disc < 0.0f) return false;
        float sq = std::sqrt(disc);

        float t = (-b - sq) / a;
        if (t < tMin || t > tMax) {
            t = (-b + sq) / a;
            if (t < tMin || t > tMax) return false;
        }

        Vec3 p = r.at(t);
        hit.t = t;
        hit.normal = p.normalized();
        hit.u = 0.5f + std::atan2(p.z, p.x) / (2.0f * 3.14159265f);
        hit.v = 0.5f - std::asin(std::clamp(p.y, -1.0f, 1.0f)) / 3.14159265f;
        return true;
    }

public:
    Sphere(std::string name, Material mat) : Object(std::move(name), std::move(mat)) {
        updateMatrices();
    }
};

// Cilindro canônico: eixo Y, y in [0, 1], raio 1, com tampas superior e inferior
class Cylinder : public Object {
protected:
    AABB localBounds() const override {
        return {{-1.0f, 0.0f, -1.0f}, {1.0f, 1.0f, 1.0f}};
    }

    bool intersectLocal(const Ray& r, float tMin, float tMax, HitRecord& hit) const override {
        bool found = false;
        float closest = tMax;
        Vec3 bestN;
        Vec3 bestP;

        // Superfície lateral
        float a = r.dir.x * r.dir.x + r.dir.z * r.dir.z;
        float b = r.origin.x * r.dir.x + r.origin.z * r.dir.z;
        float c = r.origin.x * r.origin.x + r.origin.z * r.origin.z - 1.0f;
        if (a > 1e-8f) {
            float disc = b * b - a * c;
            if (disc >= 0.0f) {
                float sq = std::sqrt(disc);
                float roots[2] = {(-b - sq) / a, (-b + sq) / a};
                for (float t : roots) {
                    if (t >= tMin && t < closest) {
                        Vec3 p = r.at(t);
                        if (p.y >= 0.0f && p.y <= 1.0f) {
                            closest = t;
                            bestP = p;
                            bestN = Vec3{p.x, 0.0f, p.z}.normalized();
                            found = true;
                        }
                    }
                }
            }
        }

        // Tampas y = 0 e y = 1
        if (std::fabs(r.dir.y) > 1e-8f) {
            float tBot = -r.origin.y / r.dir.y;
            if (tBot >= tMin && tBot < closest) {
                Vec3 p = r.at(tBot);
                if (p.x * p.x + p.z * p.z <= 1.0f) {
                    closest = tBot; bestP = p; bestN = {0.0f, -1.0f, 0.0f}; found = true;
                }
            }
            float tTop = (1.0f - r.origin.y) / r.dir.y;
            if (tTop >= tMin && tTop < closest) {
                Vec3 p = r.at(tTop);
                if (p.x * p.x + p.z * p.z <= 1.0f) {
                    closest = tTop; bestP = p; bestN = {0.0f, 1.0f, 0.0f}; found = true;
                }
            }
        }

        if (!found) return false;
        hit.t = closest;
        hit.normal = bestN;
        hit.u = 0.5f + std::atan2(bestP.z, bestP.x) / (2.0f * 3.14159265f);
        hit.v = 1.0f - bestP.y;
        return true;
    }

public:
    Cylinder(std::string name, Material mat) : Object(std::move(name), std::move(mat)) {
        updateMatrices();
    }
};

// Cone canônico: base em y = 0 (raio 1), vértice em (0, 1, 0), com base circular
class Cone : public Object {
protected:
    AABB localBounds() const override {
        return {{-1.0f, 0.0f, -1.0f}, {1.0f, 1.0f, 1.0f}};
    }

    bool intersectLocal(const Ray& r, float tMin, float tMax, HitRecord& hit) const override {
        bool found = false;
        float closest = tMax;
        Vec3 bestN;
        Vec3 bestP;

        float yPrime = r.origin.y - 1.0f;
        float a = r.dir.x * r.dir.x + r.dir.z * r.dir.z - r.dir.y * r.dir.y;
        float b = r.origin.x * r.dir.x + r.origin.z * r.dir.z - yPrime * r.dir.y;
        float c = r.origin.x * r.origin.x + r.origin.z * r.origin.z - yPrime * yPrime;

        auto testSide = [&](float t) {
            if (t >= tMin && t < closest) {
                Vec3 p = r.at(t);
                if (p.y >= 0.0f && p.y <= 1.0f) {
                    float rad = std::sqrt(p.x * p.x + p.z * p.z);
                    closest = t;
                    bestP = p;
                    bestN = Vec3{p.x, rad, p.z}.normalized();
                    found = true;
                }
            }
        };

        if (std::fabs(a) < 1e-8f) {
            if (std::fabs(b) > 1e-8f) testSide(-c / (2.0f * b));
        } else {
            float disc = b * b - a * c;
            if (disc >= 0.0f) {
                float sq = std::sqrt(disc);
                testSide((-b - sq) / a);
                testSide((-b + sq) / a);
            }
        }

        // Base circular em y = 0
        if (std::fabs(r.dir.y) > 1e-8f) {
            float tBase = -r.origin.y / r.dir.y;
            if (tBase >= tMin && tBase < closest) {
                Vec3 p = r.at(tBase);
                if (p.x * p.x + p.z * p.z <= 1.0f) {
                    closest = tBase; bestP = p; bestN = {0.0f, -1.0f, 0.0f}; found = true;
                }
            }
        }

        if (!found) return false;
        hit.t = closest;
        hit.normal = bestN;
        hit.u = 0.5f + std::atan2(bestP.z, bestP.x) / (2.0f * 3.14159265f);
        hit.v = 1.0f - bestP.y;
        return true;
    }

public:
    Cone(std::string name, Material mat) : Object(std::move(name), std::move(mat)) {
        updateMatrices();
    }
};

// Plano finito canônico no plano XZ: y = 0, x in [-0.5, 0.5], z in [-0.5, 0.5], normal +Y
class FinitePlane : public Object {
protected:
    AABB localBounds() const override {
        return {{-0.5f, -1e-4f, -0.5f}, {0.5f, 1e-4f, 0.5f}};
    }

    bool intersectLocal(const Ray& r, float tMin, float tMax, HitRecord& hit) const override {
        if (std::fabs(r.dir.y) < 1e-8f) return false;
        float t = -r.origin.y / r.dir.y;
        if (t < tMin || t > tMax) return false;

        Vec3 p = r.at(t);
        if (p.x < -0.5f || p.x > 0.5f || p.z < -0.5f || p.z > 0.5f) return false;

        hit.t = t;
        hit.normal = {0.0f, 1.0f, 0.0f};
        hit.u = p.x + 0.5f;
        hit.v = p.z + 0.5f;
        return true;
    }

public:
    FinitePlane(std::string name, Material mat) : Object(std::move(name), std::move(mat)) {
        updateMatrices();
    }
};

// Malha triangular (cubo unitário centrado em X,Z com base em y = 0 -> [-0.5,0.5] x [0,1] x [-0.5,0.5])
class BoxMesh : public Object {
    struct Tri { Vec3 v0, v1, v2; };
    std::vector<Tri> tris_;

    static bool intersectTri(const Ray& r, const Tri& tri, float tMin, float tMax,
                             float& outT, float& outU, float& outV, Vec3& outN) {
        constexpr float eps = 1e-7f;
        Vec3 e1 = tri.v1 - tri.v0;
        Vec3 e2 = tri.v2 - tri.v0;
        Vec3 h = r.dir.cross(e2);
        float a = e1.dot(h);
        if (std::fabs(a) < eps) return false;
        float f = 1.0f / a;
        Vec3 s = r.origin - tri.v0;
        float u = f * s.dot(h);
        if (u < 0.0f || u > 1.0f) return false;
        Vec3 q = s.cross(e1);
        float v = f * r.dir.dot(q);
        if (v < 0.0f || u + v > 1.0f) return false;
        float t = f * e2.dot(q);
        if (t < tMin || t > tMax) return false;

        outT = t;
        outU = u;
        outV = v;
        outN = e1.cross(e2).normalized();
        return true;
    }

protected:
    AABB localBounds() const override {
        return {{-0.5f, 0.0f, -0.5f}, {0.5f, 1.0f, 0.5f}};
    }

    bool intersectLocal(const Ray& r, float tMin, float tMax, HitRecord& hit) const override {
        bool found = false;
        float closest = tMax;
        for (const auto& tri : tris_) {
            float t, u, v;
            Vec3 n;
            if (intersectTri(r, tri, tMin, closest, t, u, v, n)) {
                closest = t;
                hit.t = t;
                hit.normal = n;
                hit.u = u;
                hit.v = v;
                found = true;
            }
        }
        return found;
    }

public:
    BoxMesh(std::string name, Material mat) : Object(std::move(name), std::move(mat)) {
        const Vec3 v[8] = {
            {-0.5f, 0.0f, -0.5f}, { 0.5f, 0.0f, -0.5f},
            { 0.5f, 0.0f,  0.5f}, {-0.5f, 0.0f,  0.5f},
            {-0.5f, 1.0f, -0.5f}, { 0.5f, 1.0f, -0.5f},
            { 0.5f, 1.0f,  0.5f}, {-0.5f, 1.0f,  0.5f}
        };
        const int idx[12][3] = {
            {0, 2, 1}, {0, 3, 2}, // baixo
            {4, 5, 6}, {4, 6, 7}, // topo
            {3, 6, 2}, {3, 7, 6}, // frente (+Z)
            {0, 1, 5}, {0, 5, 4}, // trás (-Z)
            {0, 4, 7}, {0, 7, 3}, // esquerda (-X)
            {1, 2, 6}, {1, 6, 5}  // direita (+X)
        };
        tris_.reserve(12);
        for (const auto& f : idx) {
            tris_.push_back({v[f[0]], v[f[1]], v[f[2]]});
        }
        updateMatrices();
    }
};

// Objeto Composto RAII com AABB envoltória e Pick Hierárquico
class CompositeObject : public Object {
    std::vector<std::unique_ptr<Object>> children_;

    void recomputeWorldBounds() {
        AABB b;
        for (const auto& c : children_) {
            b.expand(c->worldBounds());
        }
        b.padMinimum();
        worldBounds_ = b;
    }

protected:
    AABB localBounds() const override { return worldBounds_; }
    bool intersectLocal(const Ray&, float, float, HitRecord&) const override { return false; }

public:
    explicit CompositeObject(std::string name) : Object(std::move(name), Material{}) {}

    void addChild(std::unique_ptr<Object> child) {
        children_.push_back(std::move(child));
        recomputeWorldBounds();
    }

    void setTransform(const Mat4& M) override {
        for (auto& c : children_) c->applyTransform(M);
        recomputeWorldBounds();
    }

    void applyTransform(const Mat4& M) override {
        for (auto& c : children_) c->applyTransform(M);
        recomputeWorldBounds();
    }

    bool intersect(const Ray& worldRay, float tMin, float tMax, HitRecord& hit) const override {
        if (!worldBounds_.intersect(worldRay, tMin, tMax)) return false;
        bool hitAny = false;
        float closest = tMax;
        for (const auto& c : children_) {
            if (c->intersect(worldRay, tMin, closest, hit)) {
                hitAny = true;
                closest = hit.t;
                hit.rootObject = this;
            }
        }
        return hitAny;
    }

    bool anyHit(const Ray& worldRay, float tMin, float tMax) const override {
        if (!worldBounds_.intersect(worldRay, tMin, tMax)) return false;
        for (const auto& c : children_) {
            if (c->anyHit(worldRay, tMin, tMax)) return true;
        }
        return false;
    }
};
