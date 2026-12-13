#pragma once

#include "Lights.h"
#include "SceneObjects.h"
#include "Texture.h"
#include <cmath>
#include <limits>
#include <memory>
#include <string>
#include <vector>

class Scene {
public:
    std::vector<std::unique_ptr<Object>> objects;
    Color ambientLight{0.34f, 0.35f, 0.38f};
    PointLight pointLight{{15.0f, 9.5f, 16.5f}, {0.42f, 0.40f, 0.36f}, true};
    SpotLight spotLight{
        {11.5f, 8.5f, 13.0f},
        Vec3{-0.05f, -1.0f, -0.20f}.normalized(),
        0.78f,
        4.0f,
        {0.45f, 0.43f, 0.35f},
        false
    };
    DirectionalLight dirLight{
        Vec3{-0.45f, -0.82f, -0.36f}.normalized(),
        {0.92f, 0.90f, 0.84f},
        true
    };
    Color background{0.55f, 0.78f, 0.95f};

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

    // Constrói um cilindro conectando dois pontos A -> B com raio r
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

    // Adiciona uma torre quadrada (4 pilares de madeira + plataforma + telhado cônico opcional)
    static void addTower(CompositeObject& pg, const std::string& tag,
                         float cx, float cz, float deckY, float postH,
                         const Material& woodMat, const Material* roofMat) {
        constexpr float half = 0.60f;
        constexpr float postW = 0.12f;
        const float ox[4] = {-half, half, -half, half};
        const float oz[4] = {-half, -half, half, half};
        for (int i = 0; i < 4; ++i) {
            addBox(pg, tag + " Pilar", woodMat,
                   Mat4::translation(cx + ox[i], 0.0f, cz + oz[i]) * Mat4::scale(postW, postH, postW));
        }
        // Plataforma
        addBox(pg, tag + " Plataforma", woodMat,
               Mat4::translation(cx, deckY - 0.12f, cz) * Mat4::scale(1.32f, 0.12f, 1.32f));
        // Telhado piramidal/cônico colorido
        if (roofMat) {
            addCone(pg, tag + " Telhado", *roofMat,
                    Mat4::translation(cx, postH - 0.05f, cz) * Mat4::scale(1.06f, 0.95f, 1.06f));
        }
    }

    // Guarda-corpo de ripas em um dos lados da torre (alinhado ao eixo X ou Z)
    static void addRailing(CompositeObject& pg, const std::string& tag,
                           float cx, float deckY, float cz, float length, bool alongX,
                           const Material& railMat) {
        Mat4 rot = alongX ? Mat4::identity() : Mat4::rotationY(1.5707963f);
        Mat4 base = Mat4::translation(cx, deckY, cz) * rot;
        // Travessas inferior e superior
        addBox(pg, tag + " Travessa Inf", railMat,
               base * Mat4::translation(0.0f, 0.12f, 0.0f) * Mat4::scale(length, 0.09f, 0.08f));
        addBox(pg, tag + " Travessa Sup", railMat,
               base * Mat4::translation(0.0f, 0.78f, 0.0f) * Mat4::scale(length, 0.11f, 0.09f));
        // Ripas verticais
        for (int i = -2; i <= 2; ++i) {
            float off = i * (length * 0.19f);
            addBox(pg, tag + " Ripa", railMat,
                   base * Mat4::translation(off, 0.12f, 0.0f) * Mat4::scale(0.09f, 0.70f, 0.06f));
        }
    }

    // Escorregador reto (rampa inclinada + abas laterais + suporte na base)
    static void addSlideRamp(CompositeObject& pg, const std::string& tag,
                             const Vec3& topCenter, const Vec3& botCenter, float width,
                             const Material& mainMat, const Material& endMat) {
        Vec3 diff = botCenter - topCenter;
        float horiz = std::hypot(diff.x, diff.z);
        float len = diff.length();
        float yaw = std::atan2(diff.x, diff.z);
        float pitch = std::atan2(topCenter.y - botCenter.y, horiz); // inclinação para baixo em +Z local

        Mat4 orient = Mat4::translation(topCenter) * Mat4::rotationY(yaw) * Mat4::rotationX(pitch);

        // Trecho superior (72% da rampa) + trecho final (28% na cor de saída)
        float len1 = len * 0.72f;
        float len2 = len * 0.28f;

        // Fundo da rampa
        addBox(pg, tag + " Rampa", mainMat,
               orient * Mat4::translation(0.0f, -0.08f, len1 * 0.5f) * Mat4::scale(width, 0.08f, len1));
        addBox(pg, tag + " Saida", endMat,
               orient * Mat4::translation(0.0f, -0.08f, len1 + len2 * 0.5f) * Mat4::scale(width, 0.08f, len2));

        // Abas laterais (esquerda e direita)
        const float sideX = width * 0.5f + 0.04f;
        for (float sx : {-sideX, sideX}) {
            addBox(pg, tag + " Aba", mainMat,
                   orient * Mat4::translation(sx, -0.06f, len1 * 0.5f) * Mat4::scale(0.08f, 0.28f, len1));
            addBox(pg, tag + " Aba Saida", endMat,
                   orient * Mat4::translation(sx, -0.06f, len1 + len2 * 0.5f) * Mat4::scale(0.08f, 0.28f, len2));
        }

        // Pé de apoio no solo na extremidade inferior
        if (botCenter.y > 0.05f) {
            addBox(pg, tag + " Base", endMat,
                   Mat4::translation(botCenter.x, 0.0f, botCenter.z) *
                   Mat4::rotationY(yaw) *
                   Mat4::scale(width * 0.85f, botCenter.y, 0.30f));
        }
    }

    static std::unique_ptr<CompositeObject> buildPlayground() {
        auto pg = std::make_unique<CompositeObject>("Playground Infantil");

        // Paleta fiel à foto ideia-briquedo.jpg
        Material woodMat    {{0.32f, 0.18f, 0.09f}, {0.62f, 0.34f, 0.15f}, {0.12f, 0.09f, 0.06f}, 16.0f, nullptr, 1.0f};
        Material darkWood   {{0.22f, 0.15f, 0.10f}, {0.38f, 0.27f, 0.18f}, {0.10f, 0.08f, 0.06f}, 14.0f, nullptr, 1.0f};
        Material orangeMat  {{0.42f, 0.18f, 0.04f}, {0.95f, 0.44f, 0.05f}, {0.35f, 0.25f, 0.15f}, 36.0f, nullptr, 1.0f};
        Material yellowMat  {{0.42f, 0.34f, 0.04f}, {0.96f, 0.80f, 0.08f}, {0.35f, 0.32f, 0.15f}, 36.0f, nullptr, 1.0f};
        Material tealMat    {{0.04f, 0.24f, 0.20f}, {0.06f, 0.54f, 0.44f}, {0.42f, 0.50f, 0.48f}, 56.0f, nullptr, 1.0f};
        Material blueMat    {{0.08f, 0.15f, 0.38f}, {0.18f, 0.34f, 0.82f}, {0.42f, 0.46f, 0.58f}, 56.0f, nullptr, 1.0f};
        Material redRailMat {{0.35f, 0.06f, 0.06f}, {0.82f, 0.12f, 0.10f}, {0.55f, 0.35f, 0.35f}, 64.0f, nullptr, 1.0f};
        Material purpleMat  {{0.20f, 0.10f, 0.35f}, {0.42f, 0.20f, 0.72f}, {0.35f, 0.30f, 0.45f}, 40.0f, nullptr, 1.0f};
        Material metalMat   {{0.25f, 0.25f, 0.27f}, {0.50f, 0.52f, 0.55f}, {0.75f, 0.75f, 0.80f}, 80.0f, nullptr, 1.0f};

        constexpr float deckY = 1.45f;
        constexpr float postH = 3.10f;

        // 1. Torre Principal (Frente-Centro): telhado laranja + painel jogo da velha
        addTower(*pg, "Torre Principal", 0.0f, 1.0f, deckY, postH, woodMat, &orangeMat);
        addRailing(*pg, "Guarda-Corpo Dir", 0.62f, deckY, 1.0f, 1.12f, false, orangeMat);

        // Painel Jogo da Velha (3x3 rolos roxo/amarelo/verde na frente da Torre Principal)
        const Material* rowMats[3] = {&tealMat, &yellowMat, &purpleMat};
        for (int r = 0; r < 3; ++r) {
            float ry = deckY + 0.14f + r * 0.27f;
            // Barra metálica horizontal
            addCylinder(*pg, "Barra Jogo da Velha", metalMat,
                        cylinderBetween({-0.55f, ry + 0.11f, 1.60f}, {0.55f, ry + 0.11f, 1.60f}, 0.022f));
            for (int c = -1; c <= 1; ++c) {
                addCylinder(*pg, "Rolo Colorido", *rowMats[r],
                            Mat4::translation(c * 0.30f, ry, 1.60f) * Mat4::scale(0.11f, 0.22f, 0.11f));
            }
        }

        // 2. Torre Traseira Direita (Telhado Amarelo)
        addTower(*pg, "Torre Amarela", 1.70f, -0.70f, deckY, postH, woodMat, &yellowMat);
        addRailing(*pg, "Guarda-Corpo Amarela", 1.70f, deckY, -1.32f, 1.12f, true, orangeMat);
        addRailing(*pg, "Guarda-Corpo Amarela Dir", 2.32f, deckY, -0.70f, 1.12f, false, orangeMat);

        // 3. Torre Traseira Esquerda (Telhado Laranja)
        addTower(*pg, "Torre Traseira Esq", -1.65f, -0.70f, deckY, postH, woodMat, &orangeMat);
        addRailing(*pg, "Guarda-Corpo Esq", -1.65f, deckY, -1.32f, 1.12f, true, orangeMat);

        // 4. Torre Lateral Esquerda (Sem telhado, com coqueiro azul no topo e guarda-corpo amarelo)
        addTower(*pg, "Torre Lateral Esq", -3.55f, -0.70f, deckY, 2.75f, woodMat, nullptr);
        addRailing(*pg, "Guarda-Corpo Amarelo", -3.55f, deckY, -1.32f, 1.12f, true, yellowMat);
        addRailing(*pg, "Guarda-Corpo Amarelo Lat", -4.17f, deckY, -0.70f, 1.12f, false, yellowMat);

        // Coqueirinho azul decorativo no topo da Torre Lateral Esquerda
        addCylinder(*pg, "Topo Azul Base", blueMat,
                    Mat4::translation(-3.55f, 2.70f, -0.70f) * Mat4::scale(0.16f, 0.45f, 0.16f));
        for (int i = 0; i < 4; ++i) {
            float ang = i * 1.5707963f + 0.4f;
            Mat4 leafX = Mat4::translation(-3.55f, 3.12f, -0.70f) *
                         Mat4::rotationY(ang) *
                         Mat4::rotationZ(-0.45f) *
                         Mat4::translation(0.38f, 0.0f, 0.0f) *
                         Mat4::scale(0.45f, 0.09f, 0.16f);
            addSphere(*pg, "Folha Topo Azul", blueMat, leafX);
        }

        // 5. Passarelas de madeira + Túnel Cilíndrico Verde-Teal entre as torres
        addBox(*pg, "Passarela Central", woodMat,
               Mat4::translation(0.0f, deckY - 0.12f, -0.70f) * Mat4::scale(2.15f, 0.12f, 1.15f));
        addBox(*pg, "Passarela Frontal", woodMat,
               Mat4::translation(0.0f, deckY - 0.12f, 0.15f) * Mat4::scale(1.15f, 0.12f, 0.65f));
        addCylinder(*pg, "Tunel Verde", tealMat,
                    cylinderBetween({-2.95f, deckY + 0.48f, -0.70f}, {-2.25f, deckY + 0.48f, -0.70f}, 0.46f));

        // 6. Escorregadores em rampa com abas laterais
        // Escorregador Verde-Teal (frente-direita da Torre Principal)
        addSlideRamp(*pg, "Escorregador Verde",
                     {0.68f, deckY, 0.95f}, {2.75f, 0.16f, 2.55f}, 0.72f, tealMat, tealMat);

        // Escorregador Azul com saída Laranja (frente da Torre Lateral Esquerda)
        addSlideRamp(*pg, "Escorregador Azul-Laranja",
                     {-3.55f, deckY, -0.05f}, {-4.20f, 0.18f, 2.35f}, 0.72f, blueMat, orangeMat);

        // Escorregador Azul Central (saindo da Torre Traseira Esquerda)
        addSlideRamp(*pg, "Escorregador Azul Central",
                     {-1.65f, deckY, -0.05f}, {-1.65f, 0.15f, 1.90f}, 0.65f, blueMat, blueMat);

        // 7. Escada de acesso com 6 degraus + corrimãos vermelhos (lado esquerdo da Torre Principal)
        Vec3 stairTop{-0.65f, deckY, 0.95f};
        Vec3 stairBot{-2.25f, 0.0f, 2.10f};
        Vec3 sDiff = stairBot - stairTop;
        float sYaw = std::atan2(sDiff.x, sDiff.z);
        float sLen = sDiff.length();
        float sHoriz = std::hypot(sDiff.x, sDiff.z);
        float sPitch = std::atan2(stairTop.y - stairBot.y, sHoriz);
        Mat4 sOrient = Mat4::translation(stairTop) * Mat4::rotationY(sYaw) * Mat4::rotationX(sPitch);

        for (float sx : {-0.34f, 0.34f}) {
            addBox(*pg, "Longarina Escada", darkWood,
                   sOrient * Mat4::translation(sx, -0.07f, sLen * 0.5f) * Mat4::scale(0.08f, 0.14f, sLen));
        }
        constexpr int kSteps = 6;
        for (int i = 1; i <= kSteps; ++i) {
            float frac = static_cast<float>(i) / static_cast<float>(kSteps + 1);
            Vec3 p = stairTop + sDiff * frac;
            addBox(*pg, "Degrau Escada", darkWood,
                   Mat4::translation(p.x, p.y - 0.04f, p.z) *
                   Mat4::rotationY(sYaw) *
                   Mat4::scale(0.66f, 0.06f, 0.24f));
        }
        // Corrimãos tubulares vermelhos
        Vec3 sideVec = Vec3{std::cos(sYaw), 0.0f, -std::sin(sYaw)} * 0.36f;
        Vec3 railOff{0.0f, 0.72f, 0.0f};
        addCylinder(*pg, "Corrimao Vermelho Esq", redRailMat,
                    cylinderBetween(stairTop + sideVec + railOff, stairBot + sideVec + railOff, 0.032f));
        addCylinder(*pg, "Corrimao Vermelho Dir", redRailMat,
                    cylinderBetween(stairTop - sideVec + railOff, stairBot - sideVec + railOff, 0.032f));
        addCylinder(*pg, "Poste Corrimao Esq", redRailMat,
                    cylinderBetween(stairBot + sideVec, stairBot + sideVec + railOff, 0.032f));
        addCylinder(*pg, "Poste Corrimao Dir", redRailMat,
                    cylinderBetween(stairBot - sideVec, stairBot - sideVec + railOff, 0.032f));

        return pg;
    }

    static std::unique_ptr<CompositeObject> buildTree(const std::string& name, float scaleH) {
        auto tree = std::make_unique<CompositeObject>(name);
        Material trunkMat{{0.24f, 0.15f, 0.08f}, {0.42f, 0.26f, 0.14f}, {0.08f, 0.06f, 0.04f}, 10.0f, nullptr, 1.0f};
        Material leafMat1{{0.08f, 0.25f, 0.08f}, {0.16f, 0.50f, 0.16f}, {0.10f, 0.14f, 0.10f}, 18.0f, nullptr, 1.0f};
        Material leafMat2{{0.10f, 0.30f, 0.09f}, {0.22f, 0.58f, 0.18f}, {0.10f, 0.15f, 0.10f}, 18.0f, nullptr, 1.0f};

        addCylinder(*tree, "Tronco", trunkMat, Mat4::scale(0.24f, 2.4f * scaleH, 0.24f));
        addSphere(*tree, "Copa Principal", leafMat1,
                  Mat4::translation(0.0f, 2.8f * scaleH, 0.0f) * Mat4::scale(1.35f, 1.05f * scaleH, 1.35f));
        addSphere(*tree, "Copa Dir", leafMat2,
                  Mat4::translation(0.75f, 2.35f * scaleH, 0.35f) * Mat4::scale(0.90f, 0.78f * scaleH, 0.90f));
        addSphere(*tree, "Copa Esq", leafMat2,
                  Mat4::translation(-0.70f, 2.45f * scaleH, -0.30f) * Mat4::scale(0.85f, 0.75f * scaleH, 0.85f));
        return tree;
    }

    static std::unique_ptr<CompositeObject> buildBench(const std::string& name) {
        auto bench = std::make_unique<CompositeObject>(name);
        Material woodMat{{0.30f, 0.16f, 0.08f}, {0.58f, 0.32f, 0.14f}, {0.12f, 0.09f, 0.06f}, 16.0f, nullptr, 1.0f};
        Material ironMat{{0.15f, 0.15f, 0.17f}, {0.22f, 0.23f, 0.26f}, {0.45f, 0.45f, 0.50f}, 48.0f, nullptr, 1.0f};

        addBox(*bench, "Assento", woodMat, Mat4::translation(0.0f, 0.42f, 0.0f) * Mat4::scale(1.8f, 0.08f, 0.55f));
        addBox(*bench, "Encosto", woodMat, Mat4::translation(0.0f, 0.52f, -0.24f) * Mat4::scale(1.8f, 0.45f, 0.07f));
        for (float lx : {-0.75f, 0.75f}) {
            for (float lz : {-0.20f, 0.20f}) {
                addCylinder(*bench, "Perna Banco", ironMat,
                            Mat4::translation(lx, 0.0f, lz) * Mat4::scale(0.035f, 0.42f, 0.035f));
            }
        }
        return bench;
    }

public:
    static Scene buildParkScene(TextureCache& texCache,
                                const std::string& groundTexPath = "assets/solo_parque.png") {
        Scene s;
        auto groundTex = texCache.load(groundTexPath);

        // 1. Piso emborrachado EPDM colorido (finito, estritamente no 1º octante: y = 0.2, x in [1, 23], z in [1, 22])
        Material epdmMat{{0.42f, 0.42f, 0.42f}, {0.95f, 0.95f, 0.95f}, {0.06f, 0.06f, 0.06f}, 12.0f, groundTex, 2.2f};
        auto ground = std::make_unique<FinitePlane>("Piso Emborrachado EPDM", epdmMat);
        ground->setTransform(Mat4::translation(12.0f, 0.2f, 11.5f) * Mat4::scale(22.0f, 1.0f, 21.0f));
        s.objects.push_back(std::move(ground));

        // 2. Playground Infantil Principal (posicionado em (12.2, 0.2, 10.5))
        auto playground = buildPlayground();
        playground->setTransform(Mat4::translation(12.2f, 0.2f, 10.5f));
        s.objects.push_back(std::move(playground));

        // 3. Árvores ao fundo do parque (Arvore Esquerda com cisalhamento orgânico — Bônus +0.5)
        auto tree1 = buildTree("Arvore Esquerda (Cisalhada)", 1.15f);
        tree1->setTransform(
            Mat4::translation(4.8f, 0.2f, 5.8f) *
            Mat4::shear(0.14f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f)
        );
        s.objects.push_back(std::move(tree1));

        auto tree2 = buildTree("Arvore Centro", 1.05f);
        tree2->setTransform(Mat4::translation(11.5f, 0.2f, 4.5f) * Mat4::rotationY(0.8f));
        s.objects.push_back(std::move(tree2));

        auto tree3 = buildTree("Arvore Direita", 1.25f);
        tree3->setTransform(Mat4::translation(18.2f, 0.2f, 6.2f) * Mat4::rotationY(-0.5f));
        s.objects.push_back(std::move(tree3));

        // 4. Banco de parque na lateral direita + cópia espelhada em plano arbitrário (Bônus +0.5)
        Mat4 benchXform = Mat4::translation(18.0f, 0.2f, 12.5f) * Mat4::rotationY(-0.55f);
        auto bench = buildBench("Banco do Parque");
        bench->setTransform(benchXform);
        s.objects.push_back(std::move(bench));

        auto benchMirrored = buildBench("Banco Espelhado");
        Mat4 mirror = Mat4::mirrorPlane(Vec3{12.0f, 0.0f, 0.0f}, Vec3{1.0f, 0.0f, 0.12f});
        benchMirrored->setTransform(mirror * benchXform);
        s.objects.push_back(std::move(benchMirrored));

        return s;
    }
};
