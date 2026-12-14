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
    Color skyHorizon{0.52f, 0.44f, 0.50f};
    Color skyZenith{0.10f, 0.16f, 0.30f};
    float timeOfDay = 17.8f; // 6.0 (manha) .. 22.0 (noite)

    // Ajusta atmosfera (ceu, sol/luar, ambiente e poste) de forma continua pela hora do dia
    void applyTimeOfDay(float hour) {
        timeOfDay = std::clamp(hour, 6.0f, 22.0f);

        auto lerpColor = [](const Color& a, const Color& b, float t) {
            return a * (1.0f - t) + b * t;
        };

        // 3 chaves principais: 10h (Manha/Dia), 17.8h (Entardecer), 21h (Noite)
        const Color dayHor{0.66f, 0.80f, 0.94f},   dayZen{0.22f, 0.48f, 0.82f};
        const Color duskHor{0.58f, 0.44f, 0.46f},  duskZen{0.11f, 0.17f, 0.32f};
        const Color nightHor{0.08f, 0.11f, 0.20f}, nightZen{0.02f, 0.04f, 0.10f};

        const Color dayAmb{0.34f, 0.36f, 0.38f};
        const Color duskAmb{0.21f, 0.21f, 0.26f};
        const Color nightAmb{0.10f, 0.12f, 0.18f};

        const Color dayDir{0.92f, 0.88f, 0.78f};
        const Color duskDir{0.46f, 0.44f, 0.52f};
        const Color nightDir{0.18f, 0.24f, 0.38f};

        // Trajetoria solar/lunar no ceu
        float tNorm = (timeOfDay - 6.0f) / 16.0f; // 0..1
        float azim = -1.15f + tNorm * 2.30f;      // leste -> oeste
        float elev = (timeOfDay < 19.0f)
                         ? (0.28f + 0.62f * std::sin(std::clamp((timeOfDay - 6.0f) / 13.0f, 0.0f, 1.0f) * 3.14159265f))
                         : 0.58f; // luar suave
        dirLight.direction = Vec3{std::sin(azim) * 0.65f, -elev, -0.45f}.normalized();

        if (timeOfDay <= 14.5f) {
            float t = std::clamp((timeOfDay - 6.0f) / 4.0f, 0.0f, 1.0f);
            skyHorizon = lerpColor(duskHor, dayHor, t);
            skyZenith = lerpColor(duskZen, dayZen, t);
            ambientLight = lerpColor(duskAmb, dayAmb, t);
            dirLight.intensity = lerpColor(duskDir, dayDir, t);
            pointLight.enabled = false;
            spotLight.enabled = false;
        } else if (timeOfDay <= 18.5f) {
            float t = std::clamp((timeOfDay - 14.5f) / 4.0f, 0.0f, 1.0f);
            skyHorizon = lerpColor(dayHor, duskHor, t);
            skyZenith = lerpColor(dayZen, duskZen, t);
            ambientLight = lerpColor(dayAmb, duskAmb, t);
            dirLight.intensity = lerpColor(dayDir, duskDir, t);
            bool lampOn = (timeOfDay >= 16.8f);
            pointLight.enabled = lampOn;
            spotLight.enabled = lampOn;
        } else {
            float t = std::clamp((timeOfDay - 18.5f) / 2.5f, 0.0f, 1.0f);
            skyHorizon = lerpColor(duskHor, nightHor, t);
            skyZenith = lerpColor(duskZen, nightZen, t);
            ambientLight = lerpColor(duskAmb, nightAmb, t);
            dirLight.intensity = lerpColor(duskDir, nightDir, t);
            pointLight.enabled = true;
            spotLight.enabled = true;
        }
        dirLight.enabled = true;
    }

    bool lampActive() const {
        return pointLight.enabled || spotLight.enabled;
    }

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

    // Helpers do Parquinho Infantil (linguagem coerente com teste-parque, paleta integrada ao parque)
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
        // Plataforma de madeira
        addBox(pg, tag + " Plataforma", woodMat,
               Mat4::translation(cx, deckY - 0.12f, cz) * Mat4::scale(1.32f, 0.12f, 1.32f));
        // Telhado cônico colorido
        if (roofMat) {
            addCone(pg, tag + " Telhado", *roofMat,
                    Mat4::translation(cx, postH - 0.05f, cz) * Mat4::scale(1.06f, 0.95f, 1.06f));
        }
    }

    static void addRailing(CompositeObject& pg, const std::string& tag,
                           float cx, float deckY, float cz, float length, bool alongX,
                           const Material& railMat) {
        Mat4 rot = alongX ? Mat4::identity() : Mat4::rotationY(1.5707963f);
        Mat4 base = Mat4::translation(cx, deckY, cz) * rot;
        addBox(pg, tag + " Travessa Inf", railMat,
               base * Mat4::translation(0.0f, 0.12f, 0.0f) * Mat4::scale(length, 0.09f, 0.08f));
        addBox(pg, tag + " Travessa Sup", railMat,
               base * Mat4::translation(0.0f, 0.78f, 0.0f) * Mat4::scale(length, 0.11f, 0.09f));
        for (int i = -2; i <= 2; ++i) {
            float off = i * (length * 0.19f);
            addBox(pg, tag + " Ripa", railMat,
                   base * Mat4::translation(off, 0.12f, 0.0f) * Mat4::scale(0.09f, 0.70f, 0.06f));
        }
    }

    static void addSlideRamp(CompositeObject& pg, const std::string& tag,
                             const Vec3& topCenter, const Vec3& botCenter, float width,
                             const Material& mainMat, const Material& endMat) {
        Vec3 diff = botCenter - topCenter;
        float horiz = std::hypot(diff.x, diff.z);
        float len = diff.length();
        float yaw = std::atan2(diff.x, diff.z);
        float pitch = std::atan2(topCenter.y - botCenter.y, horiz);

        Mat4 orient = Mat4::translation(topCenter) * Mat4::rotationY(yaw) * Mat4::rotationX(pitch);

        float len1 = len * 0.72f;
        float len2 = len * 0.28f;

        addBox(pg, tag + " Rampa", mainMat,
               orient * Mat4::translation(0.0f, -0.08f, len1 * 0.5f) * Mat4::scale(width, 0.08f, len1));
        addBox(pg, tag + " Saida", endMat,
               orient * Mat4::translation(0.0f, -0.08f, len1 + len2 * 0.5f) * Mat4::scale(width, 0.08f, len2));

        const float sideX = width * 0.5f + 0.04f;
        for (float sx : {-sideX, sideX}) {
            addBox(pg, tag + " Aba", mainMat,
                   orient * Mat4::translation(sx, -0.06f, len1 * 0.5f) * Mat4::scale(0.08f, 0.28f, len1));
            addBox(pg, tag + " Aba Saida", endMat,
                   orient * Mat4::translation(sx, -0.06f, len1 + len2 * 0.5f) * Mat4::scale(0.08f, 0.28f, len2));
        }

        if (botCenter.y > 0.05f) {
            addBox(pg, tag + " Base", endMat,
                   Mat4::translation(botCenter.x, 0.0f, botCenter.z) *
                   Mat4::rotationY(yaw) *
                   Mat4::scale(width * 0.85f, botCenter.y, 0.30f));
        }
    }

    // Prefab em espaço local (base em y=0): Parquinho Infantil inspirado no teste-parque,
    // compartilhando a madeira e o metal do parque com cores harmônicas ao entardecer.
    static std::unique_ptr<CompositeObject> makePlayground(
        const std::string& name,
        const Material& woodMat,
        const Material& darkWoodMat,
        const Material& metalMat,
        const Material& orangeMat,
        const Material& yellowMat,
        const Material& tealMat,
        const Material& blueMat,
        const Material& redRailMat,
        const Material& purpleMat) {
        auto pg = std::make_unique<CompositeObject>(name);

        constexpr float deckY = 1.45f;
        constexpr float postH = 3.10f;

        // 1. Torre Principal (Frente-Centro): telhado laranja + painel jogo da velha
        // (lado direito aberto para entrada do escorregador verde; lado esquerdo aberto para a escada)
        addTower(*pg, "Torre Principal", 0.0f, 1.0f, deckY, postH, woodMat, &orangeMat);

        // Painel Jogo da Velha (3x3 rolos coloridos na frente da Torre Principal)
        const Material* rowMats[3] = {&tealMat, &yellowMat, &purpleMat};
        for (int r = 0; r < 3; ++r) {
            float ry = deckY + 0.14f + r * 0.27f;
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

        // 6. Escorregadores em rampa com abas laterais (sem sobreposição com a escada)
        addSlideRamp(*pg, "Escorregador Verde",
                     {0.68f, deckY, 0.95f}, {2.75f, 0.16f, 2.55f}, 0.72f, tealMat, tealMat);
        addSlideRamp(*pg, "Escorregador Azul-Laranja",
                     {-3.55f, deckY, -0.05f}, {-4.20f, 0.18f, 2.35f}, 0.72f, blueMat, orangeMat);
        addSlideRamp(*pg, "Escorregador Azul Central",
                     {-1.65f, deckY, -0.05f}, {-2.30f, 0.15f, 1.85f}, 0.65f, blueMat, blueMat);

        // 7. Escada de acesso com 6 degraus + corrimãos vermelhos (lado esquerdo da Torre Principal, livre dos escorregadores)
        Vec3 stairTop{-0.65f, deckY, 0.95f};
        Vec3 stairBot{-1.10f, 0.0f, 2.55f};
        Vec3 sDiff = stairBot - stairTop;
        float sYaw = std::atan2(sDiff.x, sDiff.z);
        float sLen = sDiff.length();
        float sHoriz = std::hypot(sDiff.x, sDiff.z);
        float sPitch = std::atan2(stairTop.y - stairBot.y, sHoriz);
        Mat4 sOrient = Mat4::translation(stairTop) * Mat4::rotationY(sYaw) * Mat4::rotationX(sPitch);

        for (float sx : {-0.34f, 0.34f}) {
            addBox(*pg, "Longarina Escada", darkWoodMat,
                   sOrient * Mat4::translation(sx, -0.07f, sLen * 0.5f) * Mat4::scale(0.08f, 0.14f, sLen));
        }
        constexpr int kSteps = 6;
        for (int i = 1; i <= kSteps; ++i) {
            float frac = static_cast<float>(i) / static_cast<float>(kSteps + 1);
            Vec3 p = stairTop + sDiff * frac;
            addBox(*pg, "Degrau Escada", darkWoodMat,
                   Mat4::translation(p.x, p.y - 0.04f, p.z) *
                   Mat4::rotationY(sYaw) *
                   Mat4::scale(0.66f, 0.06f, 0.24f));
        }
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

    // Prefab em espaço local (base em y=0): Lixeira de parque (ferro + madeira + cobertura cônica)
    static std::unique_ptr<CompositeObject> makeTrashBin(
        const std::string& name,
        const Material& metalMat,
        const Material& woodMat) {
        auto bin = std::make_unique<CompositeObject>(name);
        // Base e corpo cilíndrico metálico interno
        addCylinder(*bin, "Base Lixeira", metalMat, Mat4::scale(0.27f, 0.07f, 0.27f));
        addCylinder(*bin, "Corpo Lixeira", metalMat,
                    Mat4::translation(0.0f, 0.06f, 0.0f) * Mat4::scale(0.22f, 0.64f, 0.22f));
        // 4 ripas verticais de madeira em torno do corpo (coeso com o banco)
        addBox(*bin, "Ripa Lixeira F", woodMat,
               Mat4::translation(0.0f, 0.09f, 0.225f) * Mat4::scale(0.22f, 0.56f, 0.04f));
        addBox(*bin, "Ripa Lixeira T", woodMat,
               Mat4::translation(0.0f, 0.09f, -0.225f) * Mat4::scale(0.22f, 0.56f, 0.04f));
        addBox(*bin, "Ripa Lixeira E", woodMat,
               Mat4::translation(-0.225f, 0.09f, 0.0f) * Mat4::scale(0.04f, 0.56f, 0.22f));
        addBox(*bin, "Ripa Lixeira D", woodMat,
               Mat4::translation(0.225f, 0.09f, 0.0f) * Mat4::scale(0.04f, 0.56f, 0.22f));
        // Anel superior + hastes + cobertura cônica contra chuva
        addCylinder(*bin, "Anel Topo", metalMat,
                    Mat4::translation(0.0f, 0.68f, 0.0f) * Mat4::scale(0.26f, 0.04f, 0.26f));
        addCylinder(*bin, "Haste Dir", metalMat,
                    Mat4::translation(0.21f, 0.70f, 0.0f) * Mat4::scale(0.022f, 0.22f, 0.022f));
        addCylinder(*bin, "Haste Esq", metalMat,
                    Mat4::translation(-0.21f, 0.70f, 0.0f) * Mat4::scale(0.022f, 0.22f, 0.022f));
        addCone(*bin, "Tampa Lixeira", metalMat,
                Mat4::translation(0.0f, 0.90f, 0.0f) * Mat4::scale(0.32f, 0.20f, 0.32f));
        return bin;
    }

    // Prefab em espaço local (base em y=0): Placa direcional de madeira do parque
    static std::unique_ptr<CompositeObject> makeParkSign(
        const std::string& name,
        const Material& woodMat,
        const Material& signBoardMat,
        const Material& metalMat) {
        auto sign = std::make_unique<CompositeObject>(name);
        addCylinder(*sign, "Base Placa", metalMat, Mat4::scale(0.11f, 0.14f, 0.11f));
        addCylinder(*sign, "Poste Placa", woodMat,
                    Mat4::translation(0.0f, 0.12f, 0.0f) * Mat4::scale(0.065f, 1.82f, 0.065f));
        addCone(*sign, "Remate Placa", metalMat,
                Mat4::translation(0.0f, 1.93f, 0.0f) * Mat4::scale(0.09f, 0.12f, 0.09f));

        // Tabuleta superior apontando para o Parquinho
        addBox(*sign, "Tabuleta Parquinho", signBoardMat,
               Mat4::translation(0.30f, 1.56f, 0.02f) * Mat4::rotationY(-0.28f) *
                   Mat4::scale(0.76f, 0.18f, 0.045f));
        // Tabuleta inferior apontando para o Bosque/Banco
        addBox(*sign, "Tabuleta Bosque", signBoardMat,
               Mat4::translation(-0.26f, 1.28f, -0.02f) * Mat4::rotationY(0.34f) *
                   Mat4::scale(0.68f, 0.17f, 0.045f));
        return sign;
    }

    // Prefab em espaço local (base em y=0): Canteiro florido com borda de pedra
    static std::unique_ptr<CompositeObject> makeFlowerBed(
        const std::string& name,
        const Material& stoneMat,
        const Material& bushMat,
        const Material& flowerMatA,
        const Material& flowerMatB) {
        auto bed = std::make_unique<CompositeObject>(name);
        addCylinder(*bed, "Borda Canteiro", stoneMat, Mat4::scale(0.76f, 0.14f, 0.76f));
        // Arbustos em camadas
        addSphere(*bed, "Arbusto Centro", bushMat,
                  Mat4::translation(0.0f, 0.34f, 0.0f) * Mat4::scale(0.54f, 0.38f, 0.54f));
        addSphere(*bed, "Arbusto Esq", bushMat,
                  Mat4::translation(-0.34f, 0.28f, 0.18f) * Mat4::scale(0.36f, 0.28f, 0.36f));
        addSphere(*bed, "Arbusto Dir", bushMat,
                  Mat4::translation(0.32f, 0.28f, -0.16f) * Mat4::scale(0.35f, 0.27f, 0.35f));
        // Flores coloridas pontuando a folhagem
        addSphere(*bed, "Flor 1", flowerMatA,
                  Mat4::translation(0.14f, 0.62f, 0.22f) * Mat4::scale(0.09f, 0.09f, 0.09f));
        addSphere(*bed, "Flor 2", flowerMatB,
                  Mat4::translation(-0.20f, 0.56f, 0.28f) * Mat4::scale(0.085f, 0.085f, 0.085f));
        addSphere(*bed, "Flor 3", flowerMatA,
                  Mat4::translation(-0.32f, 0.48f, -0.12f) * Mat4::scale(0.08f, 0.08f, 0.08f));
        addSphere(*bed, "Flor 4", flowerMatB,
                  Mat4::translation(0.34f, 0.50f, 0.08f) * Mat4::scale(0.085f, 0.085f, 0.085f));
        addSphere(*bed, "Flor 5", flowerMatA,
                  Mat4::translation(0.02f, 0.68f, -0.18f) * Mat4::scale(0.08f, 0.08f, 0.08f));
        return bed;
    }

    // Prefab em espaço local (base em y=0): Livro e Caneca deixados no banco
    static std::unique_ptr<CompositeObject> makeBenchProps(
        const std::string& name,
        const Material& bookCoverMat,
        const Material& pageMat,
        const Material& mugMat,
        const Material& coffeeMat) {
        auto props = std::make_unique<CompositeObject>(name);
        // Livro de capa dura ligeiramente girado
        Mat4 bookRot = Mat4::rotationY(0.35f);
        addBox(*props, "Capa Livro", bookCoverMat,
               Mat4::translation(0.0f, 0.0f, 0.0f) * bookRot * Mat4::scale(0.28f, 0.048f, 0.20f));
        addBox(*props, "Paginas Livro", pageMat,
               Mat4::translation(0.008f, 0.008f, 0.0f) * bookRot * Mat4::scale(0.26f, 0.032f, 0.185f));
        // Caneca de cerâmica ao lado do livro
        addCylinder(*props, "Caneca", mugMat,
                    Mat4::translation(0.06f, 0.0f, 0.24f) * Mat4::scale(0.055f, 0.115f, 0.055f));
        addCylinder(*props, "Cafe", coffeeMat,
                    Mat4::translation(0.06f, 0.095f, 0.24f) * Mat4::scale(0.045f, 0.022f, 0.045f));
        return props;
    }

    // Prefab em espaço local (base em y=0): Cerca baixa de fundo do parque
    static std::unique_ptr<CompositeObject> makeParkFence(
        const std::string& name,
        const Material& woodMat,
        const Material& metalMat,
        float totalLength,
        int numPosts) {
        auto fence = std::make_unique<CompositeObject>(name);
        float halfLen = 0.5f * totalLength;
        for (int i = 0; i < numPosts; ++i) {
            float t = (numPosts > 1) ? static_cast<float>(i) / static_cast<float>(numPosts - 1) : 0.5f;
            float x = -halfLen + t * totalLength;
            addBox(*fence, "Mourao Cerca", woodMat,
                   Mat4::translation(x, 0.0f, 0.0f) * Mat4::scale(0.11f, 0.84f, 0.11f));
            addSphere(*fence, "Remate Mourao", metalMat,
                      Mat4::translation(x, 0.87f, 0.0f) * Mat4::scale(0.07f, 0.07f, 0.07f));
        }
        // Duas travessas horizontais contínuas
        addBox(*fence, "Travessa Sup", woodMat,
               Mat4::translation(0.0f, 0.64f, 0.0f) * Mat4::scale(totalLength, 0.08f, 0.06f));
        addBox(*fence, "Travessa Inf", woodMat,
               Mat4::translation(0.0f, 0.30f, 0.0f) * Mat4::scale(totalLength, 0.08f, 0.06f));
        return fence;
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

        // 6. Vidro/globo luminoso do poste (brilho especular + emissão quente quando ligado)
        Material lampGlassMat;
        lampGlassMat.ka = {0.85f, 0.80f, 0.68f};
        lampGlassMat.kd = {0.95f, 0.90f, 0.74f};
        lampGlassMat.ks = {0.95f, 0.92f, 0.82f};
        lampGlassMat.emissive = {0.92f, 0.80f, 0.48f};
        lampGlassMat.shininess = 128.0f;

        // 7. Pedra clara esculpida (bordas do parquinho, canteiros e meio-fio)
        Material carvedStoneMat;
        carvedStoneMat.ka = {0.48f, 0.47f, 0.45f};
        carvedStoneMat.kd = {0.72f, 0.70f, 0.65f};
        carvedStoneMat.ks = {0.20f, 0.20f, 0.20f};
        carvedStoneMat.shininess = 26.0f;

        // 8. Materiais do Parquinho Infantil (paleta inspirada no teste-parque, harmonizada ao parque)
        Material playPadMat; // Piso emborrachado/areia compacta verde-sálvia suave
        playPadMat.ka = {0.28f, 0.34f, 0.30f};
        playPadMat.kd = {0.32f, 0.44f, 0.38f};
        playPadMat.ks = {0.06f, 0.07f, 0.06f};
        playPadMat.shininess = 10.0f;

        Material pgOrangeMat;
        pgOrangeMat.ka = {0.38f, 0.18f, 0.07f};
        pgOrangeMat.kd = {0.84f, 0.42f, 0.12f};
        pgOrangeMat.ks = {0.28f, 0.22f, 0.15f};
        pgOrangeMat.shininess = 34.0f;

        Material pgYellowMat;
        pgYellowMat.ka = {0.40f, 0.32f, 0.08f};
        pgYellowMat.kd = {0.88f, 0.72f, 0.18f};
        pgYellowMat.ks = {0.28f, 0.25f, 0.14f};
        pgYellowMat.shininess = 34.0f;

        Material pgTealMat;
        pgTealMat.ka = {0.08f, 0.22f, 0.20f};
        pgTealMat.kd = {0.12f, 0.48f, 0.42f};
        pgTealMat.ks = {0.36f, 0.42f, 0.40f};
        pgTealMat.shininess = 52.0f;

        Material pgBlueMat;
        pgBlueMat.ka = {0.10f, 0.18f, 0.34f};
        pgBlueMat.kd = {0.20f, 0.36f, 0.70f};
        pgBlueMat.ks = {0.36f, 0.40f, 0.50f};
        pgBlueMat.shininess = 52.0f;

        Material pgRedRailMat;
        pgRedRailMat.ka = {0.30f, 0.08f, 0.08f};
        pgRedRailMat.kd = {0.72f, 0.16f, 0.14f};
        pgRedRailMat.ks = {0.48f, 0.32f, 0.32f};
        pgRedRailMat.shininess = 60.0f;

        Material pgPurpleMat;
        pgPurpleMat.ka = {0.20f, 0.12f, 0.30f};
        pgPurpleMat.kd = {0.44f, 0.24f, 0.64f};
        pgPurpleMat.ks = {0.28f, 0.24f, 0.36f};
        pgPurpleMat.shininess = 38.0f;

        // 9. Materiais de detalhes vivos (flores, livro e caneca)
        Material flowerCoralMat;
        flowerCoralMat.ka = {0.48f, 0.22f, 0.22f};
        flowerCoralMat.kd = {0.88f, 0.32f, 0.36f};
        flowerCoralMat.ks = {0.22f, 0.18f, 0.18f};
        flowerCoralMat.shininess = 22.0f;

        Material flowerGoldMat;
        flowerGoldMat.ka = {0.50f, 0.44f, 0.18f};
        flowerGoldMat.kd = {0.95f, 0.78f, 0.20f};
        flowerGoldMat.ks = {0.25f, 0.22f, 0.14f};
        flowerGoldMat.shininess = 24.0f;

        Material signBoardMat = woodMat;
        signBoardMat.kd = {0.70f, 0.50f, 0.30f};

        Material bookCoverMat;
        bookCoverMat.ka = {0.35f, 0.12f, 0.15f};
        bookCoverMat.kd = {0.62f, 0.16f, 0.20f};
        bookCoverMat.ks = {0.20f, 0.16f, 0.16f};
        bookCoverMat.shininess = 28.0f;

        Material pageMat;
        pageMat.ka = {0.65f, 0.63f, 0.58f};
        pageMat.kd = {0.92f, 0.89f, 0.82f};
        pageMat.ks = {0.08f, 0.08f, 0.08f};
        pageMat.shininess = 8.0f;

        Material mugMat;
        mugMat.ka = {0.55f, 0.54f, 0.50f};
        mugMat.kd = {0.90f, 0.88f, 0.84f};
        mugMat.ks = {0.65f, 0.65f, 0.65f};
        mugMat.shininess = 84.0f;

        Material coffeeMat;
        coffeeMat.ka = {0.16f, 0.10f, 0.06f};
        coffeeMat.kd = {0.22f, 0.12f, 0.06f};
        coffeeMat.ks = {0.45f, 0.38f, 0.32f};
        coffeeMat.shininess = 72.0f;

        // === 1. CHÃO DE GRAMA (placa finita no 1º octante: x,z in [1,21], y in [0.10, 0.35]) ===
        {
            auto ground = std::make_unique<BoxMesh>("Chao de Grama", grassMat);
            ground->setTransform(Mat4::translation(11.0f, 0.10f, 11.0f) * Mat4::scale(20.0f, 0.25f, 20.0f));
            scene.objects.push_back(std::move(ground));
        }

        // === 2. CAMINHO DE PEDRAS (conecta a entrada à área do Parquinho Infantil) ===
        {
            auto path = std::make_unique<CompositeObject>("Caminho de Pedras");
            // Faixa principal do caminho (x in [8.8, 11.4], z in [7.2, 20.0])
            addBox(*path, "Leito Caminho", stonePathMat,
                   Mat4::translation(10.1f, kGroundY, 13.6f) * Mat4::scale(2.6f, 0.06f, 12.8f));

            // Meio-fio lateral esquerdo e direito
            addBox(*path, "Meio-fio Esq", carvedStoneMat,
                   Mat4::translation(8.72f, kGroundY, 13.6f) * Mat4::scale(0.16f, 0.09f, 12.8f));
            addBox(*path, "Meio-fio Dir", carvedStoneMat,
                   Mat4::translation(11.48f, kGroundY, 13.6f) * Mat4::scale(0.16f, 0.09f, 12.8f));
            scene.objects.push_back(std::move(path));
        }

        // === 3. PISO DO PARQUINHO (área emborrachada com meio-fio de pedra integrada ao caminho) ===
        constexpr float kPadH = 0.055f;
        {
            auto pad = std::make_unique<CompositeObject>("Piso do Parquinho");
            // Base emborrachada (x in [6.9, 13.3], z in [3.0, 7.20]) encostando rente ao caminho em z=7.20
            addBox(*pad, "Piso Emborrachado", playPadMat,
                   Mat4::translation(10.1f, kGroundY, 5.10f) * Mat4::scale(6.4f, kPadH, 4.20f));
            // Meio-fio de pedra contornando a área, com entrada aberta em x in [8.64, 11.56] no lado +Z (sem sobrepor o meio-fio do caminho)
            addBox(*pad, "Borda Fundo", carvedStoneMat,
                   Mat4::translation(10.1f, kGroundY, 2.92f) * Mat4::scale(6.72f, 0.09f, 0.16f));
            addBox(*pad, "Borda Esq", carvedStoneMat,
                   Mat4::translation(6.82f, kGroundY, 5.10f) * Mat4::scale(0.16f, 0.09f, 4.20f));
            addBox(*pad, "Borda Dir", carvedStoneMat,
                   Mat4::translation(13.38f, kGroundY, 5.10f) * Mat4::scale(0.16f, 0.09f, 4.20f));
            addBox(*pad, "Borda Frente Esq", carvedStoneMat,
                   Mat4::translation(7.69f, kGroundY, 7.28f) * Mat4::scale(1.90f, 0.09f, 0.16f));
            addBox(*pad, "Borda Frente Dir", carvedStoneMat,
                   Mat4::translation(12.51f, kGroundY, 7.28f) * Mat4::scale(1.90f, 0.09f, 0.16f));
            scene.objects.push_back(std::move(pad));
        }

        // === 4. PARQUINHO INFANTIL (ponto focal no final do caminho, proporcional ao parque) ===
        {
            auto playground = makePlayground(
                "Parquinho Infantil",
                woodMat, barkMat, metalMat,
                pgOrangeMat, pgYellowMat, pgTealMat, pgBlueMat, pgRedRailMat, pgPurpleMat);
            constexpr float kPgScale = 0.72f;
            playground->applyTransform(
                Mat4::translation(10.60f, kGroundY + kPadH, 4.65f) *
                Mat4::scale(kPgScale, kPgScale, kPgScale));
            scene.objects.push_back(std::move(playground));
        }

        // === 5. BANCO DO PARQUE (ao lado direito do caminho, voltado para o caminho) ===
        {
            auto bench = makeParkBench("Banco do Parque", woodMat, metalMat);
            // Rotação em Y de -90° (-pi/2) para ficar voltado para -X (olhando para o caminho)
            bench->applyTransform(
                Mat4::translation(12.65f, kGroundY, 11.2f) * Mat4::rotationY(-1.5707963f));
            scene.objects.push_back(std::move(bench));
        }

        // === 6. LIVRO E CANECA NO BANCO (detalhe de convivência sob o foco do poste) ===
        {
            auto props = makeBenchProps("Livro e Caneca", bookCoverMat, pageMat, mugMat, coffeeMat);
            props->applyTransform(Mat4::translation(12.60f, kGroundY + 0.545f, 10.72f));
            scene.objects.push_back(std::move(props));
        }

        // === 7. POSTE DE LUZ (logo atrás/ao lado do banco, com PointLight + SpotLight) ===
        {
            // Base do poste em (13.0, 0.35, 9.2); cabeça em (12.25, 4.56, 10.05)
            auto post = makeLampPost("Poste de Luz", metalMat, lampGlassMat, {-0.75f, 4.21f, 0.85f});
            post->applyTransform(Mat4::translation(13.0f, kGroundY, 9.2f));
            scene.objects.push_back(std::move(post));
        }

        // === 8. LIXEIRA DO PARQUE (ao lado do banco, mesma linguagem de ferro e madeira) ===
        {
            auto bin = makeTrashBin("Lixeira do Parque", metalMat, woodMat);
            bin->applyTransform(Mat4::translation(13.30f, kGroundY, 12.95f));
            scene.objects.push_back(std::move(bin));
        }

        // === 9. PLACA DIRECIONAL DO PARQUE (à esquerda do caminho) ===
        {
            auto sign = makeParkSign("Placa do Parque", woodMat, signBoardMat, metalMat);
            sign->applyTransform(Mat4::translation(7.95f, kGroundY, 13.45f) * Mat4::rotationY(0.28f));
            scene.objects.push_back(std::move(sign));
        }

        // === 10. CANTEIROS FLORIDOS (enquadram a transição entre caminho e parquinho) ===
        {
            auto bedL = makeFlowerBed("Canteiro Esquerdo", carvedStoneMat, foliageMat, flowerCoralMat, flowerGoldMat);
            bedL->applyTransform(Mat4::translation(7.10f, kGroundY, 8.65f));
            scene.objects.push_back(std::move(bedL));

            auto bedR = makeFlowerBed("Canteiro Direito", carvedStoneMat, foliageMat, flowerGoldMat, flowerCoralMat);
            bedR->applyTransform(Mat4::translation(14.35f, kGroundY, 6.35f) * Mat4::rotationY(1.1f));
            scene.objects.push_back(std::move(bedR));
        }

        // === 11. CERCA BAIXA DE FUNDO (delimita o horizonte do parque com leveza) ===
        {
            auto fence = makeParkFence("Cerca do Parque", woodMat, metalMat, 16.0f, 8);
            fence->applyTransform(Mat4::translation(10.6f, kGroundY, 2.0f));
            scene.objects.push_back(std::move(fence));
        }

        // === 13. ÁRVORES (Pinheiros + Frondosas + Cisalhamento + Espelho em Plano Arbitrário) ===
        // 13a. Pinheiro Clássico à esquerda do caminho
        {
            auto pine1 = makePineTree("Pinheiro Esquerdo", barkMat, pineMat, 1.05f);
            pine1->applyTransform(Mat4::translation(5.6f, kGroundY, 10.4f));
            scene.objects.push_back(std::move(pine1));
        }

        // 13b. Árvore Frondosa à esquerda (com galhos inclinados via Quatérnio)
        {
            auto leafy1 = makeLeafyTree("Arvore Frondosa", barkMat, foliageMat);
            leafy1->applyTransform(Mat4::translation(6.1f, kGroundY, 15.2f) * Mat4::rotationY(0.45f));
            scene.objects.push_back(std::move(leafy1));
        }

        // 13c. Pinheiro ao Vento — usa CISALHAMENTO (bônus +0.5) integrado organicamente
        {
            auto pineShear = makePineTree("Pinheiro ao Vento (Cisalhamento)", barkMat, pineMat, 0.95f);
            Mat4 shearWind = Mat4::shear(0.16f, 0.0f, 0.0f, 0.0f, 0.0f, 0.06f);
            pineShear->applyTransform(Mat4::translation(15.8f, kGroundY, 13.8f) * shearWind);
            scene.objects.push_back(std::move(pineShear));
        }

        // 13d. Árvore Espelhada — usa ESPELHO EM PLANO ARBITRÁRIO (bônus +0.5)
        {
            auto leafyMirrored = makeLeafyTree("Arvore Espelhada (Plano Arbitrario)", barkMat, foliageMat);
            Mat4 place = Mat4::translation(7.5f, kGroundY, 6.2f) * Mat4::scale(0.92f, 0.92f, 0.92f);
            Mat4 mirror = Mat4::mirrorPlane(Vec3{11.5f, kGroundY, 6.8f}, Vec3{0.96f, 0.0f, 0.28f}.normalized());
            leafyMirrored->applyTransform(mirror * place);
            scene.objects.push_back(std::move(leafyMirrored));
        }

        // 13e. Pinheiro de fundo (enquadra o parquinho à esquerda)
        {
            auto pineBack = makePineTree("Pinheiro Fundo", barkMat, pineMat, 1.15f);
            pineBack->applyTransform(Mat4::translation(4.9f, kGroundY, 4.4f));
            scene.objects.push_back(std::move(pineBack));
        }

        // Estado inicial coerente com fim de tarde
        scene.applyTimeOfDay(17.8f);
        return scene;
    }
};
