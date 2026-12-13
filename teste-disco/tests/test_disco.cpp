#include "Camera.h"
#include "Framebuffer.h"
#include "Renderer.h"
#include "Scene.h"
#include "Texture.h"

#include <gtest/gtest.h>

TEST(RecordSceneTest, AllObjectsStrictlyInFirstOctant) {
    TextureCache cache;
    Scene s = Scene::buildRecordScene(cache);
    ASSERT_GE(s.objects.size(), 10u);
    for (const auto& obj : s.objects) {
        const AABB& b = obj->worldBounds();
        EXPECT_GT(b.min.x, 0.0f) << obj->name();
        EXPECT_GT(b.min.y, 0.0f) << obj->name();
        EXPECT_GT(b.min.z, 0.0f) << obj->name();
    }
}

TEST(RecordSceneTest, CacarolaTextureLoadsValidly) {
    TextureCache cache;
    auto tex = cache.load("assets/cacarola.jpg");
    ASSERT_NE(tex, nullptr);
    EXPECT_TRUE(tex->valid());
    EXPECT_GT(tex->width(), 50);
    EXPECT_GT(tex->height(), 50);
}

TEST(RecordSceneTest, PickTurntableCacarolaAndZeroLeaksRender) {
    TextureCache cache;
    Scene s = Scene::buildRecordScene(cache);
    Camera cam({6.0f, 3.2f, 7.9f}, {6.0f, 3.2f, 1.8f}, {0.0f, 1.0f, 0.0f}, 1.75f, -1.0f, 1.0f, -0.85f, 0.85f);
    Renderer renderer;

    // Pick central mirando o toca-discos
    HitRecord hit;
    ASSERT_TRUE(renderer.pick(s, cam, 350, 315, 700, 600, hit));
    ASSERT_NE(hit.rootObject, nullptr);
    EXPECT_EQ(hit.rootObject->name(), "Toca-Discos AT-LP120X");

    // Pick na parte superior mirando a capa do Caçarola
    HitRecord hitCover;
    ASSERT_TRUE(renderer.pick(s, cam, 350, 145, 700, 600, hitCover));
    ASSERT_NE(hitCover.rootObject, nullptr);
    EXPECT_EQ(hitCover.rootObject->name(), "Capa Cacarola - O Incopiavel");

    // Stress test curto de renderização sob ASan/UBSan (zero leaks)
    Framebuffer fb(140, 120);
    for (int i = 0; i < 6; ++i) {
        cam.yaw(0.05f);
        renderer.render(s, cam, fb, hit.rootObject);
    }
}

TEST(RecordSceneTest, CameraExamControlsAndLiveTransform) {
    Camera cam({8.0f, 4.0f, 10.0f}, {6.0f, 3.0f, 2.0f}, {0.0f, 1.0f, 0.0f});
    cam.setFocalDistance(2.4f);
    EXPECT_FLOAT_EQ(cam.focalDistance(), 2.4f);

    cam.setWindow(-1.5f, 1.5f, -1.2f, 1.2f);
    cam.setProjection(ProjectionType::Oblique, false);
    EXPECT_FLOAT_EQ(cam.xmin(), -1.5f);
    cam.setObliqueParams(1.0f, 0.785398f);
    EXPECT_FLOAT_EQ(cam.obliqueL(), 1.0f);

    // UpPoint = Eye + (0, 1, 0) deve gerar a mesma base que UpVector = (0, 1, 0)
    Camera camUpPt({8.0f, 4.0f, 10.0f}, {6.0f, 3.0f, 2.0f}, {0.0f, 1.0f, 0.0f});
    camUpPt.lookAtUpPoint({8.0f, 4.0f, 10.0f}, {6.0f, 3.0f, 2.0f}, {8.0f, 5.0f, 10.0f});
    EXPECT_NEAR(camUpPt.up().y, 1.0f, 1e-4f);

    // Transformação ao vivo em torno do centro mantendo 1º octante
    TextureCache cache;
    Scene s = Scene::buildRecordScene(cache);
    Object* obj = s.findMutableRoot(s.objects.back().get());
    ASSERT_NE(obj, nullptr);
    Vec3 c = obj->worldBounds().center();
    Mat4 R = Quaternion::fromAxisAngle({0.0f, 1.0f, 0.0f}, 0.25f).toMatrix();
    obj->applyTransform(Mat4::translation(c) * R * Mat4::translation(-c));
    EXPECT_TRUE(obj->worldBounds().isStrictlyFirstOctant());
}
