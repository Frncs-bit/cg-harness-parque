#include "Camera.h"
#include "Framebuffer.h"
#ifndef HEADLESS_ONLY
#include "GLDisplay.h"
#endif
#include "Renderer.h"
#include "Scene.h"
#include "Texture.h"

#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;

struct CliOptions {
    std::string headlessOut;
    int width = 700;
    int height = 600;
    bool hasEye = false;      Vec3 eye{};
    bool hasAt = false;       Vec3 at{};
    bool hasUp = false;       Vec3 up{};
    bool hasUpPoint = false;  Vec3 upPoint{};
    bool hasD = false;        float d = 1.7f;
    bool hasWindow = false;   float xmin = -1.0f, xmax = 1.0f, ymin = -0.85f, ymax = 0.85f;
    bool hasProj = false;     ProjectionType proj = ProjectionType::Perspective;
    bool hasOblique = false;  float obliqueL = 0.5f, obliqueAlphaDeg = 45.0f;
    bool hasHour = false;     float hour = 17.8f;
};

CliOptions parseArgs(int argc, char** argv) {
    CliOptions o;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--headless" && i + 1 < argc) {
            o.headlessOut = argv[++i];
        } else if (arg == "--res" && i + 2 < argc) {
            o.width = std::max(500, std::atoi(argv[++i]));
            o.height = std::max(500, std::atoi(argv[++i]));
        } else if (arg == "--eye" && i + 3 < argc) {
            o.hasEye = true;
            o.eye = {std::strtof(argv[i + 1], nullptr), std::strtof(argv[i + 2], nullptr), std::strtof(argv[i + 3], nullptr)};
            i += 3;
        } else if (arg == "--at" && i + 3 < argc) {
            o.hasAt = true;
            o.at = {std::strtof(argv[i + 1], nullptr), std::strtof(argv[i + 2], nullptr), std::strtof(argv[i + 3], nullptr)};
            i += 3;
        } else if (arg == "--up" && i + 3 < argc) {
            o.hasUp = true;
            o.up = {std::strtof(argv[i + 1], nullptr), std::strtof(argv[i + 2], nullptr), std::strtof(argv[i + 3], nullptr)};
            i += 3;
        } else if (arg == "--up-point" && i + 3 < argc) {
            o.hasUpPoint = true;
            o.upPoint = {std::strtof(argv[i + 1], nullptr), std::strtof(argv[i + 2], nullptr), std::strtof(argv[i + 3], nullptr)};
            i += 3;
        } else if (arg == "--d" && i + 1 < argc) {
            o.hasD = true;
            o.d = std::strtof(argv[++i], nullptr);
        } else if (arg == "--window" && i + 4 < argc) {
            o.hasWindow = true;
            o.xmin = std::strtof(argv[i + 1], nullptr);
            o.xmax = std::strtof(argv[i + 2], nullptr);
            o.ymin = std::strtof(argv[i + 3], nullptr);
            o.ymax = std::strtof(argv[i + 4], nullptr);
            i += 4;
        } else if (arg == "--proj" && i + 1 < argc) {
            std::string p = argv[++i];
            o.hasProj = true;
            if (p == "ortho" || p == "orthographic") o.proj = ProjectionType::Orthographic;
            else if (p == "oblique" || p == "obliqua") o.proj = ProjectionType::Oblique;
            else o.proj = ProjectionType::Perspective;
        } else if (arg == "--oblique" && i + 2 < argc) {
            o.hasOblique = true;
            o.obliqueL = std::strtof(argv[i + 1], nullptr);
            o.obliqueAlphaDeg = std::strtof(argv[i + 2], nullptr);
            i += 2;
        } else if (arg == "--hour" && i + 1 < argc) {
            o.hasHour = true;
            o.hour = std::strtof(argv[++i], nullptr);
        }
    }
    return o;
}

void applyCliToCamera(const CliOptions& o, Camera& cam) {
    if (o.hasProj) cam.setProjection(o.proj, !o.hasWindow);
    if (o.hasOblique) cam.setObliqueParams(o.obliqueL, o.obliqueAlphaDeg * kDegToRad);
    if (o.hasD) cam.setFocalDistance(o.d);
    if (o.hasWindow) cam.setWindow(o.xmin, o.xmax, o.ymin, o.ymax);
    if (o.hasEye || o.hasAt || o.hasUp || o.hasUpPoint) {
        Vec3 e = o.hasEye ? o.eye : cam.eye();
        Vec3 a = o.hasAt ? o.at : cam.at();
        if (o.hasUpPoint) {
            cam.lookAtUpPoint(e, a, o.upPoint);
        } else {
            Vec3 u = o.hasUp ? o.up : cam.up();
            cam.lookAt(e, a, u);
        }
    }
}

} // namespace

int main(int argc, char** argv) {
    CliOptions cli = parseArgs(argc, argv);

    TextureCache texCache;
    Scene scene = Scene::buildSimpleParkScene(texCache);
    if (cli.hasHour) {
        scene.applyTimeOfDay(cli.hour);
    }

    // Validação obrigatória do 1º octante (x > 0, y > 0, z > 0) para TODOS os objetos
    for (const auto& obj : scene.objects) {
        const AABB& b = obj->worldBounds();
        assert(b.isStrictlyFirstOctant());
        (void)b;
    }

#ifndef HEADLESS_ONLY
    CameraPresets presets{
        {{10.6f, 3.2f, 20.6f}, {11.2f, 1.9f, 10.6f}, {0.0f, 1.0f, 0.0f}}, // Padrão: enquadra caminho, banco, poste e árvores
        {{10.1f, 2.0f, 21.0f}, {10.1f, 2.0f, 10.0f}, {0.0f, 1.0f, 0.0f}}, // 1 ponto de fuga (alinhado ao eixo Z do caminho)
        {{18.2f, 2.2f, 18.8f}, {11.0f, 2.2f, 10.6f}, {0.0f, 1.0f, 0.0f}}, // 2 pontos de fuga (diagonal horizontal)
        {{18.5f, 7.6f, 19.0f}, {11.0f, 1.6f, 10.6f}, {0.0f, 1.0f, 0.0f}}, // 3 pontos de fuga (diagonal + inclinado)
        0.55f,
        0.09f
    };

    Camera camera(
        presets.defaultCam.eye,
        presets.defaultCam.at,
        presets.defaultCam.up,
        1.7f,
        -1.0f, 1.0f,
        -0.85f, 0.85f
    );
#else
    Camera camera(
        {10.6f, 3.2f, 20.6f},
        {11.2f, 1.9f, 10.6f},
        {0.0f, 1.0f, 0.0f},
        1.7f,
        -1.0f, 1.0f,
        -0.85f, 0.85f
    );
#endif
    applyCliToCamera(cli, camera);

    Framebuffer fb(cli.width, cli.height);
    Renderer renderer;

    if (!cli.headlessOut.empty()) {
        renderer.render(scene, camera, fb);
        if (!fb.savePPM(cli.headlessOut)) {
            std::cerr << "Erro ao salvar PPM em " << cli.headlessOut << "\n";
            return 1;
        }
        std::cout << "Render headless salvo em: " << cli.headlessOut
                  << " (" << cli.width << "x" << cli.height << ")\n";
        return 0;
    }

#ifdef HEADLESS_ONLY
    std::cerr << "Executavel compilado em modo headless. Use --headless preview.ppm\n";
    return 1;
#else
    std::cout << "=== Parque Simples (CPU Ray Casting + GLFW + Dear ImGui) ===\n"
              << "  Painel UI  : Eye/At/Up/d/Janela, Projecoes, Luzes, Pick e Transformacoes\n"
              << "  WASD / QE  : mover camera | Setas / ZC : Yaw / Pitch / Roll\n"
              << "  + / -      : Zoom In / Out | 1/2/3 : 1, 2 e 3 Pontos de Fuga\n"
              << "  P / O / B  : Perspectiva / Ortografica / Obliqua | F1-F3 : Luzes\n"
              << "  T / L      : Alternar Hora do Dia / Ligar-Desligar Poste\n"
              << "  Clique Esq : Pick hierarquico | R / ESC : Reset / Sair\n";

    return GLDisplay::runInteractive(scene, camera, renderer, fb, "Parque Simples - Ray Caster", presets);
#endif
}
