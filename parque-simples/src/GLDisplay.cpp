#include "GLDisplay.h"

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl2.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <iomanip>
#include <iostream>

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kDegToRad = kPi / 180.0f;
constexpr float kRadToDeg = 180.0f / kPi;
constexpr int kPanelWidth = 370;

void glfwErrorCallback(int code, const char* desc) {
    std::cerr << "[GLFW Error " << code << "] " << desc << "\n";
}

// Estilo visual padronizado do Harness CG (Dear ImGui)
void applyStandardStyle() {
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.ScrollbarRounding = 4.0f;
    style.WindowPadding = ImVec2(10.0f, 10.0f);
    style.FramePadding = ImVec2(6.0f, 4.0f);
    style.ItemSpacing = ImVec2(8.0f, 6.0f);
    style.WindowBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;

    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg]         = ImVec4(0.10f, 0.11f, 0.13f, 1.00f);
    c[ImGuiCol_TitleBg]          = ImVec4(0.08f, 0.09f, 0.11f, 1.00f);
    c[ImGuiCol_TitleBgActive]    = ImVec4(0.12f, 0.16f, 0.22f, 1.00f);
    c[ImGuiCol_FrameBg]          = ImVec4(0.16f, 0.18f, 0.22f, 1.00f);
    c[ImGuiCol_FrameBgHovered]   = ImVec4(0.22f, 0.26f, 0.32f, 1.00f);
    c[ImGuiCol_FrameBgActive]    = ImVec4(0.26f, 0.32f, 0.40f, 1.00f);
    c[ImGuiCol_Header]           = ImVec4(0.18f, 0.24f, 0.33f, 0.90f);
    c[ImGuiCol_HeaderHovered]    = ImVec4(0.24f, 0.34f, 0.48f, 1.00f);
    c[ImGuiCol_HeaderActive]     = ImVec4(0.28f, 0.40f, 0.56f, 1.00f);
    c[ImGuiCol_Button]           = ImVec4(0.20f, 0.30f, 0.44f, 1.00f);
    c[ImGuiCol_ButtonHovered]    = ImVec4(0.26f, 0.40f, 0.58f, 1.00f);
    c[ImGuiCol_ButtonActive]     = ImVec4(0.16f, 0.25f, 0.38f, 1.00f);
    c[ImGuiCol_CheckMark]        = ImVec4(0.45f, 0.78f, 1.00f, 1.00f);
    c[ImGuiCol_SliderGrab]       = ImVec4(0.35f, 0.62f, 0.90f, 1.00f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.45f, 0.74f, 1.00f, 1.00f);
    c[ImGuiCol_Border]           = ImVec4(0.22f, 0.25f, 0.30f, 1.00f);
    c[ImGuiCol_Separator]        = ImVec4(0.24f, 0.27f, 0.32f, 1.00f);
}

struct UIState {
    // Campos editáveis de câmera
    float eye[3] = {0.0f, 0.0f, 0.0f};
    float at[3] = {0.0f, 0.0f, 0.0f};
    float up[3] = {0.0f, 1.0f, 0.0f};
    bool upIsPoint = false;
    float focalD = 1.6f;
    float win[4] = {-1.0f, 1.0f, -1.0f, 1.0f}; // xmin, xmax, ymin, ymax
    float obliqueL = 0.5f;
    float obliqueAlphaDeg = 45.0f;
    char savePath[128] = "render.ppm";
    std::string statusMsg;

    // Pick
    const Object* selectedRoot = nullptr;
    std::string selectedRootName;
    std::string selectedPartName;
    Vec3 lastPickPoint{0.0f, 0.0f, 0.0f};
    bool hasPickPoint = false;

    // Transformações ao vivo no objeto selecionado
    float trans[3] = {0.5f, 0.0f, 0.0f};
    float scale[3] = {1.15f, 1.15f, 1.15f};
    float rotXYZDeg[3] = {0.0f, 30.0f, 0.0f};
    float arbAxis[3] = {1.0f, 1.0f, 0.0f};
    float arbAngleDeg = 30.0f;
    float shear[6] = {0.20f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    float mirrorP0[3] = {6.0f, 0.0f, 0.0f};
    float mirrorN[3] = {1.0f, 0.0f, 0.0f};

    void syncFromCamera(const Camera& cam) {
        eye[0] = cam.eye().x; eye[1] = cam.eye().y; eye[2] = cam.eye().z;
        at[0] = cam.at().x;   at[1] = cam.at().y;   at[2] = cam.at().z;
        if (upIsPoint) {
            up[0] = cam.eye().x + cam.up().x;
            up[1] = cam.eye().y + cam.up().y;
            up[2] = cam.eye().z + cam.up().z;
        } else {
            up[0] = cam.up().x; up[1] = cam.up().y; up[2] = cam.up().z;
        }
        focalD = cam.focalDistance();
        win[0] = cam.xmin(); win[1] = cam.xmax();
        win[2] = cam.ymin(); win[3] = cam.ymax();
        obliqueL = cam.obliqueL();
        obliqueAlphaDeg = cam.obliqueAlpha() * kRadToDeg;
    }
};

void applyPreset(Camera& cam, const CameraPreset& p, float defaultD,
                 float xmin, float xmax, float ymin, float ymax) {
    cam.setProjection(ProjectionType::Perspective, false);
    cam.setFocalDistance(defaultD);
    cam.setWindow(xmin, xmax, ymin, ymax);
    cam.lookAt(p.eye, p.at, p.up);
}

bool handleKeyboardShortcuts(Camera& cam, Scene& scene, UIState& ui,
                             const CameraPresets& presets,
                             float initD, float initXmin, float initXmax,
                             float initYmin, float initYmax,
                             GLFWwindow* window) {
    if (ImGui::GetIO().WantCaptureKeyboard) return false;

    bool changed = false;
    const float kMove = presets.moveStep;
    const float kRot = presets.rotStep;

    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        return false;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_W)) { cam.moveForward(kMove); changed = true; }
    if (ImGui::IsKeyPressed(ImGuiKey_S)) { cam.moveForward(-kMove); changed = true; }
    if (ImGui::IsKeyPressed(ImGuiKey_A)) { cam.moveRight(-kMove); changed = true; }
    if (ImGui::IsKeyPressed(ImGuiKey_D)) { cam.moveRight(kMove); changed = true; }
    if (ImGui::IsKeyPressed(ImGuiKey_Q)) { cam.moveUp(-kMove); changed = true; }
    if (ImGui::IsKeyPressed(ImGuiKey_E)) { cam.moveUp(kMove); changed = true; }

    if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow))  { cam.yaw(kRot); changed = true; }
    if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) { cam.yaw(-kRot); changed = true; }
    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow))    { cam.pitch(kRot); changed = true; }
    if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))  { cam.pitch(-kRot); changed = true; }
    if (ImGui::IsKeyPressed(ImGuiKey_Z))          { cam.roll(kRot); changed = true; }
    if (ImGui::IsKeyPressed(ImGuiKey_C))          { cam.roll(-kRot); changed = true; }

    if (ImGui::IsKeyPressed(ImGuiKey_Equal) || ImGui::IsKeyPressed(ImGuiKey_KeypadAdd)) {
        cam.zoomIn(1.2f);
        changed = true;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Minus) || ImGui::IsKeyPressed(ImGuiKey_KeypadSubtract)) {
        cam.zoomOut(1.2f);
        changed = true;
    }

    if (ImGui::IsKeyPressed(ImGuiKey_1, false)) {
        applyPreset(cam, presets.vp1, initD, initXmin, initXmax, initYmin, initYmax);
        std::cout << "[Preset] 1 Ponto de Fuga\n";
        changed = true;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_2, false)) {
        applyPreset(cam, presets.vp2, initD, initXmin, initXmax, initYmin, initYmax);
        std::cout << "[Preset] 2 Pontos de Fuga\n";
        changed = true;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_3, false)) {
        applyPreset(cam, presets.vp3, initD, initXmin, initXmax, initYmin, initYmax);
        std::cout << "[Preset] 3 Pontos de Fuga\n";
        changed = true;
    }

    if (ImGui::IsKeyPressed(ImGuiKey_P, false)) {
        cam.setProjection(ProjectionType::Perspective);
        std::cout << "[Projecao] Perspectiva\n";
        changed = true;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_O, false)) {
        cam.setProjection(ProjectionType::Orthographic);
        std::cout << "[Projecao] Ortografica\n";
        changed = true;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_B, false)) {
        cam.setProjection(ProjectionType::Oblique);
        std::cout << "[Projecao] Obliqua\n";
        changed = true;
    }

    if (ImGui::IsKeyPressed(ImGuiKey_F1, false)) {
        scene.pointLight.enabled = !scene.pointLight.enabled;
        std::cout << "[Luz Pontual] " << (scene.pointLight.enabled ? "ON" : "OFF") << "\n";
        changed = true;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_F2, false)) {
        scene.spotLight.enabled = !scene.spotLight.enabled;
        std::cout << "[Luz Spot] " << (scene.spotLight.enabled ? "ON" : "OFF") << "\n";
        changed = true;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_F3, false)) {
        scene.dirLight.enabled = !scene.dirLight.enabled;
        std::cout << "[Luz Direcional] " << (scene.dirLight.enabled ? "ON" : "OFF") << "\n";
        changed = true;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_L, false)) {
        bool nextOn = !scene.lampActive();
        scene.pointLight.enabled = nextOn;
        scene.spotLight.enabled = nextOn;
        ui.statusMsg = nextOn ? "Poste ligado." : "Poste desligado.";
        changed = true;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_T, false)) {
        float nextHour = (scene.timeOfDay < 14.0f) ? 17.8f
                       : (scene.timeOfDay < 19.5f) ? 21.0f
                                                   : 10.0f;
        scene.applyTimeOfDay(nextHour);
        ui.statusMsg = (nextHour < 14.0f) ? "Atmosfera: Manha"
                     : (nextHour < 19.5f) ? "Atmosfera: Entardecer"
                                          : "Atmosfera: Noite";
        changed = true;
    }

    if (ImGui::IsKeyPressed(ImGuiKey_R, false)) {
        applyPreset(cam, presets.defaultCam, initD, initXmin, initXmax, initYmin, initYmax);
        ui.selectedRoot = nullptr;
        ui.hasPickPoint = false;
        std::cout << "[Reset] Camera restaurada\n";
        changed = true;
    }

    if (changed) {
        ui.syncFromCamera(cam);
    }
    return changed;
}

} // namespace

void GLTexture2D::allocateOrResize(int w, int h) {
    if (id_ == 0) {
        glGenTextures(1, &id_);
        glBindTexture(GL_TEXTURE_2D, id_);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    if (w != width_ || h != height_) {
        width_ = w;
        height_ = h;
        glBindTexture(GL_TEXTURE_2D, id_);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    }
}

void GLTexture2D::upload(const uint8_t* rgbData) const {
    if (id_ == 0 || !rgbData) return;
    glBindTexture(GL_TEXTURE_2D, id_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width_, height_, GL_RGB, GL_UNSIGNED_BYTE, rgbData);
}

void GLTexture2D::reset() {
    if (id_ != 0) {
        glDeleteTextures(1, &id_);
        id_ = 0;
        width_ = 0;
        height_ = 0;
    }
}

int GLDisplay::runInteractive(Scene& scene,
                              Camera& camera,
                              const Renderer& renderer,
                              Framebuffer& fb,
                              const std::string& title,
                              const CameraPresets& presets) {
    glfwSetErrorCallback(glfwErrorCallback);
    if (!glfwInit()) {
        std::cerr << "[GLDisplay] Falha ao inicializar GLFW.\n";
        return 1;
    }

    const int initWinW = fb.width() + kPanelWidth + 24;
    const int initWinH = std::max(fb.height() + 48, 720);

    GLFWwindow* window = glfwCreateWindow(initWinW, initWinH, title.c_str(), nullptr, nullptr);
    if (!window) {
        std::cerr << "[GLDisplay] Falha ao criar janela GLFW.\n";
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    applyStandardStyle();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL2_Init();

    const float initD = camera.focalDistance();
    const float initXmin = camera.xmin();
    const float initXmax = camera.xmax();
    const float initYmin = camera.ymin();
    const float initYmax = camera.ymax();

    UIState ui;
    ui.syncFromCamera(camera);

    bool needsRerender = true;
    long long lastRenderMs = 0;

    {
        GLTexture2D fbTex;
        fbTex.allocateOrResize(fb.width(), fb.height());

        while (!glfwWindowShouldClose(window)) {
            glfwWaitEventsTimeout(0.05);

            if (needsRerender) {
                auto t0 = std::chrono::steady_clock::now();
                renderer.render(scene, camera, fb, ui.selectedRoot);
                auto t1 = std::chrono::steady_clock::now();
                lastRenderMs = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
                fbTex.upload(fb.data());
                needsRerender = false;
                std::string winTitle = title + " | " + std::to_string(lastRenderMs) + " ms";
                glfwSetWindowTitle(window, winTitle.c_str());
            }

            ImGui_ImplOpenGL2_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            if (handleKeyboardShortcuts(camera, scene, ui, presets,
                                        initD, initXmin, initXmax, initYmin, initYmax, window)) {
                needsRerender = true;
            }

            int dispW = 0, dispH = 0;
            glfwGetWindowSize(window, &dispW, &dispH);

            // --- Painel Esquerdo: Painel de Controle ---
            ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(static_cast<float>(kPanelWidth), static_cast<float>(dispH)), ImGuiCond_Always);
            ImGui::Begin("Painel de Controle", nullptr,
                         ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

            ImGui::Text("Resolucao: %dx%d | Render: %lld ms", fb.width(), fb.height(), lastRenderMs);
            if (!ui.statusMsg.empty()) {
                ImGui::TextColored(ImVec4(0.45f, 0.90f, 0.55f, 1.0f), "%s", ui.statusMsg.c_str());
            }

            // 1. Câmera
            if (ImGui::CollapsingHeader("1. Camera (Eye / At / Up / d / Janela)", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::InputFloat3("Eye", ui.eye, "%.2f");
                ImGui::InputFloat3("At", ui.at, "%.2f");
                ImGui::InputFloat3(ui.upIsPoint ? "Up Point" : "Up Vector", ui.up, "%.2f");
                if (ImGui::Checkbox("Tratar Up como Ponto (UpPoint - Eye)", &ui.upIsPoint)) {
                    ui.syncFromCamera(camera);
                }
                ImGui::InputFloat("Dist. Focal (d)", &ui.focalD, 0.1f, 0.5f, "%.2f");
                ImGui::InputFloat2("xmin / xmax", &ui.win[0], "%.2f");
                ImGui::InputFloat2("ymin / ymax", &ui.win[2], "%.2f");

                if (ImGui::Button("Aplicar Camera")) {
                    Vec3 e{ui.eye[0], ui.eye[1], ui.eye[2]};
                    Vec3 a{ui.at[0], ui.at[1], ui.at[2]};
                    Vec3 u{ui.up[0], ui.up[1], ui.up[2]};
                    if (ui.upIsPoint) {
                        camera.lookAtUpPoint(e, a, u);
                    } else {
                        camera.lookAt(e, a, u);
                    }
                    camera.setFocalDistance(ui.focalD);
                    if (ui.win[1] > ui.win[0] && ui.win[3] > ui.win[2]) {
                        camera.setWindow(ui.win[0], ui.win[1], ui.win[2], ui.win[3]);
                    }
                    ui.syncFromCamera(camera);
                    ui.statusMsg = "Camera atualizada.";
                    needsRerender = true;
                }
                ImGui::SameLine();
                if (ImGui::Button("Zoom In (+)")) {
                    camera.zoomIn(1.2f);
                    ui.syncFromCamera(camera);
                    needsRerender = true;
                }
                ImGui::SameLine();
                if (ImGui::Button("Zoom Out (-)")) {
                    camera.zoomOut(1.2f);
                    ui.syncFromCamera(camera);
                    needsRerender = true;
                }

                if (ImGui::Button("Reset Camera (R)")) {
                    applyPreset(camera, presets.defaultCam, initD, initXmin, initXmax, initYmin, initYmax);
                    ui.selectedRoot = nullptr;
                    ui.hasPickPoint = false;
                    ui.syncFromCamera(camera);
                    ui.statusMsg = "Camera restaurada.";
                    needsRerender = true;
                }

                ImGui::Separator();
                ImGui::InputText("Arquivo PPM", ui.savePath, sizeof(ui.savePath));
                if (ImGui::Button("Salvar Imagem (.ppm)")) {
                    if (fb.savePPM(ui.savePath)) {
                        ui.statusMsg = std::string("Salvo: ") + ui.savePath;
                        std::cout << "[Save] Imagem salva em: " << ui.savePath << "\n";
                    } else {
                        ui.statusMsg = "Erro ao salvar PPM.";
                    }
                }
            }

            // 2. Projeções e Pontos de Fuga
            if (ImGui::CollapsingHeader("2. Projecoes e Pontos de Fuga", ImGuiTreeNodeFlags_DefaultOpen)) {
                int projIdx = static_cast<int>(camera.projection());
                if (ImGui::RadioButton("Perspectiva (P)", &projIdx, 0)) {
                    camera.setProjection(ProjectionType::Perspective);
                    ui.syncFromCamera(camera);
                    needsRerender = true;
                }
                ImGui::SameLine();
                if (ImGui::RadioButton("Ortografica (O)", &projIdx, 1)) {
                    camera.setProjection(ProjectionType::Orthographic);
                    ui.syncFromCamera(camera);
                    needsRerender = true;
                }
                ImGui::SameLine();
                if (ImGui::RadioButton("Obliqua (B)", &projIdx, 2)) {
                    camera.setProjection(ProjectionType::Oblique);
                    ui.syncFromCamera(camera);
                    needsRerender = true;
                }

                ImGui::Text("Presets de Pontos de Fuga:");
                if (ImGui::Button("1 Ponto (1)")) {
                    applyPreset(camera, presets.vp1, initD, initXmin, initXmax, initYmin, initYmax);
                    ui.syncFromCamera(camera);
                    needsRerender = true;
                }
                ImGui::SameLine();
                if (ImGui::Button("2 Pontos (2)")) {
                    applyPreset(camera, presets.vp2, initD, initXmin, initXmax, initYmin, initYmax);
                    ui.syncFromCamera(camera);
                    needsRerender = true;
                }
                ImGui::SameLine();
                if (ImGui::Button("3 Pontos (3)")) {
                    applyPreset(camera, presets.vp3, initD, initXmin, initXmax, initYmin, initYmax);
                    ui.syncFromCamera(camera);
                    needsRerender = true;
                }

                if (camera.projection() == ProjectionType::Oblique) {
                    bool obChanged = false;
                    obChanged |= ImGui::SliderFloat("Fator L", &ui.obliqueL, 0.1f, 1.5f, "%.2f");
                    obChanged |= ImGui::SliderFloat("Angulo alpha (graus)", &ui.obliqueAlphaDeg, 0.0f, 180.0f, "%.1f");
                    if (ImGui::Button("Cabinet (0.5, 45)")) {
                        ui.obliqueL = 0.5f; ui.obliqueAlphaDeg = 45.0f; obChanged = true;
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("Cavalier (1.0, 45)")) {
                        ui.obliqueL = 1.0f; ui.obliqueAlphaDeg = 45.0f; obChanged = true;
                    }
                    if (obChanged) {
                        camera.setObliqueParams(ui.obliqueL, ui.obliqueAlphaDeg * kDegToRad);
                        needsRerender = true;
                    }
                }
            }

            // 3. Iluminação
            if (ImGui::CollapsingHeader("3. Iluminacao (Phong + Sombras)", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Text("Atmosfera do Parque (T = alternar, L = poste):");
                if (ImGui::SliderFloat("Hora do Dia", &scene.timeOfDay, 6.0f, 22.0f, "%.1fh")) {
                    scene.applyTimeOfDay(scene.timeOfDay);
                    needsRerender = true;
                }
                if (ImGui::Button("Manha")) {
                    scene.applyTimeOfDay(10.0f);
                    ui.statusMsg = "Atmosfera: Manha";
                    needsRerender = true;
                }
                ImGui::SameLine();
                if (ImGui::Button("Entardecer")) {
                    scene.applyTimeOfDay(17.8f);
                    ui.statusMsg = "Atmosfera: Entardecer";
                    needsRerender = true;
                }
                ImGui::SameLine();
                if (ImGui::Button("Noite")) {
                    scene.applyTimeOfDay(21.0f);
                    ui.statusMsg = "Atmosfera: Noite";
                    needsRerender = true;
                }
                ImGui::SameLine();
                if (ImGui::Button(scene.lampActive() ? "Poste: ON" : "Poste: OFF")) {
                    bool nextOn = !scene.lampActive();
                    scene.pointLight.enabled = nextOn;
                    scene.spotLight.enabled = nextOn;
                    ui.statusMsg = nextOn ? "Poste ligado." : "Poste desligado.";
                    needsRerender = true;
                }
                ImGui::Separator();

                float amb[3] = {scene.ambientLight.r, scene.ambientLight.g, scene.ambientLight.b};
                if (ImGui::ColorEdit3("Ambiente", amb)) {
                    scene.ambientLight = {amb[0], amb[1], amb[2]};
                    needsRerender = true;
                }
                if (ImGui::Checkbox("Luz Pontual (F1)", &scene.pointLight.enabled)) {
                    needsRerender = true;
                }
                if (scene.pointLight.enabled) {
                    float pPos[3] = {scene.pointLight.position.x, scene.pointLight.position.y, scene.pointLight.position.z};
                    if (ImGui::DragFloat3("Pos. Pontual", pPos, 0.1f)) {
                        scene.pointLight.position = {pPos[0], pPos[1], pPos[2]};
                        needsRerender = true;
                    }
                }
                if (ImGui::Checkbox("Luz Spot (F2)", &scene.spotLight.enabled)) {
                    needsRerender = true;
                }
                if (scene.spotLight.enabled) {
                    float sPos[3] = {scene.spotLight.position.x, scene.spotLight.position.y, scene.spotLight.position.z};
                    if (ImGui::DragFloat3("Pos. Spot", sPos, 0.1f)) {
                        scene.spotLight.position = {sPos[0], sPos[1], sPos[2]};
                        needsRerender = true;
                    }
                    if (ImGui::SliderFloat("Spot cosCutoff", &scene.spotLight.cosCutoff, 0.1f, 0.99f, "%.2f")) {
                        needsRerender = true;
                    }
                    if (ImGui::SliderFloat("Spot Expoente", &scene.spotLight.exponent, 1.0f, 32.0f, "%.1f")) {
                        needsRerender = true;
                    }
                }
                if (ImGui::Checkbox("Luz Direcional (F3)", &scene.dirLight.enabled)) {
                    needsRerender = true;
                }
                if (scene.dirLight.enabled) {
                    float dDir[3] = {scene.dirLight.direction.x, scene.dirLight.direction.y, scene.dirLight.direction.z};
                    if (ImGui::DragFloat3("Dir. Direcional", dDir, 0.05f)) {
                        Vec3 v{dDir[0], dDir[1], dDir[2]};
                        if (v.lengthSq() > 1e-6f) {
                            scene.dirLight.direction = v.normalized();
                            needsRerender = true;
                        }
                    }
                }
            }

            // 4. Pick e Transformações
            if (ImGui::CollapsingHeader("4. Pick e Transformacoes", ImGuiTreeNodeFlags_DefaultOpen)) {
                // Seletor rápido de objetos (complementa o Pick por clique na imagem)
                const char* previewName = ui.selectedRoot ? ui.selectedRootName.c_str() : "(Clique na cena ou escolha...)";
                if (ImGui::BeginCombo("Objeto", previewName)) {
                    for (const auto& obj : scene.objects) {
                        bool isSel = (ui.selectedRoot == obj.get());
                        if (ImGui::Selectable(obj->name().c_str(), isSel)) {
                            ui.selectedRoot = obj.get();
                            ui.selectedRootName = obj->name();
                            ui.selectedPartName.clear();
                            ui.hasPickPoint = false;
                            needsRerender = true;
                        }
                        if (isSel) ImGui::SetItemDefaultFocus();
                    }
                    ImGui::EndCombo();
                }

                Object* selObj = scene.findMutableRoot(ui.selectedRoot);
                if (!selObj) {
                    ImGui::TextWrapped("Clique com o botao esquerdo sobre um objeto na imagem para seleciona-lo via Pick.");
                } else {
                    const AABB& b = selObj->worldBounds();
                    ImGui::Text("Raiz: %s", ui.selectedRootName.c_str());
                    if (!ui.selectedPartName.empty() && ui.selectedPartName != ui.selectedRootName) {
                        ImGui::Text("Componente: %s", ui.selectedPartName.c_str());
                    }
                    if (ui.hasPickPoint) {
                        ImGui::Text("Ponto 3D: (%.2f, %.2f, %.2f)",
                                    ui.lastPickPoint.x, ui.lastPickPoint.y, ui.lastPickPoint.z);
                    }
                    ImGui::Text("AABB min: (%.2f, %.2f, %.2f)", b.min.x, b.min.y, b.min.z);
                    if (b.isStrictlyFirstOctant()) {
                        ImGui::TextColored(ImVec4(0.35f, 0.90f, 0.45f, 1.0f), "1o Octante: OK");
                    } else {
                        ImGui::TextColored(ImVec4(0.95f, 0.35f, 0.35f, 1.0f), "ALERTA: fora do 1o Octante!");
                    }

                    if (ImGui::Button("Focar Camera no Objeto")) {
                        Vec3 c = b.center();
                        Vec3 ext = b.max - b.min;
                        float radius = std::max(0.6f, 0.5f * ext.length());
                        Vec3 newEye{c.x + radius * 1.4f, std::max(1.2f, c.y + radius * 0.85f), c.z + radius * 2.1f};
                        camera.setProjection(ProjectionType::Perspective, false);
                        camera.lookAt(newEye, c, {0.0f, 1.0f, 0.0f});
                        ui.syncFromCamera(camera);
                        ui.statusMsg = "Camera focada em " + ui.selectedRootName;
                        needsRerender = true;
                    }

                    auto applyAroundCenter = [&](const Mat4& M, const char* label) {
                        Vec3 c = selObj->worldBounds().center();
                        selObj->applyTransform(Mat4::translation(c) * M * Mat4::translation(-c));
                        ui.statusMsg = std::string(label) + " aplicada.";
                        needsRerender = true;
                    };

                    ImGui::Separator();
                    ImGui::InputFloat3("Translacao", ui.trans, "%.2f");
                    if (ImGui::Button("Aplicar Translacao")) {
                        selObj->applyTransform(Mat4::translation(ui.trans[0], ui.trans[1], ui.trans[2]));
                        ui.statusMsg = "Translacao aplicada.";
                        needsRerender = true;
                    }

                    ImGui::InputFloat3("Escala", ui.scale, "%.2f");
                    if (ImGui::Button("Aplicar Escala")) {
                        if (std::fabs(ui.scale[0]) > 1e-3f && std::fabs(ui.scale[1]) > 1e-3f && std::fabs(ui.scale[2]) > 1e-3f) {
                            applyAroundCenter(Mat4::scale(ui.scale[0], ui.scale[1], ui.scale[2]), "Escala");
                        }
                    }

                    ImGui::InputFloat3("Rot X/Y/Z (graus)", ui.rotXYZDeg, "%.1f");
                    if (ImGui::Button("Aplicar Rotacao X/Y/Z")) {
                        Mat4 R = Mat4::rotationZ(ui.rotXYZDeg[2] * kDegToRad)
                               * Mat4::rotationY(ui.rotXYZDeg[1] * kDegToRad)
                               * Mat4::rotationX(ui.rotXYZDeg[0] * kDegToRad);
                        applyAroundCenter(R, "Rotacao X/Y/Z");
                    }

                    ImGui::InputFloat3("Eixo Arbitrario", ui.arbAxis, "%.2f");
                    ImGui::InputFloat("Angulo Quat (graus)", &ui.arbAngleDeg, 5.0f, 15.0f, "%.1f");
                    if (ImGui::Button("Aplicar Rotacao Quaternio")) {
                        Vec3 ax{ui.arbAxis[0], ui.arbAxis[1], ui.arbAxis[2]};
                        if (ax.lengthSq() > 1e-6f) {
                            Mat4 Rq = Quaternion::fromAxisAngle(ax, ui.arbAngleDeg * kDegToRad).toMatrix();
                            applyAroundCenter(Rq, "Rotacao Quaternio");
                        }
                    }

                    ImGui::InputFloat3("Shear (sxy,sxz,syx)", &ui.shear[0], "%.2f");
                    ImGui::InputFloat3("Shear (syz,szx,szy)", &ui.shear[3], "%.2f");
                    if (ImGui::Button("Aplicar Cisalhamento")) {
                        Mat4 Sh = Mat4::shear(ui.shear[0], ui.shear[1], ui.shear[2],
                                              ui.shear[3], ui.shear[4], ui.shear[5]);
                        applyAroundCenter(Sh, "Cisalhamento");
                    }

                    ImGui::InputFloat3("Espelho p0", ui.mirrorP0, "%.2f");
                    ImGui::InputFloat3("Espelho normal", ui.mirrorN, "%.2f");
                    if (ImGui::Button("Aplicar Espelho Plano")) {
                        Vec3 n{ui.mirrorN[0], ui.mirrorN[1], ui.mirrorN[2]};
                        if (n.lengthSq() > 1e-6f) {
                            Vec3 p0{ui.mirrorP0[0], ui.mirrorP0[1], ui.mirrorP0[2]};
                            selObj->applyTransform(Mat4::mirrorPlane(p0, n));
                            ui.statusMsg = "Espelho aplicado.";
                            needsRerender = true;
                        }
                    }
                }
            }
            ImGui::End();

            // --- Viewport Direita: Framebuffer do Ray Caster + Pick ---
            ImGui::SetNextWindowPos(ImVec2(static_cast<float>(kPanelWidth), 0.0f), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(static_cast<float>(std::max(dispW - kPanelWidth, 100)),
                                            static_cast<float>(dispH)), ImGuiCond_Always);
            ImGui::Begin("Viewport (Clique Esq = Pick)", nullptr,
                         ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
                         ImGuiWindowFlags_NoScrollbar);

            ImVec2 avail = ImGui::GetContentRegionAvail();
            float aspect = static_cast<float>(fb.width()) / static_cast<float>(fb.height());
            float imgW = avail.x;
            float imgH = imgW / aspect;
            if (imgH > avail.y) {
                imgH = avail.y;
                imgW = imgH * aspect;
            }
            ImGui::Image(static_cast<ImTextureID>(static_cast<intptr_t>(fbTex.id())),
                         ImVec2(std::max(imgW, 1.0f), std::max(imgH, 1.0f)));

            if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                ImVec2 imgMin = ImGui::GetItemRectMin();
                ImVec2 imgSize = ImGui::GetItemRectSize();
                ImVec2 mouse = ImGui::GetMousePos();
                int px = std::clamp(static_cast<int>((mouse.x - imgMin.x) * fb.width() / imgSize.x),
                                    0, fb.width() - 1);
                int py = std::clamp(static_cast<int>((mouse.y - imgMin.y) * fb.height() / imgSize.y),
                                    0, fb.height() - 1);

                HitRecord hit;
                if (renderer.pick(scene, camera, px, py, fb.width(), fb.height(), hit)) {
                    ui.selectedRoot = hit.rootObject;
                    ui.selectedRootName = hit.rootObject->name();
                    ui.selectedPartName = hit.object ? hit.object->name() : "";
                    ui.lastPickPoint = hit.point;
                    ui.hasPickPoint = true;
                    std::cout << "[Pick] Raiz: \"" << ui.selectedRootName << "\"";
                    if (hit.object && hit.object != hit.rootObject) {
                        std::cout << " | Componente: \"" << ui.selectedPartName << "\"";
                    }
                    std::cout << std::fixed << std::setprecision(2)
                              << " | Ponto: (" << hit.point.x << ", " << hit.point.y << ", " << hit.point.z << ")\n";
                } else {
                    ui.selectedRoot = nullptr;
                    ui.selectedRootName.clear();
                    ui.selectedPartName.clear();
                    ui.hasPickPoint = false;
                    std::cout << "[Pick] Fundo (nenhum objeto selecionado)\n";
                }
                needsRerender = true;
            }
            ImGui::End();

            // Renderiza frame OpenGL + ImGui
            int fbW = 0, fbH = 0;
            glfwGetFramebufferSize(window, &fbW, &fbH);
            glViewport(0, 0, fbW, fbH);
            glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            ImGui::Render();
            ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
            glfwSwapBuffers(window);
        }

        fbTex.reset();
    }

    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
