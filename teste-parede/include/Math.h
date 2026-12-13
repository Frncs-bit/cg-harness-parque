#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    Vec3() = default;
    Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}

    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3 operator/(float s) const { return {x / s, y / s, z / s}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }

    float dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    Vec3 cross(const Vec3& o) const {
        return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
    }
    float lengthSq() const { return dot(*this); }
    float length() const { return std::sqrt(lengthSq()); }
    Vec3 normalized() const {
        float len = length();
        return (len > 1e-8f) ? (*this / len) : Vec3{0.0f, 0.0f, 0.0f};
    }
    float operator[](int i) const { return i == 0 ? x : (i == 1 ? y : z); }
};

inline Vec3 operator*(float s, const Vec3& v) { return v * s; }

struct Color {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;

    Color() = default;
    Color(float r_, float g_, float b_) : r(r_), g(g_), b(b_) {}

    Color operator+(const Color& o) const { return {r + o.r, g + o.g, b + o.b}; }
    Color operator*(const Color& o) const { return {r * o.r, g * o.g, b * o.b}; }
    Color operator*(float s) const { return {r * s, g * s, b * s}; }

    Color clamped() const {
        return {
            std::clamp(r, 0.0f, 1.0f),
            std::clamp(g, 0.0f, 1.0f),
            std::clamp(b, 0.0f, 1.0f)
        };
    }
};

struct Ray {
    Vec3 origin;
    Vec3 dir;

    Vec3 at(float t) const { return origin + dir * t; }
};

struct AABB {
    Vec3 min{1e30f, 1e30f, 1e30f};
    Vec3 max{-1e30f, -1e30f, -1e30f};

    void expand(const Vec3& p) {
        min.x = std::min(min.x, p.x);
        min.y = std::min(min.y, p.y);
        min.z = std::min(min.z, p.z);
        max.x = std::max(max.x, p.x);
        max.y = std::max(max.y, p.y);
        max.z = std::max(max.z, p.z);
    }

    void expand(const AABB& b) {
        expand(b.min);
        expand(b.max);
    }

    void padMinimum(float eps = 1e-4f) {
        if (max.x - min.x < eps) { min.x -= eps; max.x += eps; }
        if (max.y - min.y < eps) { min.y -= eps; max.y += eps; }
        if (max.z - min.z < eps) { min.z -= eps; max.z += eps; }
    }

    Vec3 center() const { return (min + max) * 0.5f; }

    bool isStrictlyFirstOctant() const {
        return min.x > 0.0f && min.y > 0.0f && min.z > 0.0f;
    }

    bool intersect(const Ray& r, float tMin, float tMax) const {
        for (int axis = 0; axis < 3; ++axis) {
            float invD = 1.0f / r.dir[axis];
            float t0 = (min[axis] - r.origin[axis]) * invD;
            float t1 = (max[axis] - r.origin[axis]) * invD;
            if (invD < 0.0f) std::swap(t0, t1);
            tMin = t0 > tMin ? t0 : tMin;
            tMax = t1 < tMax ? t1 : tMax;
            if (tMax < tMin) return false;
        }
        return true;
    }
};

struct Mat4 {
    float m[4][4] = {
        {1, 0, 0, 0},
        {0, 1, 0, 0},
        {0, 0, 1, 0},
        {0, 0, 0, 1}
    };

    static Mat4 identity() { return Mat4{}; }

    static Mat4 translation(float tx, float ty, float tz) {
        Mat4 r;
        r.m[0][3] = tx; r.m[1][3] = ty; r.m[2][3] = tz;
        return r;
    }

    static Mat4 translation(const Vec3& t) { return translation(t.x, t.y, t.z); }

    static Mat4 scale(float sx, float sy, float sz) {
        Mat4 r;
        r.m[0][0] = sx; r.m[1][1] = sy; r.m[2][2] = sz;
        return r;
    }

    static Mat4 rotationX(float rad) {
        Mat4 r;
        float c = std::cos(rad), s = std::sin(rad);
        r.m[1][1] = c; r.m[1][2] = -s;
        r.m[2][1] = s; r.m[2][2] = c;
        return r;
    }

    static Mat4 rotationY(float rad) {
        Mat4 r;
        float c = std::cos(rad), s = std::sin(rad);
        r.m[0][0] = c;  r.m[0][2] = s;
        r.m[2][0] = -s; r.m[2][2] = c;
        return r;
    }

    static Mat4 rotationZ(float rad) {
        Mat4 r;
        float c = std::cos(rad), s = std::sin(rad);
        r.m[0][0] = c; r.m[0][1] = -s;
        r.m[1][0] = s; r.m[1][1] = c;
        return r;
    }

    // Cisalhamento: x' = x + sxy*y + sxz*z, etc.
    static Mat4 shear(float sxy, float sxz, float syx, float syz, float szx, float szy) {
        Mat4 r;
        r.m[0][1] = sxy; r.m[0][2] = sxz;
        r.m[1][0] = syx; r.m[1][2] = syz;
        r.m[2][0] = szx; r.m[2][1] = szy;
        return r;
    }

    // Espelho em relação a um plano passando por p0 com normal n (Householder)
    static Mat4 mirrorPlane(const Vec3& p0, const Vec3& normal) {
        Vec3 n = normal.normalized();
        Mat4 H;
        H.m[0][0] = 1.0f - 2.0f * n.x * n.x; H.m[0][1] = -2.0f * n.x * n.y;        H.m[0][2] = -2.0f * n.x * n.z;
        H.m[1][0] = -2.0f * n.y * n.x;        H.m[1][1] = 1.0f - 2.0f * n.y * n.y; H.m[1][2] = -2.0f * n.y * n.z;
        H.m[2][0] = -2.0f * n.z * n.x;        H.m[2][1] = -2.0f * n.z * n.y;        H.m[2][2] = 1.0f - 2.0f * n.z * n.z;
        return translation(p0) * H * translation(-p0);
    }

    Mat4 operator*(const Mat4& b) const {
        Mat4 r;
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 4; ++j) {
                float sum = 0.0f;
                for (int k = 0; k < 4; ++k) sum += m[i][k] * b.m[k][j];
                r.m[i][j] = sum;
            }
        }
        return r;
    }

    Vec3 transformPoint(const Vec3& p) const {
        float x = m[0][0] * p.x + m[0][1] * p.y + m[0][2] * p.z + m[0][3];
        float y = m[1][0] * p.x + m[1][1] * p.y + m[1][2] * p.z + m[1][3];
        float z = m[2][0] * p.x + m[2][1] * p.y + m[2][2] * p.z + m[2][3];
        float w = m[3][0] * p.x + m[3][1] * p.y + m[3][2] * p.z + m[3][3];
        return (std::fabs(w) > 1e-8f) ? Vec3{x / w, y / w, z / w} : Vec3{x, y, z};
    }

    Vec3 transformVector(const Vec3& v) const {
        return {
            m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z,
            m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
            m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z
        };
    }

    Mat4 transposed() const {
        Mat4 r;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                r.m[i][j] = m[j][i];
        return r;
    }

    float det3x3() const {
        return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1])
             - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
             + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    }

    // Inversa exata para matrizes afins 4x4 (última linha [0, 0, 0, 1])
    Mat4 inverseAffine() const {
        float det = det3x3();
        if (std::fabs(det) < 1e-10f) return identity();
        float invDet = 1.0f / det;

        Mat4 inv;
        inv.m[0][0] =  (m[1][1] * m[2][2] - m[1][2] * m[2][1]) * invDet;
        inv.m[0][1] = -(m[0][1] * m[2][2] - m[0][2] * m[2][1]) * invDet;
        inv.m[0][2] =  (m[0][1] * m[1][2] - m[0][2] * m[1][1]) * invDet;

        inv.m[1][0] = -(m[1][0] * m[2][2] - m[1][2] * m[2][0]) * invDet;
        inv.m[1][1] =  (m[0][0] * m[2][2] - m[0][2] * m[2][0]) * invDet;
        inv.m[1][2] = -(m[0][0] * m[1][2] - m[0][2] * m[1][0]) * invDet;

        inv.m[2][0] =  (m[1][0] * m[2][1] - m[1][1] * m[2][0]) * invDet;
        inv.m[2][1] = -(m[0][0] * m[2][1] - m[0][1] * m[2][0]) * invDet;
        inv.m[2][2] =  (m[0][0] * m[1][1] - m[0][1] * m[1][0]) * invDet;

        Vec3 t{m[0][3], m[1][3], m[2][3]};
        Vec3 invT = inv.transformVector(-t);
        inv.m[0][3] = invT.x;
        inv.m[1][3] = invT.y;
        inv.m[2][3] = invT.z;
        return inv;
    }

    AABB transformAABB(const AABB& local) const {
        AABB world;
        for (int i = 0; i < 8; ++i) {
            Vec3 corner{
                (i & 1) ? local.max.x : local.min.x,
                (i & 2) ? local.max.y : local.min.y,
                (i & 4) ? local.max.z : local.min.z
            };
            world.expand(transformPoint(corner));
        }
        world.padMinimum();
        return world;
    }
};

struct Quaternion {
    float w = 1.0f;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    static Quaternion fromAxisAngle(const Vec3& axis, float rad) {
        Vec3 u = axis.normalized();
        float half = 0.5f * rad;
        float s = std::sin(half);
        return {std::cos(half), u.x * s, u.y * s, u.z * s};
    }

    Quaternion normalized() const {
        float n = std::sqrt(w * w + x * x + y * y + z * z);
        if (n < 1e-8f) return {};
        return {w / n, x / n, y / n, z / n};
    }

    Mat4 toMatrix() const {
        Quaternion q = normalized();
        Mat4 M;
        M.m[0][0] = 1.0f - 2.0f * (q.y * q.y + q.z * q.z);
        M.m[0][1] = 2.0f * (q.x * q.y - q.z * q.w);
        M.m[0][2] = 2.0f * (q.x * q.z + q.y * q.w);

        M.m[1][0] = 2.0f * (q.x * q.y + q.z * q.w);
        M.m[1][1] = 1.0f - 2.0f * (q.x * q.x + q.z * q.z);
        M.m[1][2] = 2.0f * (q.y * q.z - q.x * q.w);

        M.m[2][0] = 2.0f * (q.x * q.z - q.y * q.w);
        M.m[2][1] = 2.0f * (q.y * q.z + q.x * q.w);
        M.m[2][2] = 1.0f - 2.0f * (q.x * q.x + q.y * q.y);
        return M;
    }

    Vec3 rotate(const Vec3& v) const {
        return toMatrix().transformVector(v);
    }
};
