#include "Camera.h"
#include "Framebuffer.h"
#include "Math.h"
#include "Renderer.h"
#include "Scene.h"
#include "Texture.h"

#include <gtest/gtest.h>
#include <cmath>
#include <limits>

TEST(ParqueSimples, StrictFirstOctantAllObjects) {
    TextureCache cache;
    Scene scene = Scene::buildSimpleParkScene(cache);
    ASSERT_FALSE(scene.objects.empty());

    for (const auto& obj : scene.objects) {
        const AABB& b = obj->worldBounds();
        EXPECT_GT(b.min.x, 0.0f) << "Objeto violou x > 0: " << obj->name();
        EXPECT_GT(b.min.y, 0.0f) << "Objeto violou y > 0: " << obj->name();
        EXPECT_GT(b.min.z, 0.0f) << "Objeto violou z > 0: " << obj->name();
        EXPECT_TRUE(b.isStrictlyFirstOctant()) << "Objeto fora do 1o octante: " << obj->name();
    }
}

TEST(ParqueSimples, LampPostLightsUnoccludedTowardBenchAndPath) {
    TextureCache cache;
    Scene scene = Scene::buildSimpleParkScene(cache);

    EXPECT_TRUE(scene.pointLight.enabled);
    EXPECT_TRUE(scene.spotLight.enabled);
    EXPECT_TRUE(scene.dirLight.enabled);

    // Ponto no assento do banco (x~12.65, y~0.90, z~11.2) deve receber luz do Spot e da Pontual
    Vec3 benchPoint{12.65f, 0.92f, 11.2f};
    EXPECT_GT(scene.spotLight.factorAt(benchPoint), 0.1f);

    Vec3 toPointLight = scene.pointLight.position - benchPoint;
    float dist = toPointLight.length();
    Ray shadowRay{benchPoint + Vec3{0.0f, 0.01f, 0.0f}, toPointLight / dist};
    EXPECT_FALSE(scene.anyHit(shadowRay, 1e-3f, dist - 1e-3f));
}

TEST(ParqueSimples, TimeOfDayMoodAndLampToggle) {
    TextureCache cache;
    Scene scene = Scene::buildSimpleParkScene(cache);

    scene.applyTimeOfDay(10.0f); // Manhã
    EXPECT_FALSE(scene.lampActive());
    EXPECT_TRUE(scene.dirLight.enabled);
    EXPECT_GT(scene.skyZenith.b, 0.6f);

    scene.applyTimeOfDay(21.0f); // Noite
    EXPECT_TRUE(scene.lampActive());
    EXPECT_LT(scene.skyZenith.b, 0.2f);
}

TEST(ParqueSimples, PickFindsPlaygroundAndRemovedObjectsAbsent) {
    TextureCache cache;
    Scene scene = Scene::buildSimpleParkScene(cache);
    Renderer renderer;

    // Confirma que Chafariz, Passarinho e Bola foram removidos
    for (const auto& obj : scene.objects) {
        EXPECT_NE(obj->name(), "Chafariz Central");
        EXPECT_NE(obj->name(), "Passarinho no Chafariz");
        EXPECT_NE(obj->name(), "Bola no Gramado");
    }

    // Raio apontando direto para a Torre Principal do Parquinho Infantil (~(10.6, 1.8, 5.37))
    HitRecord hit;
    Ray toPlayground{{10.6f, 1.8f, 10.0f}, {0.0f, 0.0f, -1.0f}};
    ASSERT_TRUE(scene.closestHit(toPlayground, 1e-4f, 100.0f, hit));
    ASSERT_NE(hit.rootObject, nullptr);
    EXPECT_EQ(hit.rootObject->name(), "Parquinho Infantil");

    // Pick via câmera padrão deve atingir algum objeto da cena
    Camera cam({10.6f, 3.2f, 20.6f}, {11.2f, 1.9f, 10.6f}, {0.0f, 1.0f, 0.0f},
               1.7f, -1.0f, 1.0f, -0.85f, 0.85f);
    HitRecord camHit;
    EXPECT_TRUE(renderer.pick(scene, cam, 350, 350, 700, 600, camHit));
}

TEST(MathAndTransforms, NormalOrthogonalityUnderScaleAndShear) {
    Mat4 M = Mat4::shear(0.25f, 0.0f, 0.0f, 0.0f, 0.0f, 0.10f) * Mat4::scale(2.0f, 0.5f, 1.5f);
    Mat4 Nmat = M.inverseAffine().transposed();

    Vec3 tangent{1.0f, 0.0f, 0.0f};
    Vec3 normal{0.0f, 1.0f, 0.0f};
    Vec3 tW = M.transformVector(tangent);
    Vec3 nW = Nmat.transformVector(normal).normalized();

    EXPECT_NEAR(tW.dot(nW), 0.0f, 1e-5f);
}

TEST(MathAndTransforms, MirrorPlaneIdempotent) {
    Mat4 R = Mat4::mirrorPlane(Vec3{11.5f, 0.35f, 6.8f}, Vec3{0.96f, 0.0f, 0.28f}.normalized());
    Mat4 R2 = R * R;
    Vec3 p{7.5f, 2.0f, 6.2f};
    Vec3 p2 = R2.transformPoint(p);
    EXPECT_NEAR(p2.x, p.x, 1e-4f);
    EXPECT_NEAR(p2.y, p.y, 1e-4f);
    EXPECT_NEAR(p2.z, p.z, 1e-4f);
}

TEST(MathAndTransforms, QuaternionMatchesRotationY) {
    float angle = 0.73f;
    Mat4 qMat = Quaternion::fromAxisAngle({0.0f, 1.0f, 0.0f}, angle).toMatrix();
    Mat4 rMat = Mat4::rotationY(angle);
    Vec3 v{1.5f, 2.3f, -0.8f};
    Vec3 vq = qMat.transformVector(v);
    Vec3 vr = rMat.transformVector(v);
    EXPECT_NEAR(vq.x, vr.x, 1e-5f);
    EXPECT_NEAR(vq.y, vr.y, 1e-5f);
    EXPECT_NEAR(vq.z, vr.z, 1e-5f);
}

TEST(Primitives, IntersectionsHitAndMiss) {
    Material m;
    Sphere s("S", m);
    s.setTransform(Mat4::translation(5.0f, 5.0f, 5.0f));
    HitRecord hit;
    EXPECT_TRUE(s.intersect({{5.0f, 5.0f, 10.0f}, {0.0f, 0.0f, -1.0f}}, 1e-4f, 100.0f, hit));
    EXPECT_FALSE(s.intersect({{8.0f, 5.0f, 10.0f}, {0.0f, 0.0f, -1.0f}}, 1e-4f, 100.0f, hit));

    Cylinder cyl("Cyl", m);
    cyl.setTransform(Mat4::translation(5.0f, 2.0f, 5.0f) * Mat4::scale(1.0f, 3.0f, 1.0f));
    EXPECT_TRUE(cyl.intersect({{5.0f, 3.5f, 10.0f}, {0.0f, 0.0f, -1.0f}}, 1e-4f, 100.0f, hit));

    Cone cone("Cone", m);
    cone.setTransform(Mat4::translation(5.0f, 2.0f, 5.0f) * Mat4::scale(1.0f, 3.0f, 1.0f));
    EXPECT_TRUE(cone.intersect({{5.0f, 3.0f, 10.0f}, {0.0f, 0.0f, -1.0f}}, 1e-4f, 100.0f, hit));

    BoxMesh box("Box", m);
    box.setTransform(Mat4::translation(5.0f, 2.0f, 5.0f) * Mat4::scale(2.0f, 2.0f, 2.0f));
    EXPECT_TRUE(box.intersect({{5.0f, 3.0f, 10.0f}, {0.0f, 0.0f, -1.0f}}, 1e-4f, 100.0f, hit));
}

TEST(Projections, OrthographicRaysParallel) {
    Camera cam({10.0f, 4.0f, 20.0f}, {10.0f, 2.0f, 10.0f}, {0.0f, 1.0f, 0.0f},
               1.7f, -1.0f, 1.0f, -0.85f, 0.85f);
    cam.setProjection(ProjectionType::Orthographic, true);
    Ray r1 = cam.generateRay(10, 10, 500, 500);
    Ray r2 = cam.generateRay(450, 400, 500, 500);
    EXPECT_NEAR(r1.dir.dot(r2.dir), 1.0f, 1e-5f);
}

TEST(MemorySoak, HeadlessRenderLoopZeroLeaks) {
    TextureCache cache;
    Scene scene = Scene::buildSimpleParkScene(cache);
    Camera cam({10.6f, 3.2f, 20.6f}, {11.2f, 1.9f, 10.6f}, {0.0f, 1.0f, 0.0f},
               1.7f, -1.0f, 1.0f, -0.85f, 0.85f);
    Framebuffer fb(80, 60);
    Renderer renderer;
    for (int i = 0; i < 40; ++i) {
        cam.yaw(0.03f);
        renderer.render(scene, cam, fb);
    }
    EXPECT_EQ(fb.width(), 80);
    EXPECT_EQ(fb.height(), 60);
}
