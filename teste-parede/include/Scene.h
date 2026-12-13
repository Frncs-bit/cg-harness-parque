#pragma once

#include "Lights.h"
#include "SceneObjects.h"
#include "Texture.h"
#include <limits>
#include <memory>
#include <string>
#include <vector>

class Scene {
public:
    std::vector<std::unique_ptr<Object>> objects;
    Color ambientLight{0.22f, 0.22f, 0.24f};
    PointLight pointLight{{4.0f, 6.2f, 7.5f}, {0.95f, 0.90f, 0.82f}, true};
    SpotLight spotLight{
        {6.2f, 5.8f, 4.8f},
        Vec3{-0.10f, -1.0f, -0.15f}.normalized(),
        0.866f, // 30 deg
        6.0f,
        {1.0f, 0.88f, 0.62f},
        true
    };
    DirectionalLight dirLight{
        Vec3{-0.45f, -0.85f, -0.35f}.normalized(),
        {0.55f, 0.58f, 0.65f},
        true
    };
    Color background{0.08f, 0.11f, 0.16f};

    bool closestHit(const Ray& ray, float tMin, float tMax, HitRecord& hit) const {
        bool found = false;
        float closest = tMax;
        for (const auto& obj : objects) {
            if (obj->intersect(ray, tMin, closest, hit)) {
                found = true;
                closest = hit.t;
            }
        }
        return found;
    }

    bool anyHit(const Ray& ray, float tMin, float tMax) const {
        for (const auto& obj : objects) {
            if (obj->anyHit(ray, tMin, tMax)) return true;
        }
        return false;
    }

    Object* findMutableRoot(const Object* ptr) {
        if (!ptr) return nullptr;
        for (auto& obj : objects) {
            if (obj.get() == ptr) return obj.get();
        }
        return nullptr;
    }

    // Constrói a cena demonstrativa completa estritamente no 1º octante (x, y, z > 0)
    static Scene buildDemoScene(TextureCache& texCache,
                                const std::string& wallTexPath = "assets/parede.png",
                                const std::string& floorTexPath = "assets/piso.png") {
        Scene s;
        auto wallTex = texCache.load(wallTexPath);
        auto floorTex = texCache.load(floorTexPath);

        // 1. Piso finito com textura de madeira (y = 0.2 > 0, x in [1, 11], z in [1, 10])
        Material floorMat{{0.30f, 0.30f, 0.30f}, {0.85f, 0.85f, 0.85f}, {0.15f, 0.15f, 0.15f}, 24.0f, floorTex, 3.0f};
        auto floor = std::make_unique<FinitePlane>("Piso de Madeira", floorMat);
        floor->setTransform(Mat4::translation(6.0f, 0.2f, 5.5f) * Mat4::scale(10.0f, 1.0f, 9.0f));
        s.objects.push_back(std::move(floor));

        // 2. Parede de fundo finita com textura de pedra (z = 1.0 > 0, x in [1, 11], y in [0.2, 6.2])
        Material wallMat{{0.30f, 0.30f, 0.30f}, {0.85f, 0.85f, 0.85f}, {0.12f, 0.12f, 0.12f}, 20.0f, wallTex, 2.5f};
        auto wall = std::make_unique<FinitePlane>("Parede de Pedra", wallMat);
        wall->setTransform(
            Mat4::translation(6.0f, 3.2f, 1.0f) *
            Mat4::rotationX(1.5707963f) *
            Mat4::scale(10.0f, 1.0f, 6.0f)
        );
        s.objects.push_back(std::move(wall));

        // 3. Objeto Composto (RAII): Pedestal + Esfera Metálica (demonstra Pick hierárquico e auto-sombra)
        Material stoneMat{{0.25f, 0.25f, 0.28f}, {0.65f, 0.66f, 0.70f}, {0.20f, 0.20f, 0.22f}, 18.0f, nullptr, 1.0f};
        Material blueMetal{{0.12f, 0.20f, 0.35f}, {0.18f, 0.45f, 0.85f}, {0.90f, 0.92f, 1.0f}, 96.0f, nullptr, 1.0f};

        auto totem = std::make_unique<CompositeObject>("Totem (Pedestal + Esfera)");
        auto pedestal = std::make_unique<Cylinder>("Cilindro Pedestal", stoneMat);
        pedestal->setTransform(Mat4::scale(0.65f, 1.2f, 0.65f));
        auto orb = std::make_unique<Sphere>("Esfera Metalica", blueMetal);
        orb->setTransform(Mat4::translation(0.0f, 1.95f, 0.0f) * Mat4::scale(0.75f, 0.75f, 0.75f));
        totem->addChild(std::move(pedestal));
        totem->addChild(std::move(orb));
        totem->setTransform(Mat4::translation(5.8f, 0.2f, 4.2f));
        s.objects.push_back(std::move(totem));

        // 4. Cone de cerâmica vermelha (iluminado pelo Spot + Pontual)
        Material ceramicRed{{0.30f, 0.08f, 0.08f}, {0.82f, 0.16f, 0.16f}, {0.60f, 0.55f, 0.55f}, 64.0f, nullptr, 1.0f};
        auto cone = std::make_unique<Cone>("Cone Ceramico", ceramicRed);
        cone->setTransform(Mat4::translation(8.2f, 0.2f, 3.6f) * Mat4::scale(0.75f, 2.0f, 0.75f));
        s.objects.push_back(std::move(cone));

        // 5. Malha triangular (BoxMesh) com cisalhamento (+0.5) em bronze/dourado
        Material goldMat{{0.30f, 0.22f, 0.08f}, {0.85f, 0.64f, 0.20f}, {0.80f, 0.72f, 0.45f}, 72.0f, nullptr, 1.0f};
        auto shearedBox = std::make_unique<BoxMesh>("Malha Cisalhada (Bronze)", goldMat);
        shearedBox->setTransform(
            Mat4::translation(3.2f, 0.2f, 4.4f) *
            Mat4::shear(0.28f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f) *
            Mat4::scale(1.1f, 1.5f, 1.1f)
        );
        s.objects.push_back(std::move(shearedBox));

        // 6. Malha espelhada em plano arbitrário + rotação por quatérnio (verde esmeralda)
        Material emeraldMat{{0.08f, 0.25f, 0.14f}, {0.14f, 0.68f, 0.36f}, {0.50f, 0.70f, 0.55f}, 48.0f, nullptr, 1.0f};
        auto mirroredBox = std::make_unique<BoxMesh>("Malha Espelhada (Esmeralda)", emeraldMat);
        Mat4 qRot = Quaternion::fromAxisAngle(Vec3{0.2f, 1.0f, 0.3f}, 0.55f).toMatrix();
        Mat4 mirror = Mat4::mirrorPlane(Vec3{0.0f, 0.0f, 0.0f}, Vec3{1.0f, 0.0f, 0.3f});
        mirroredBox->setTransform(
            Mat4::translation(3.6f, 0.2f, 2.4f) *
            mirror *
            qRot *
            Mat4::scale(0.85f, 1.1f, 0.85f)
        );
        s.objects.push_back(std::move(mirroredBox));

        return s;
    }
};
