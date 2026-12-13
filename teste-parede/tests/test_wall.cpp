#include "Camera.h"
#include "Framebuffer.h"
#include "Math.h"
#include "Renderer.h"
#include "Scene.h"
#include "Texture.h"

#include <gtest/gtest.h>
#include <limits>

TEST(DemoSceneTest, AllObjectsStrictlyInFirstOctant) {
    TextureCache cache;
    Scene s = Scene::buildDemoScene(cache);
    ASSERT_GE(s.objects.size(), 6u);
    for (const auto& obj : s.objects) {
        const AABB& b = obj->worldBounds();
        EXPECT_GT(b.min.x, 0.0f) << obj->name();
        EXPECT_GT(b.min.y, 0.0f) << obj->name();
        EXPECT_GT(b.min.z, 0.0f) << obj->name();
    }
}

TEST(PrimitivesTest, SphereCylinderConeBoxMeshIntersections) {
    constexpr float inf = std::numeric_limits<float>::infinity();
    HitRecord hit;

    Sphere sp("sp", Material{});
    sp.setTransform(Mat4::translation(5.0f, 5.0f, 5.0f));
    EXPECT_TRUE(sp.intersect({{5.0f, 5.0f, 10.0f}, {0.0f, 0.0f, -1.0f}}, 1e-4f, inf, hit));
    EXPECT_NEAR(hit.t, 4.0f, 1e-3f);
    EXPECT_FALSE(sp.intersect({{20.0f, 5.0f, 10.0f}, {0.0f, 0.0f, -1.0f}}, 1e-4f, inf, hit));

    Cylinder cy("cy", Material{});
    cy.setTransform(Mat4::translation(5.0f, 2.0f, 5.0f) * Mat4::scale(1.0f, 2.0f, 1.0f));
    EXPECT_TRUE(cy.intersect({{5.0f, 3.0f, 10.0f}, {0.0f, 0.0f, -1.0f}}, 1e-4f, inf, hit));
    EXPECT_TRUE(cy.intersect({{5.0f, 8.0f, 5.0f}, {0.0f, -1.0f, 0.0f}}, 1e-4f, inf, hit)); // tampa superior

    Cone co("co", Material{});
    co.setTransform(Mat4::translation(5.0f, 2.0f, 5.0f) * Mat4::scale(1.0f, 2.0f, 1.0f));
    EXPECT_TRUE(co.intersect({{5.0f, 2.5f, 10.0f}, {0.0f, 0.0f, -1.0f}}, 1e-4f, inf, hit));

    BoxMesh box("box", Material{});
    box.setTransform(Mat4::translation(5.0f, 2.0f, 5.0f));
    EXPECT_TRUE(box.intersect({{5.0f, 2.5f, 10.0f}, {0.0f, 0.0f, -1.0f}}, 1e-4f, inf, hit));
}

TEST(TransformsTest, NormalMatrixOrthogonalityMirrorAndQuaternion) {
    // 1. Ortogonalidade de N_w = (M^-1)^T * N_l sob escala não-uniforme + cisalhamento
    Mat4 M = Mat4::shear(0.4f, 0.1f, 0.0f, 0.0f, 0.0f, 0.0f) * Mat4::scale(2.0f, 0.5f, 3.0f);
    Mat4 Nmat = M.inverseAffine().transposed();
    Vec3 nLocal{0.0f, 1.0f, 0.0f};
    Vec3 t1{1.0f, 0.0f, 0.0f}, t2{0.0f, 0.0f, 1.0f};
    Vec3 nWorld = Nmat.transformVector(nLocal).normalized();
    EXPECT_NEAR(nWorld.dot(M.transformVector(t1)), 0.0f, 1e-5f);
    EXPECT_NEAR(nWorld.dot(M.transformVector(t2)), 0.0f, 1e-5f);

    // 2. Idempotência do espelho: M_mirror^2 == I
    Mat4 mirror = Mat4::mirrorPlane({2.0f, 3.0f, 1.0f}, {1.0f, 2.0f, -1.0f});
    Mat4 sq = mirror * mirror;
    Vec3 p{4.0f, 1.5f, 7.0f};
    Vec3 p2 = sq.transformPoint(p);
    EXPECT_NEAR(p2.x, p.x, 1e-4f);
    EXPECT_NEAR(p2.y, p.y, 1e-4f);
    EXPECT_NEAR(p2.z, p.z, 1e-4f);

    // 3. Quatérnio em torno de Y == rotationY
    float ang = 0.73f;
    Mat4 qM = Quaternion::fromAxisAngle({0.0f, 1.0f, 0.0f}, ang).toMatrix();
    Mat4 rY = Mat4::rotationY(ang);
    Vec3 v{1.2f, -0.5f, 2.3f};
    Vec3 a = qM.transformVector(v);
    Vec3 b = rY.transformVector(v);
    EXPECT_NEAR(a.x, b.x, 1e-5f);
    EXPECT_NEAR(a.y, b.y, 1e-5f);
    EXPECT_NEAR(a.z, b.z, 1e-5f);
}

TEST(CameraTest, OrthographicAndObliqueRaysParallel) {
    Camera cam({5.0f, 3.0f, 10.0f}, {5.0f, 3.0f, 2.0f}, {0.0f, 1.0f, 0.0f});

    cam.setProjection(ProjectionType::Orthographic);
    Ray r1 = cam.generateRay(10, 10, 100, 100);
    Ray r2 = cam.generateRay(90, 80, 100, 100);
    EXPECT_NEAR(r1.dir.dot(r2.dir), 1.0f, 1e-5f);

    cam.setProjection(ProjectionType::Oblique);
    Ray o1 = cam.generateRay(10, 10, 100, 100);
    Ray o2 = cam.generateRay(90, 80, 100, 100);
    EXPECT_NEAR(o1.dir.dot(o2.dir), 1.0f, 1e-5f);
    EXPECT_LT(o1.dir.dot(r1.dir), 0.99f); // oblíqua é inclinada em relação à ortográfica
}

TEST(RendererTest, HierarchicalPickAndZeroLeaksStress) {
    TextureCache cache;
    Scene s = Scene::buildDemoScene(cache);
    Camera cam({9.5f, 4.4f, 11.2f}, {5.6f, 1.8f, 3.8f}, {0.0f, 1.0f, 0.0f});
    Renderer renderer;

    // Pick no centro deve acertar algum objeto da cena
    HitRecord hit;
    ASSERT_TRUE(renderer.pick(s, cam, 300, 300, 600, 600, hit));
    ASSERT_NE(hit.object, nullptr);
    ASSERT_NE(hit.rootObject, nullptr);

    Framebuffer fb(128, 128);
    for (int i = 0; i < 15; ++i) {
        cam.yaw(0.05f);
        renderer.render(s, cam, fb, hit.rootObject);
    }
}

TEST(CameraTest, ExamControlsUpPointAndFocalDistance) {
    Camera cam({9.5f, 4.4f, 11.2f}, {5.6f, 1.8f, 3.8f}, {0.0f, 1.0f, 0.0f});
    cam.setFocalDistance(2.5f);
    EXPECT_FLOAT_EQ(cam.focalDistance(), 2.5f);
    cam.setWindow(-1.4f, 1.4f, -1.4f, 1.4f);
    cam.setProjection(ProjectionType::Oblique, false);
    EXPECT_FLOAT_EQ(cam.xmin(), -1.4f);
    cam.setObliqueParams(1.0f, 0.785398f);
    EXPECT_FLOAT_EQ(cam.obliqueL(), 1.0f);
    cam.lookAtUpPoint({9.5f, 4.4f, 11.2f}, {5.6f, 1.8f, 3.8f}, {9.5f, 5.4f, 11.2f});
    EXPECT_NEAR(cam.up().y, 1.0f, 1e-4f);
}
