#pragma once

#include "Lights.h"
#include "SceneObjects.h"
#include "Texture.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <string>
#include <vector>

class Scene {
public:
    std::vector<std::unique_ptr<Object>> objects;

    // Iluminação de fim de tarde para destacar o poste (Point + Spot) e a Direcional suave
    Color ambientLight{0.20f, 0.22f, 0.27f};

    // Luz Pontual (F1) montada no poste (logo abaixo do globo para não auto-ocluir)
    PointLight pointLight{
        {12.25f, 4.10f, 10.05f},
        {0.78f, 0.67f, 0.48f},
        true
    };

    // Luz Spot (F2) montada no poste apontando para o banco e o caminho
    SpotLight spotLight{
        {12.25f, 4.16f, 10.05f},
        Vec3{-0.18f, -0.95f, 0.25f}.normalized(),
        0.78f, // ~38.7 graus
        5.0f,
        {0.96f, 0.85f, 0.58f},
        true
    };

    // Luz Direcional (F3) suave (entardecer / luar) para contraste e sombras paralelas
    DirectionalLight dirLight{
        Vec3{-0.45f, -0.78f, -0.42f}.normalized(),
        {0.34f, 0.40f, 0.54f},
        true
    };

    Color background{0.14f, 0.20f, 0.34f};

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

private:
    static void addBox(CompositeObject& parent, const std::string& name, const Material& mat,
                       const Mat4& xform) {
        auto b = std::make_unique<BoxMesh>(name, mat);
        b->setTransform(xform);
        parent.addChild(std::move(b));
    }

    static void addCylinder(CompositeObject& parent, const std::string& name, const Material& mat,
                            const Mat4& xform) {
        auto c = std::make_unique<Cylinder>(name, mat);
        c->setTransform(xform);
        parent.addChild(std::move(c));
    }

    static void addCone(CompositeObject& parent, const std::string& name, const Material& mat,
                        const Mat4& xform) {
        auto c = std::make_unique<Cone>(name, mat);
        c->setTransform(xform);
        parent.addChild(std::move(c));
    }

    static void addSphere(CompositeObject& parent, const std::string& name, const Material& mat,
                          const Mat4& xform) {
        auto s = std::make_unique<Sphere>(name, mat);
        s->setTransform(xform);
        parent.addChild(std::move(s));
    }

    // Cilindro conectando ponto A -> B usando rotação em eixo arbitrário via Quatérnio
    static Mat4 cylinderBetween(const Vec3& a, const Vec3& b, float radius) {
        Vec3 diff = b - a;
        float len = diff.length();
        Vec3 dir = diff / len;
        Vec3 up{0.0f, 1.0f, 0.0f};
        Mat4 rot = Mat4::identity();
        float d = up.dot(dir);
        if (d < -0.9999f) {
            rot = Mat4::rotationX(3.14159265f);
        } else if (d < 0.9999f) {
            Vec3 axis = up.cross(dir).normalized();
            float ang = std::acos(std::clamp(d, -1.0f, 1.0f));
            rot = Quaternion::fromAxisAngle(axis, ang).toMatrix();
        }
        return Mat4::translation(a) * rot * Mat4::scale(radius, len, radius);
    }

    // Prefab em espaço local (base em y=0): Pinheiro (Cilindro + 3 Cones)
    static std::unique_ptr<CompositeObject> makePineTree(
        const std::string& name,
        const Material& trunkMat,
        const Material& pineMat,
        float scaleFactor = 1.0f) {
        auto tree = std::make_unique<CompositeObject>(name);
        addCylinder(*tree, "Tronco", trunkMat,
                    Mat4::scale(0.20f * scaleFactor, 1.35f * scaleFactor, 0.20f * scaleFactor));
        addCone(*tree, "Copa Base", pineMat,
                Mat4::translation(0.0f, 1.05f * scaleFactor, 0.0f) *
                    Mat4::scale(1.20f * scaleFactor, 1.55f * scaleFactor, 1.20f * scaleFactor));
        addCone(*tree, "Copa Media", pineMat,
                Mat4::translation(0.0f, 2.05f * scaleFactor, 0.0f) *
                    Mat4::scale(0.95f * scaleFactor, 1.35f * scaleFactor, 0.95f * scaleFactor));
        addCone(*tree, "Copa Topo", pineMat,
                Mat4::translation(0.0f, 2.95f * scaleFactor, 0.0f) *
                    Mat4::scale(0.65f * scaleFactor, 1.10f * scaleFactor, 0.65f * scaleFactor));
        return tree;
    }

    // Prefab em espaço local (base em y=0): Árvore Frondosa (Cilindros com Quatérnio + Esferas)
    static std::unique_ptr<CompositeObject> makeLeafyTree(
        const std::string& name,
        const Material& trunkMat,
        const Material& foliageMat) {
        auto tree = std::make_unique<CompositeObject>(name);
        // Tronco principal
        addCylinder(*tree, "Tronco", trunkMat, Mat4::scale(0.24f, 2.25f, 0.24f));
        // Galhos inclinados via Quatérnio (eixo arbitrário)
        addCylinder(*tree, "Galho Esq", trunkMat,
                    cylinderBetween({0.0f, 1.65f, 0.0f}, {-0.75f, 2.55f, 0.25f}, 0.11f));
        addCylinder(*tree, "Galho Dir", trunkMat,
                    cylinderBetween({0.0f, 1.80f, 0.0f}, {0.68f, 2.65f, -0.22f}, 0.10f));
        // Copa orgânica com esferas
        addSphere(*tree, "Copa Centro", foliageMat,
                  Mat4::translation(0.0f, 3.05f, 0.0f) * Mat4::scale(1.15f, 0.98f, 1.15f));
        addSphere(*tree, "Copa Esq", foliageMat,
                  Mat4::translation(-0.82f, 2.75f, 0.28f) * Mat4::scale(0.82f, 0.72f, 0.82f));
        addSphere(*tree, "Copa Dir", foliageMat,
                  Mat4::translation(0.75f, 2.85f, -0.25f) * Mat4::scale(0.78f, 0.70f, 0.78f));
        addSphere(*tree, "Copa Topo", foliageMat,
                  Mat4::translation(0.08f, 3.72f, 0.05f) * Mat4::scale(0.76f, 0.68f, 0.76f));
        return tree;
    }

    // Prefab em espaço local (base em y=0): Banco de Parque (Madeira + Ferro Fundido)
    static std::unique_ptr<CompositeObject> makeParkBench(
        const std::string& name,
        const Material& woodMat,
        const Material& metalMat) {
        auto bench = std::make_unique<CompositeObject>(name);

        // 4 pés metálicos (x = ±0.85, z = ±0.24)
        const float lx[2] = {-0.85f, 0.85f};
        const float lz[2] = {-0.24f, 0.24f};
        for (float x : lx) {
            for (float z : lz) {
                addBox(*bench, "Pe Metal", metalMat,
                       Mat4::translation(x, 0.0f, z) * Mat4::scale(0.07f, 0.48f, 0.07f));
            }
            // Travessa lateral inferior
            addBox(*bench, "Travessa Pe", metalMat,
                   Mat4::translation(x, 0.44f, 0.0f) * Mat4::scale(0.07f, 0.06f, 0.56f));
            // Suporte do encosto inclinado para trás (-Z local)
            addCylinder(*bench, "Suporte Encosto", metalMat,
                        cylinderBetween({x, 0.46f, -0.24f}, {x, 1.02f, -0.38f}, 0.035f));
            // Apoio de braço
            addBox(*bench, "Apoio Braco", metalMat,
                   Mat4::translation(x, 0.66f, 0.02f) * Mat4::scale(0.06f, 0.05f, 0.52f));
            addBox(*bench, "Coluna Braco", metalMat,
                   Mat4::translation(x, 0.48f, 0.24f) * Mat4::scale(0.05f, 0.20f, 0.05f));
        }

        // 3 ripas de madeira no assento
        const float seatZ[3] = {-0.18f, 0.0f, 0.18f};
        for (float z : seatZ) {
            addBox(*bench, "Ripa Assento", woodMat,
                   Mat4::translation(0.0f, 0.49f, z) * Mat4::scale(2.05f, 0.055f, 0.14f));
        }

        // 2 ripas de madeira no encosto (inclinadas acompanhando o suporte)
        Mat4 backTilt = Mat4::rotationX(-0.24f);
        addBox(*bench, "Ripa Encosto Inf", woodMat,
               Mat4::translation(0.0f, 0.72f, -0.30f) * backTilt * Mat4::scale(2.05f, 0.14f, 0.05f));
        addBox(*bench, "Ripa Encosto Sup", woodMat,
               Mat4::translation(0.0f, 0.92f, -0.35f) * backTilt * Mat4::scale(2.05f, 0.14f, 0.05f));

        return bench;
    }

    // Prefab em espaço local (base em y=0): Poste de Luz clássico (base em 0, cabeça deslocada em X/Z)
    static std::unique_ptr<CompositeObject> makeLampPost(
        const std::string& name,
        const Material& metalMat,
        const Material& glassMat,
        const Vec3& headOffsetLocal) {
        auto post = std::make_unique<CompositeObject>(name);

        // Base ornamental (Cilindro + Cone)
        addCylinder(*post, "Base Poste", metalMat, Mat4::scale(0.24f, 0.28f, 0.24f));
        addCone(*post, "Transicao Base", metalMat,
                Mat4::translation(0.0f, 0.28f, 0.0f) * Mat4::scale(0.22f, 0.35f, 0.22f));

        // Fuste principal
        addCylinder(*post, "Fuste Poste", metalMat,
                    Mat4::translation(0.0f, 0.25f, 0.0f) * Mat4::scale(0.09f, 4.10f, 0.09f));
        // Anel decorativo no topo do fuste
        addSphere(*post, "Remate Topo", metalMat,
                  Mat4::translation(0.0f, 4.38f, 0.0f) * Mat4::scale(0.13f, 0.13f, 0.13f));

        // Braço inclinado via Quatérnio saindo do fuste até a luminária
        Vec3 armStart{0.0f, 4.15f, 0.0f};
        Vec3 armEnd{headOffsetLocal.x, headOffsetLocal.y + 0.18f, headOffsetLocal.z};
        addCylinder(*post, "Braco Luminaria", metalMat, cylinderBetween(armStart, armEnd, 0.055f));
        // Mão-francesa de reforço
        addCylinder(*post, "Suporte Braco", metalMat,
                    cylinderBetween({0.0f, 3.65f, 0.0f},
                                    {headOffsetLocal.x * 0.65f, headOffsetLocal.y + 0.08f, headOffsetLocal.z * 0.65f},
                                    0.035f));

        // Cúpula cônica da luminária (Cone)
        addCone(*post, "Cupula Luminaria", metalMat,
                Mat4::translation(headOffsetLocal.x, headOffsetLocal.y - 0.02f, headOffsetLocal.z) *
                    Mat4::scale(0.38f, 0.34f, 0.38f));

        // Globo luminoso (Esfera) logo abaixo da cúpula
        addSphere(*post, "Globo Luminaria", glassMat,
                  Mat4::translation(headOffsetLocal.x, headOffsetLocal.y - 0.08f, headOffsetLocal.z) *
                      Mat4::scale(0.19f, 0.19f, 0.19f));

        return post;
    }

public:
    static Scene buildSimpleParkScene(TextureCache& texCache) {
        Scene scene;
        constexpr float kGroundY = 0.35f; // Topo do chão de grama (estritamente > 0)

        // Carregar texturas via TextureCache (RAII, carregamento único)
        auto grassTex = texCache.load("assets/grama.png");
        auto pathTex = texCache.load("assets/caminho.png");

        // === 6 MATERIAIS DISTINTOS (requisito mínimo: 4) ===
        // 1. Grama texturizada (fosca)
        Material grassMat;
        grassMat.ka = {0.55f, 0.55f, 0.55f};
        grassMat.kd = {0.26f, 0.52f, 0.20f};
        grassMat.ks = {0.06f, 0.08f, 0.06f};
        grassMat.shininess = 8.0f;
        grassMat.texture = grassTex;
        grassMat.tileScale = 10.0f;

        // 2. Caminho de pedras texturizado (fosco/mineral)
        Material stonePathMat;
        stonePathMat.ka = {0.52f, 0.52f, 0.52f};
        stonePathMat.kd = {0.72f, 0.68f, 0.60f};
        stonePathMat.ks = {0.14f, 0.14f, 0.14f};
        stonePathMat.shininess = 18.0f;
        stonePathMat.texture = pathTex;
        stonePathMat.tileScale = 6.0f;

        // 3. Madeira do banco e troncos
        Material woodMat;
        woodMat.ka = {0.42f, 0.36f, 0.30f};
        woodMat.kd = {0.58f, 0.34f, 0.18f};
        woodMat.ks = {0.22f, 0.18f, 0.14f};
        woodMat.shininess = 24.0f;

        Material barkMat;
        barkMat.ka = {0.36f, 0.30f, 0.24f};
        barkMat.kd = {0.38f, 0.24f, 0.14f};
        barkMat.ks = {0.08f, 0.07f, 0.06f};
        barkMat.shininess = 10.0f;

        // 4. Folhagem (pinheiro e copa frondosa)
        Material pineMat;
        pineMat.ka = {0.35f, 0.42f, 0.35f};
        pineMat.kd = {0.14f, 0.40f, 0.18f};
        pineMat.ks = {0.10f, 0.14f, 0.10f};
        pineMat.shininess = 14.0f;

        Material foliageMat;
        foliageMat.ka = {0.36f, 0.44f, 0.34f};
        foliageMat.kd = {0.22f, 0.54f, 0.20f};
        foliageMat.ks = {0.12f, 0.16f, 0.10f};
        foliageMat.shininess = 16.0f;

        // 5. Ferro fundido escuro polido (poste e estrutura do banco)
        Material metalMat;
        metalMat.ka = {0.25f, 0.27f, 0.30f};
        metalMat.kd = {0.18f, 0.20f, 0.24f};
        metalMat.ks = {0.75f, 0.78f, 0.85f};
        metalMat.shininess = 96.0f;

        // 6. Vidro/globo luminoso do poste (alto brilho especular e ambiente quente)
        Material lampGlassMat;
        lampGlassMat.ka = {1.0f, 0.95f, 0.78f};
        lampGlassMat.kd = {1.0f, 0.94f, 0.74f};
        lampGlassMat.ks = {0.95f, 0.92f, 0.82f};
        lampGlassMat.shininess = 128.0f;

        // === 1. CHÃO DE GRAMA (placa finita no 1º octante: x,z in [1,21], y in [0.10, 0.35]) ===
        {
            auto ground = std::make_unique<BoxMesh>("Chao de Grama", grassMat);
            ground->setTransform(Mat4::translation(11.0f, 0.10f, 11.0f) * Mat4::scale(20.0f, 0.25f, 20.0f));
            scene.objects.push_back(std::move(ground));
        }

        // === 2. CAMINHO DE PEDRAS (CompositeObject com lajotas + meio-fio) ===
        {
            auto path = std::make_unique<CompositeObject>("Caminho de Pedras");
            // Faixa principal do caminho (x in [8.8, 11.4], z in [2.0, 20.0])
            addBox(*path, "Leito Caminho", stonePathMat,
                   Mat4::translation(10.1f, kGroundY, 11.0f) * Mat4::scale(2.6f, 0.06f, 18.0f));

            // Meio-fio lateral esquerdo e direito
            Material curbMat = stonePathMat;
            curbMat.texture = nullptr;
            curbMat.kd = {0.62f, 0.60f, 0.56f};
            addBox(*path, "Meio-fio Esq", curbMat,
                   Mat4::translation(8.72f, kGroundY, 11.0f) * Mat4::scale(0.16f, 0.09f, 18.0f));
            addBox(*path, "Meio-fio Dir", curbMat,
                   Mat4::translation(11.48f, kGroundY, 11.0f) * Mat4::scale(0.16f, 0.09f, 18.0f));
            scene.objects.push_back(std::move(path));
        }

        // === 3. BANCO DO PARQUE (ao lado direito do caminho, voltado para o caminho) ===
        {
            auto bench = makeParkBench("Banco do Parque", woodMat, metalMat);
            // Rotação em Y de -90° (-pi/2) para ficar voltado para -X (olhando para o caminho)
            bench->applyTransform(
                Mat4::translation(12.65f, kGroundY, 11.2f) * Mat4::rotationY(-1.5707963f));
            scene.objects.push_back(std::move(bench));
        }

        // === 4. POSTE DE LUZ (logo atrás/ao lado do banco, com PointLight + SpotLight) ===
        {
            // Base do poste em (13.0, 0.35, 9.2); cabeça em (12.25, 4.56, 10.05)
            // Logo: offset local da cabeça = (-0.75, 4.21, +0.85)
            auto post = makeLampPost("Poste de Luz", metalMat, lampGlassMat, {-0.75f, 4.21f, 0.85f});
            post->applyTransform(Mat4::translation(13.0f, kGroundY, 9.2f));
            scene.objects.push_back(std::move(post));
        }

        // === 5. ÁRVORES (Pinheiros + Frondosas + Cisalhamento + Espelho em Plano Arbitrário) ===
        // 5a. Pinheiro Clássico à esquerda do caminho
        {
            auto pine1 = makePineTree("Pinheiro Esquerdo", barkMat, pineMat, 1.05f);
            pine1->applyTransform(Mat4::translation(6.4f, kGroundY, 10.2f));
            scene.objects.push_back(std::move(pine1));
        }

        // 5b. Árvore Frondosa à esquerda (com galhos inclinados via Quatérnio)
        {
            auto leafy1 = makeLeafyTree("Arvore Frondosa", barkMat, foliageMat);
            leafy1->applyTransform(Mat4::translation(6.8f, kGroundY, 14.8f) * Mat4::rotationY(0.45f));
            scene.objects.push_back(std::move(leafy1));
        }

        // 5c. Pinheiro ao Vento — usa CISALHAMENTO (bônus +0.5) integrado organicamente
        {
            auto pineShear = makePineTree("Pinheiro ao Vento (Cisalhamento)", barkMat, pineMat, 0.95f);
            Mat4 shearWind = Mat4::shear(0.16f, 0.0f, 0.0f, 0.0f, 0.0f, 0.06f);
            pineShear->applyTransform(Mat4::translation(15.6f, kGroundY, 13.6f) * shearWind);
            scene.objects.push_back(std::move(pineShear));
        }

        // 5d. Árvore Espelhada — usa ESPELHO EM PLANO ARBITRÁRIO (bônus +0.5)
        {
            auto leafyMirrored = makeLeafyTree("Arvore Espelhada (Plano Arbitrario)", barkMat, foliageMat);
            // Posiciona inicialmente em (7.5, kGroundY, 6.2) e espelha em plano oblíquo passando por (11.5, kGroundY, 6.8)
            Mat4 place = Mat4::translation(7.5f, kGroundY, 6.2f) * Mat4::scale(0.92f, 0.92f, 0.92f);
            Mat4 mirror = Mat4::mirrorPlane(Vec3{11.5f, kGroundY, 6.8f}, Vec3{0.96f, 0.0f, 0.28f}.normalized());
            leafyMirrored->applyTransform(mirror * place);
            scene.objects.push_back(std::move(leafyMirrored));
        }

        // 5e. Pinheiro de fundo (profundidade do parque)
        {
            auto pineBack = makePineTree("Pinheiro Fundo", barkMat, pineMat, 1.15f);
            pineBack->applyTransform(Mat4::translation(8.2f, kGroundY, 4.8f));
            scene.objects.push_back(std::move(pineBack));
        }

        return scene;
    }
};
