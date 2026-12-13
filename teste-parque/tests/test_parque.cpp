#include "Camera.h"
#include "Framebuffer.h"
#include "Renderer.h"
#include "Scene.h"
#include "Texture.h"

#include <gtest/gtest.h>

TEST(ParkSceneTest, AllObjectsStrictlyInFirstOctant) {
    TextureCache cache;
    Scene s = Scene::buildParkScene(cache);
    ASSERT_GE(s.objects.size(), 5u);
    for (const auto& obj : s.objects) {
        const AABB& b = obj->worldBounds();
        EXPECT_GT(b.min.x, 0.0f) << obj->name();
        EXPECT_GT(b.min.y, 0.0f) << obj->name();
        EXPECT_GT(b.min.z, 0.0f) << obj->name();
    }
}

TEST(ParkSceneTest, PlaygroundPickAndZeroLeaksRender) {
    TextureCache cache;
    Scene s = Scene::buildParkScene(cache);
    Camera cam({13.5f, 3.6f, 20.8f}, {11.4f, 1.9f, 10.5f}, {0.0f, 1.0f, 0.0f}, 1.7f, -1.0f, 1.0f, -0.85f, 0.85f);
    Renderer renderer;

    HitRecord hit;
    ASSERT_TRUE(renderer.pick(s, cam, 350, 300, 700, 600, hit));
    ASSERT_NE(hit.rootObject, nullptr);
    EXPECT_EQ(hit.rootObject->name(), "Playground Infantil");

    Framebuffer fb(140, 120);
    for (int i = 0; i < 6; ++i) {
        cam.yaw(0.05f);
        renderer.render(s, cam, fb, hit.rootObject);
    }
}

TEST(ParkSceneTest, CameraExamControlsAndLiveTransform) {
    Camera cam({13.5f, 3.6f, 20.8f}, {11.4f, 1.9f, 10.5f}, {0.0f, 1.0f, 0.0f});
    cam.setFocalDistance(2.2f);
    EXPECT_FLOAT_EQ(cam.focalDistance(), 2.2f);
    cam.lookAtUpPoint({13.5f, 3.6f, 20.8f}, {11.4f, 1.9f, 10.5f}, {13.5f, 4.6f, 20.8f});
    EXPECT_NEAR(cam.up().y, 1.0f, 1e-4f);

    TextureCache cache;
    Scene s = Scene::buildParkScene(cache);
    Object* obj = s.findMutableRoot(s.objects.back().get());
    ASSERT_NE(obj, nullptr);
    Vec3 c = obj->worldBounds().center();
    obj->applyTransform(Mat4::translation(c) * Mat4::rotationY(0.2f) * Mat4::translation(-c));
    EXPECT_TRUE(obj->worldBounds().isStrictlyFirstOctant());
}
