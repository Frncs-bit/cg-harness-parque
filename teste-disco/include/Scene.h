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
    Color ambientLight{0.38f, 0.37f, 0.35f};
    PointLight pointLight{{6.2f, 6.4f, 7.2f}, {0.72f, 0.70f, 0.66f}, true};
    SpotLight spotLight{
        {3.88f, 4.28f, 2.78f},
        Vec3{0.62f, -0.76f, -0.18f}.normalized(),
        0.58f,
        5.5f,
        {0.34f, 0.28f, 0.17f},
        true
    };
    DirectionalLight dirLight{
        Vec3{-0.30f, -0.52f, -0.80f}.normalized(),
        {0.34f, 0.35f, 0.38f},
        true
    };
    Color background{0.10f, 0.11f, 0.13f};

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

    static void addPlane(CompositeObject& parent, const std::string& name, const Material& mat,
                         const Mat4& xform) {
        auto p = std::make_unique<FinitePlane>(name, mat);
        p->setTransform(xform);
        parent.addChild(std::move(p));
    }

    // Orientação que leva o eixo +Y local para a direção A -> B (usa Quatérnio)
    static Mat4 alignYBetween(const Vec3& a, const Vec3& b, float& outLen) {
        Vec3 diff = b - a;
        outLen = diff.length();
        Vec3 dir = diff / outLen;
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
        return Mat4::translation(a) * rot;
    }

    static Mat4 cylinderBetween(const Vec3& a, const Vec3& b, float radius) {
        float len = 0.0f;
        Mat4 orient = alignYBetween(a, b, len);
        return orient * Mat4::scale(radius, len, radius);
    }

    static Mat4 barBetween(const Vec3& a, const Vec3& b, float width, float depth) {
        float len = 0.0f;
        Mat4 orient = alignYBetween(a, b, len);
        return orient * Mat4::scale(width, len, depth);
    }

    // 1. Mesa de Discos (baseada em mesa-discos.jpg: metal preto + tampo madeira + grade + berço em V com losangos)
    static std::unique_ptr<CompositeObject> buildRecordTable() {
        auto table = std::make_unique<CompositeObject>("Mesa de Discos");

        Material blackIron {{0.10f, 0.10f, 0.11f}, {0.16f, 0.16f, 0.18f}, {0.42f, 0.42f, 0.46f}, 48.0f, nullptr, 1.0f, true};
        Material darkWood  {{0.24f, 0.15f, 0.10f}, {0.42f, 0.27f, 0.17f}, {0.16f, 0.12f, 0.09f}, 22.0f, nullptr, 1.0f, true};
        Material meshMetal {{0.08f, 0.08f, 0.09f}, {0.13f, 0.13f, 0.15f}, {0.35f, 0.35f, 0.38f}, 40.0f, nullptr, 1.0f, true};

        constexpr float halfW = 1.18f;  // largura total ~2.45
        constexpr float halfD = 0.82f;  // profundidade total ~1.73
        constexpr float H     = 2.62f;  // altura total
        constexpr float legW  = 0.09f;

        // 4 pernas verticais tubulares
        for (float sx : {-halfW, halfW}) {
            for (float sz : {-halfD, halfD}) {
                addBox(*table, "Perna Metalica", blackIron,
                       Mat4::translation(sx, 0.0f, sz) * Mat4::scale(legW, H, legW));
            }
        }

        // Moldura superior de metal preto
        addBox(*table, "Barra Superior Frente", blackIron,
               Mat4::translation(0.0f, H - 0.08f, halfD) * Mat4::scale(halfW * 2.0f, 0.08f, 0.07f));
        addBox(*table, "Barra Superior Tras", blackIron,
               Mat4::translation(0.0f, H - 0.08f, -halfD) * Mat4::scale(halfW * 2.0f, 0.08f, 0.07f));
        addBox(*table, "Barra Superior Esq", blackIron,
               Mat4::translation(-halfW, H - 0.08f, 0.0f) * Mat4::scale(0.07f, 0.08f, halfD * 2.0f));
        addBox(*table, "Barra Superior Dir", blackIron,
               Mat4::translation(halfW, H - 0.08f, 0.0f) * Mat4::scale(0.07f, 0.08f, halfD * 2.0f));

        // Tampo de madeira rústica escura
        addBox(*table, "Tampo de Madeira", darkWood,
               Mat4::translation(0.0f, H - 0.11f, 0.0f) * Mat4::scale(halfW * 2.0f - 0.08f, 0.10f, halfD * 2.0f - 0.08f));

        // Grade aramada superior logo abaixo do tampo (como em mesa-discos.jpg)
        constexpr float rackY = H - 0.34f;
        addBox(*table, "Grade Trava Frente", blackIron,
               Mat4::translation(0.0f, rackY, halfD) * Mat4::scale(halfW * 2.0f, 0.045f, 0.045f));
        addBox(*table, "Grade Trava Tras", blackIron,
               Mat4::translation(0.0f, rackY, -halfD) * Mat4::scale(halfW * 2.0f, 0.045f, 0.045f));
        for (int i = -2; i <= 2; ++i) {
            float gx = i * 0.42f;
            addBox(*table, "Fio Grade Z", blackIron,
                   Mat4::translation(gx, rackY + 0.01f, 0.0f) * Mat4::scale(0.022f, 0.022f, halfD * 2.0f - 0.06f));
        }
        for (float gz : {-0.38f, 0.0f, 0.38f}) {
            addBox(*table, "Fio Grade X", blackIron,
                   Mat4::translation(0.0f, rackY + 0.01f, gz) * Mat4::scale(halfW * 2.0f - 0.06f, 0.022f, 0.022f));
        }

        // Laterais inferiores em losango (diamante) de metal preto
        constexpr float dTopY = 1.46f;
        constexpr float dBotY = 0.32f;
        constexpr float dMidY = 0.89f;
        constexpr float dRadZ = 0.76f;
        for (float sx : {-halfW, halfW}) {
            Vec3 pTop{sx, dTopY, 0.0f};
            Vec3 pBot{sx, dBotY, 0.0f};
            Vec3 pFwd{sx, dMidY, dRadZ};
            Vec3 pBck{sx, dMidY, -dRadZ};
            addBox(*table, "Losango Lateral", blackIron, barBetween(pTop, pFwd, 0.06f, 0.06f));
            addBox(*table, "Losango Lateral", blackIron, barBetween(pFwd, pBot, 0.06f, 0.06f));
            addBox(*table, "Losango Lateral", blackIron, barBetween(pBot, pBck, 0.06f, 0.06f));
            addBox(*table, "Losango Lateral", blackIron, barBetween(pBck, pTop, 0.06f, 0.06f));
        }

        // Berço em V para discos de vinil:
        // Placa frontal inclinada de madeira rústica (mais alta e visível como em mesa-discos.jpg)
        {
            Vec3 baseP{0.0f, 0.38f, 0.10f};
            Vec3 topP{0.0f, 0.92f, 0.70f};
            addBox(*table, "Painel Frontal Berco", darkWood,
                   barBetween(baseP, topP, halfW * 2.0f - 0.08f, 0.06f));
        }

        // Painel traseiro inclinado em grade/barras metálicas
        {
            Vec3 backBot{0.0f, 0.38f, -0.02f};
            Vec3 backTop{0.0f, 0.94f, -0.66f};
            // Moldura esquerda, direita, inferior e superior do painel traseiro
            addBox(*table, "Grade Berco Sup", blackIron,
                   Mat4::translation(0.0f, backTop.y, backTop.z) * Mat4::scale(halfW * 2.0f - 0.08f, 0.045f, 0.045f));
            addBox(*table, "Grade Berco Inf", blackIron,
                   Mat4::translation(0.0f, backBot.y, backBot.z) * Mat4::scale(halfW * 2.0f - 0.08f, 0.05f, 0.05f));
            // Barras horizontais da malha traseira
            for (int i = 1; i <= 5; ++i) {
                float t = static_cast<float>(i) / 6.0f;
                Vec3 p = backBot * (1.0f - t) + backTop * t;
                addBox(*table, "Barra Malha Berco", meshMetal,
                       Mat4::translation(0.0f, p.y, p.z) * Mat4::scale(halfW * 2.0f - 0.12f, 0.022f, 0.022f));
            }
            // Barras transversais da malha traseira
            for (int i = -4; i <= 4; ++i) {
                float gx = i * 0.24f;
                addBox(*table, "Barra Vert Berco", meshMetal,
                       barBetween({gx, backBot.y, backBot.z}, {gx, backTop.y, backTop.z}, 0.020f, 0.020f));
            }
        }

        // Arco divisório central curvo no berço (como em mesa-discos.jpg)
        {
            const Vec3 arc[5] = {
                {0.0f, 0.72f,  0.50f},
                {0.0f, 0.98f,  0.28f},
                {0.0f, 1.08f,  0.00f},
                {0.0f, 0.98f, -0.28f},
                {0.0f, 0.76f, -0.50f}
            };
            for (int i = 0; i < 4; ++i) {
                addCylinder(*table, "Divisoria Curva Berco", blackIron,
                            cylinderBetween(arc[i], arc[i + 1], 0.024f));
            }
        }

        // Discos de vinil armazenados no berço inferior (capas coloridas)
        const Color sleeveColors[6] = {
            {0.82f, 0.22f, 0.16f}, // vermelho vinil
            {0.90f, 0.70f, 0.14f}, // mostarda
            {0.14f, 0.48f, 0.56f}, // azul-petróleo
            {0.90f, 0.86f, 0.76f}, // creme
            {0.20f, 0.28f, 0.58f}, // azul cobalto
            {0.82f, 0.42f, 0.14f}  // laranja retrô
        };
        const float sleeveX[6] = {-0.88f, -0.72f, -0.56f, 0.42f, 0.58f, 0.74f};
        for (int i = 0; i < 6; ++i) {
            Color c = sleeveColors[i];
            Material sleeveMat{{c.r * 0.35f, c.g * 0.35f, c.b * 0.35f}, c, {0.15f, 0.15f, 0.15f}, 18.0f, nullptr, 1.0f, true};
            addBox(*table, "Disco no Berco", sleeveMat,
                   Mat4::translation(sleeveX[i], 0.62f, 0.02f) *
                   Mat4::rotationZ(i < 3 ? 0.08f : -0.07f) *
                   Mat4::rotationX(-0.12f) *
                   Mat4::scale(0.055f, 0.94f, 0.94f));
        }

        return table;
    }

    // 2. Toca-Discos Audio-Technica AT-LP120X (baseado em atlp.jpg)
    static std::unique_ptr<CompositeObject> buildTurntable() {
        auto tt = std::make_unique<CompositeObject>("Toca-Discos AT-LP120X");

        Material plinthMat  {{0.09f, 0.09f, 0.10f}, {0.16f, 0.16f, 0.18f}, {0.32f, 0.32f, 0.36f}, 42.0f, nullptr, 1.0f, true};
        Material rubberMat  {{0.06f, 0.06f, 0.07f}, {0.11f, 0.11f, 0.12f}, {0.15f, 0.15f, 0.16f}, 18.0f, nullptr, 1.0f, true};
        Material chromeMat  {{0.35f, 0.36f, 0.38f}, {0.74f, 0.76f, 0.80f}, {0.95f, 0.96f, 1.00f}, 110.0f, nullptr, 1.0f, true};
        Material vinylMat   {{0.05f, 0.05f, 0.06f}, {0.09f, 0.09f, 0.11f}, {0.72f, 0.74f, 0.78f}, 96.0f, nullptr, 1.0f, true};
        Material grooveMat  {{0.07f, 0.07f, 0.08f}, {0.13f, 0.13f, 0.15f}, {0.65f, 0.67f, 0.72f}, 88.0f, nullptr, 1.0f, true};
        Material labelMat   {{0.35f, 0.12f, 0.06f}, {0.86f, 0.26f, 0.14f}, {0.22f, 0.18f, 0.15f}, 24.0f, nullptr, 1.0f, true};
        Material stylusGreen{{0.06f, 0.32f, 0.16f}, {0.12f, 0.78f, 0.36f}, {0.50f, 0.75f, 0.58f}, 64.0f, nullptr, 1.0f, true};
        Material ledRed     {{0.55f, 0.06f, 0.06f}, {0.95f, 0.14f, 0.12f}, {0.90f, 0.60f, 0.60f}, 64.0f, nullptr, 1.0f, true};
        Material ledBlue    {{0.10f, 0.35f, 0.55f}, {0.28f, 0.72f, 0.98f}, {0.90f, 0.95f, 1.00f}, 80.0f, nullptr, 1.0f, true};

        // 4 pés cilíndricos de borracha
        for (float fx : {-0.72f, 0.72f}) {
            for (float fz : {-0.52f, 0.52f}) {
                addCylinder(*tt, "Pe Borracha", rubberMat,
                            Mat4::translation(fx, 0.0f, fz) * Mat4::scale(0.11f, 0.07f, 0.11f));
            }
        }

        // Chassi / plinto principal preto fosco
        constexpr float plinthY = 0.07f;
        constexpr float plinthH = 0.18f;
        constexpr float topY    = plinthY + plinthH; // 0.25
        addBox(*tt, "Chassi Toca-Discos", plinthMat,
               Mat4::translation(0.0f, plinthY, 0.0f) * Mat4::scale(1.88f, plinthH, 1.42f));

        // 2 dobradiças traseiras da tampa
        for (float hx : {-0.58f, 0.58f}) {
            addBox(*tt, "Dobradica Tampa", rubberMat,
                   Mat4::translation(hx, topY, -0.66f) * Mat4::scale(0.14f, 0.08f, 0.07f));
        }

        // Prato giratório (Platter) deslocado levemente para a esquerda como no AT-LP120X
        constexpr float px = -0.18f;
        constexpr float pz = -0.02f;
        // Base metálica cromada com borda estroboscópica
        addCylinder(*tt, "Prato Metalico", chromeMat,
                    Mat4::translation(px, topY, pz) * Mat4::scale(0.62f, 0.055f, 0.62f));
        // Disco de vinil preto brilhante
        addCylinder(*tt, "Disco de Vinil", vinylMat,
                    Mat4::translation(px, topY + 0.055f, pz) * Mat4::scale(0.59f, 0.022f, 0.59f));
        // Faixa sutil de sulcos
        addCylinder(*tt, "Sulcos do Vinil", grooveMat,
                    Mat4::translation(px, topY + 0.077f, pz) * Mat4::scale(0.44f, 0.004f, 0.44f));
        // Selo central do disco
        addCylinder(*tt, "Selo Central Vinil", labelMat,
                    Mat4::translation(px, topY + 0.081f, pz) * Mat4::scale(0.20f, 0.006f, 0.20f));
        // Pino central (Spindle): cilindro + ponta cônica cromada
        addCylinder(*tt, "Spindle Base", chromeMat,
                    Mat4::translation(px, topY + 0.087f, pz) * Mat4::scale(0.018f, 0.055f, 0.018f));
        addCone(*tt, "Spindle Ponta", chromeMat,
                Mat4::translation(px, topY + 0.142f, pz) * Mat4::scale(0.018f, 0.032f, 0.018f));

        // Adaptador de 45 RPM no canto traseiro esquerdo
        addCylinder(*tt, "Adaptador 45RPM", rubberMat,
                    Mat4::translation(-0.74f, topY, -0.52f) * Mat4::scale(0.075f, 0.022f, 0.075f));

        // Conjunto do Braço (Tonearm) no canto traseiro direito
        constexpr float tx = 0.62f;
        constexpr float tz = -0.36f;
        addCylinder(*tt, "Base Tonearm", rubberMat,
                    Mat4::translation(tx, topY, tz) * Mat4::scale(0.19f, 0.05f, 0.19f));
        addCylinder(*tt, "Anel Anti-Skate", chromeMat,
                    Mat4::translation(tx, topY + 0.05f, tz) * Mat4::scale(0.14f, 0.045f, 0.14f));
        addBox(*tt, "Torre Gimbal", plinthMat,
               Mat4::translation(tx, topY + 0.095f, tz) * Mat4::scale(0.11f, 0.11f, 0.11f));
        // Esfera de articulação do gimbal
        addSphere(*tt, "Pivo Gimbal", chromeMat,
                  Mat4::translation(tx, topY + 0.17f, tz) * Mat4::scale(0.045f, 0.045f, 0.045f));
        // Contrapeso cilíndrico atrás do pivô
        addCylinder(*tt, "Contrapeso", rubberMat,
                    cylinderBetween({tx + 0.02f, topY + 0.17f, tz - 0.06f},
                                    {tx + 0.05f, topY + 0.175f, tz - 0.21f}, 0.048f));
        // Braço em S (tubo cromado em dois trechos suaves indo até o vinil)
        Vec3 armStart{tx, topY + 0.17f, tz};
        Vec3 armMid{tx - 0.02f, topY + 0.155f, 0.08f};
        Vec3 armTip{0.34f, topY + 0.118f, 0.28f};
        addCylinder(*tt, "Braco Tonearm 1", chromeMat, cylinderBetween(armStart, armMid, 0.017f));
        addCylinder(*tt, "Braco Tonearm 2", chromeMat, cylinderBetween(armMid, armTip, 0.016f));
        // Headshell preto + cápsula/agulha verde-esmeralda (marca registrada do AT-LP120X)
        addBox(*tt, "Headshell", plinthMat,
               Mat4::translation(0.30f, topY + 0.095f, 0.31f) *
               Mat4::rotationY(0.68f) *
               Mat4::scale(0.065f, 0.032f, 0.13f));
        addBox(*tt, "Capsula Verde AT", stylusGreen,
               Mat4::translation(0.27f, topY + 0.075f, 0.33f) *
               Mat4::rotationY(0.68f) *
               Mat4::scale(0.046f, 0.028f, 0.065f));

        // Controles frontais esquerdos: botão START/STOP, knob Power, botões 33/45, luz alvo
        addBox(*tt, "Botao StartStop", rubberMat,
               Mat4::translation(-0.76f, topY, 0.54f) * Mat4::scale(0.18f, 0.026f, 0.12f));
        addCylinder(*tt, "Knob Power", rubberMat,
                    Mat4::translation(-0.76f, topY, 0.34f) * Mat4::scale(0.065f, 0.09f, 0.065f));
        addCylinder(*tt, "Anel Power Vermelho", ledRed,
                    Mat4::translation(-0.76f, topY + 0.072f, 0.34f) * Mat4::scale(0.068f, 0.012f, 0.068f));
        addBox(*tt, "Botao 33/45", chromeMat,
               Mat4::translation(-0.52f, topY, 0.57f) * Mat4::scale(0.16f, 0.018f, 0.055f));
        addCylinder(*tt, "Luz Alvo Estrobo", rubberMat,
                    Mat4::translation(0.06f, topY, 0.54f) * Mat4::scale(0.030f, 0.10f, 0.030f));
        addSphere(*tt, "LED Luz Alvo", ledBlue,
                  Mat4::translation(0.06f, topY + 0.10f, 0.54f) * Mat4::scale(0.022f, 0.022f, 0.022f));

        // Controles frontais direitos: slider de pitch/tempo e botão Quartz
        addBox(*tt, "Trilho Pitch", rubberMat,
               Mat4::translation(0.76f, topY, 0.32f) * Mat4::scale(0.09f, 0.016f, 0.44f));
        addBox(*tt, "Fader Pitch", chromeMat,
               Mat4::translation(0.76f, topY + 0.016f, 0.30f) * Mat4::scale(0.11f, 0.042f, 0.06f));
        addCylinder(*tt, "Botao Quartz", chromeMat,
                    Mat4::translation(0.58f, topY, 0.50f) * Mat4::scale(0.035f, 0.020f, 0.035f));

        return tt;
    }

    // 3. Capa de Álbum Pregada na Parede (moldura fina + arte frontal sem repetição + tachinhas)
    static std::unique_ptr<CompositeObject> buildWallAlbumCover(const std::string& name,
                                                                std::shared_ptr<Texture> coverTex,
                                                                float size) {
        auto album = std::make_unique<CompositeObject>(name);

        Material cardboard{{0.14f, 0.13f, 0.12f}, {0.22f, 0.21f, 0.20f}, {0.08f, 0.08f, 0.08f}, 12.0f, nullptr, 1.0f, true};
        Material coverMat {{0.35f, 0.35f, 0.35f}, {0.98f, 0.98f, 0.98f}, {0.14f, 0.14f, 0.14f}, 24.0f, coverTex, 1.0f, false};
        Material pinBrass {{0.35f, 0.26f, 0.10f}, {0.82f, 0.64f, 0.24f}, {0.85f, 0.78f, 0.50f}, 72.0f, nullptr, 1.0f, true};

        // Espessura da capa de papelão (local: centro em X=0, Y=0, Z de 0 a 0.045)
        addBox(*album, name + " Base", cardboard,
               Mat4::translation(0.0f, -size * 0.5f, 0.022f) *
               Mat4::scale(size + 0.03f, size + 0.03f, 0.044f));

        // Face frontal com a arte da capa (rotationX(-pi/2) mantém o topo da imagem para +Y!)
        addPlane(*album, name + " Arte", coverMat,
                 Mat4::translation(0.0f, 0.0f, 0.048f) *
                 Mat4::rotationX(-1.5707963f) *
                 Mat4::scale(size, 1.0f, size));

        // 2 tachinhas douradas prendendo a capa na parede
        float pinOff = size * 0.44f;
        for (float px : {-pinOff, pinOff}) {
            addSphere(*album, name + " Tachinha", pinBrass,
                      Mat4::translation(px, pinOff, 0.058f) * Mat4::scale(0.026f, 0.026f, 0.026f));
        }

        return album;
    }

    // 4. Luminária de Pé Vintage (ilumina o cantinho do vinil com cúpula cônica e lâmpada esférica)
    static std::unique_ptr<CompositeObject> buildFloorLamp() {
        auto lamp = std::make_unique<CompositeObject>("Luminaria de Pe");

        Material brassMat {{0.32f, 0.24f, 0.10f}, {0.74f, 0.56f, 0.22f}, {0.88f, 0.78f, 0.48f}, 84.0f, nullptr, 1.0f, true};
        Material darkBase {{0.08f, 0.08f, 0.09f}, {0.14f, 0.14f, 0.16f}, {0.35f, 0.35f, 0.38f}, 42.0f, nullptr, 1.0f, true};
        Material shadeMat {{0.38f, 0.30f, 0.18f}, {0.82f, 0.68f, 0.44f}, {0.18f, 0.16f, 0.12f}, 18.0f, nullptr, 1.0f, true};
        Material bulbMat  {{0.95f, 0.88f, 0.62f}, {1.00f, 0.94f, 0.74f}, {0.90f, 0.90f, 0.80f}, 32.0f, nullptr, 1.0f, true};

        // Base circular pesada
        addCylinder(*lamp, "Base Luminaria", darkBase, Mat4::scale(0.42f, 0.08f, 0.42f));
        // Haste vertical dourada
        addCylinder(*lamp, "Haste Vertical", brassMat,
                    Mat4::translation(0.0f, 0.08f, 0.0f) * Mat4::scale(0.038f, 4.15f, 0.038f));
        // Braço superior inclinado em direção à mesa
        addCylinder(*lamp, "Braco Luminaria", brassMat,
                    cylinderBetween({0.0f, 4.20f, 0.0f}, {0.58f, 4.55f, 0.32f}, 0.030f));
        // Cúpula cônica inclinada
        Mat4 shadeX = Mat4::translation(0.66f, 4.20f, 0.38f) *
                      Mat4::rotationZ(-0.42f) *
                      Mat4::rotationX(0.22f);
        addCone(*lamp, "Cupula Conica", shadeMat, shadeX * Mat4::scale(0.46f, 0.56f, 0.46f));
        // Lâmpada esférica quente sob a cúpula
        addSphere(*lamp, "Lampada", bulbMat,
                  Mat4::translation(0.68f, 4.24f, 0.40f) * Mat4::scale(0.11f, 0.11f, 0.11f));

        return lamp;
    }

    // 5. Caixa de Som Vintage (complementa o cantinho do vinil à direita da mesa)
    static std::unique_ptr<CompositeObject> buildSpeaker() {
        auto spk = std::make_unique<CompositeObject>("Caixa de Som Vintage");

        Material walnutMat{{0.24f, 0.14f, 0.09f}, {0.46f, 0.28f, 0.16f}, {0.18f, 0.13f, 0.09f}, 24.0f, nullptr, 1.0f, true};
        Material baffleMat{{0.08f, 0.08f, 0.09f}, {0.14f, 0.14f, 0.16f}, {0.16f, 0.16f, 0.18f}, 20.0f, nullptr, 1.0f, true};
        Material coneMat  {{0.14f, 0.13f, 0.12f}, {0.26f, 0.24f, 0.22f}, {0.22f, 0.22f, 0.24f}, 28.0f, nullptr, 1.0f, true};
        Material chromeMat{{0.35f, 0.36f, 0.38f}, {0.72f, 0.74f, 0.78f}, {0.92f, 0.92f, 0.96f}, 96.0f, nullptr, 1.0f, true};
        Material ironMat  {{0.09f, 0.09f, 0.10f}, {0.15f, 0.15f, 0.17f}, {0.38f, 0.38f, 0.42f}, 44.0f, nullptr, 1.0f, true};

        // Pedestal baixo com pernas levemente cisalhadas (integração orgânica de cisalhamento!)
        addBox(*spk, "Perna Caixa Esq", ironMat,
               Mat4::translation(-0.36f, 0.0f, 0.0f) *
               Mat4::shear(0.14f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f) *
               Mat4::scale(0.06f, 0.48f, 0.56f));
        addBox(*spk, "Perna Caixa Dir", ironMat,
               Mat4::translation(0.36f, 0.0f, 0.0f) *
               Mat4::shear(-0.14f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f) *
               Mat4::scale(0.06f, 0.48f, 0.56f));

        // Gabinete de madeira
        addBox(*spk, "Gabinete Madeira", walnutMat,
               Mat4::translation(0.0f, 0.48f, 0.0f) * Mat4::scale(0.92f, 1.38f, 0.72f));
        // Painel frontal acústico preto
        addBox(*spk, "Baffle Frontal", baffleMat,
               Mat4::translation(0.0f, 0.54f, 0.355f) * Mat4::scale(0.80f, 1.26f, 0.03f));

        // Woofer inferior (aro cromado + cone + calota esférica)
        Mat4 faceFwd = Mat4::rotationX(1.5707963f);
        addCylinder(*spk, "Aro Woofer", chromeMat,
                    Mat4::translation(0.0f, 0.92f, 0.365f) * faceFwd * Mat4::scale(0.28f, 0.025f, 0.28f));
        addCylinder(*spk, "Membrana Woofer", coneMat,
                    Mat4::translation(0.0f, 0.92f, 0.372f) * faceFwd * Mat4::scale(0.24f, 0.022f, 0.24f));
        addSphere(*spk, "Calota Woofer", baffleMat,
                  Mat4::translation(0.0f, 0.92f, 0.388f) * Mat4::scale(0.085f, 0.085f, 0.045f));

        // Tweeter superior
        addCylinder(*spk, "Aro Tweeter", chromeMat,
                    Mat4::translation(0.0f, 1.46f, 0.365f) * faceFwd * Mat4::scale(0.14f, 0.022f, 0.14f));
        addSphere(*spk, "Domo Tweeter", chromeMat,
                  Mat4::translation(0.0f, 1.46f, 0.382f) * Mat4::scale(0.075f, 0.075f, 0.038f));

        return spk;
    }

public:
    static Scene buildRecordScene(TextureCache& texCache,
                                  const std::string& cacarolaPath = "assets/cacarola.jpg",
                                  const std::string& floorTexPath = "assets/piso.png") {
        Scene s;

        auto floorTex    = texCache.load(floorTexPath);
        auto cacarolaTex = texCache.load(cacarolaPath);
        if (!cacarolaTex) {
            cacarolaTex = texCache.load("cacarola.jpg");
        }
        auto wallTex     = Texture::makeWallPlaster(256);
        auto prismTex    = Texture::makePrismCover(256);
        auto retroSunTex = Texture::makeRetroSunCover(256);
        auto jazzTex     = Texture::makeJazzBlueCover(256);
        auto synthTex    = Texture::makeSynthWaveCover(256);

        // 1. Piso de madeira (estritamente no 1º octante: y = 0.2, x in [1, 11], z in [1, 10])
        Material floorMat{{0.32f, 0.32f, 0.32f}, {0.88f, 0.88f, 0.88f}, {0.14f, 0.14f, 0.14f}, 24.0f, floorTex, 3.0f, true};
        auto floor = std::make_unique<FinitePlane>("Piso de Madeira", floorMat);
        floor->setTransform(Mat4::translation(6.0f, 0.2f, 5.5f) * Mat4::scale(10.0f, 1.0f, 9.0f));
        s.objects.push_back(std::move(floor));

        // 2. Parede principal ao fundo (z = 1.0, x in [1, 11], y in [0.2, 7.2])
        Material wallMat{{0.36f, 0.35f, 0.33f}, {0.92f, 0.90f, 0.86f}, {0.06f, 0.06f, 0.06f}, 12.0f, wallTex, 2.5f, true};
        auto wall = std::make_unique<FinitePlane>("Parede Principal", wallMat);
        wall->setTransform(
            Mat4::translation(6.0f, 3.7f, 1.0f) *
            Mat4::rotationX(-1.5707963f) *
            Mat4::scale(10.0f, 1.0f, 7.0f)
        );
        s.objects.push_back(std::move(wall));

        // Rodapé de madeira escura na base da parede
        Material baseboardMat{{0.18f, 0.11f, 0.07f}, {0.32f, 0.20f, 0.12f}, {0.12f, 0.09f, 0.06f}, 18.0f, nullptr, 1.0f, true};
        auto baseboard = std::make_unique<BoxMesh>("Rodape de Madeira", baseboardMat);
        baseboard->setTransform(Mat4::translation(6.0f, 0.2f, 1.05f) * Mat4::scale(9.96f, 0.24f, 0.08f));
        s.objects.push_back(std::move(baseboard));

        // 3. Mesa de Discos (baseada em mesa-discos.jpg) posicionada em (6.0, 0.2, 2.35)
        auto table = buildRecordTable();
        table->setTransform(Mat4::translation(6.0f, 0.2f, 2.35f));
        s.objects.push_back(std::move(table));

        // 4. Toca-Discos Audio-Technica AT-LP120X apoiado sobre o tampo da mesa (y = 0.2 + 2.61 = 2.81)
        auto turntable = buildTurntable();
        turntable->setTransform(Mat4::translation(6.0f, 2.81f, 2.38f));
        s.objects.push_back(std::move(turntable));

        // 5. Capas de Álbuns Pregadas na Parede (galeria simétrica com Caçarola em destaque no centro!)
        auto coverCacarola = buildWallAlbumCover("Capa Cacarola - O Incopiavel", cacarolaTex, 1.38f);
        coverCacarola->setTransform(Mat4::translation(6.00f, 4.92f, 1.005f));
        s.objects.push_back(std::move(coverCacarola));

        auto coverPrism = buildWallAlbumCover("Capa Prisma Rock", prismTex, 1.16f);
        coverPrism->setTransform(Mat4::translation(4.12f, 5.20f, 1.005f) * Mat4::rotationZ(0.03f));
        s.objects.push_back(std::move(coverPrism));

        auto coverRetroSun = buildWallAlbumCover("Capa Sol Retro 70s", retroSunTex, 1.16f);
        coverRetroSun->setTransform(Mat4::translation(7.88f, 5.20f, 1.005f) * Mat4::rotationZ(-0.025f));
        s.objects.push_back(std::move(coverRetroSun));

        auto coverJazz = buildWallAlbumCover("Capa Jazz Blue Note", jazzTex, 1.16f);
        coverJazz->setTransform(Mat4::translation(4.12f, 3.72f, 1.005f) * Mat4::rotationZ(-0.02f));
        s.objects.push_back(std::move(coverJazz));

        auto coverSynth = buildWallAlbumCover("Capa Synthwave 80s", synthTex, 1.16f);
        coverSynth->setTransform(Mat4::translation(7.88f, 3.72f, 1.005f) * Mat4::rotationZ(0.025f));
        s.objects.push_back(std::move(coverSynth));

        // 6. Luminária de Pé Vintage à esquerda da mesa
        auto lamp = buildFloorLamp();
        lamp->setTransform(Mat4::translation(2.15f, 0.2f, 2.35f));
        s.objects.push_back(std::move(lamp));

        // 7. Caixa de Som Vintage à direita da mesa (com pernas cisalhadas via Mat4::shear)
        Mat4 speakerXform = Mat4::translation(8.55f, 0.2f, 2.40f) * Mat4::rotationY(-0.28f);
        auto speaker = buildSpeaker();
        speaker->setTransform(speakerXform);
        s.objects.push_back(std::move(speaker));

        // 8. Caixa de Som Espelhada à esquerda (Espelho em plano arbitrário via Mat4::mirrorPlane — Bônus +0.5)
        auto speakerMirrored = buildSpeaker();
        Mat4 mirror = Mat4::mirrorPlane(Vec3{6.0f, 0.0f, 0.0f}, Vec3{1.0f, 0.0f, 0.06f});
        speakerMirrored->setTransform(mirror * speakerXform);
        s.objects.push_back(std::move(speakerMirrored));

        return s;
    }
};
