---
name: cg-opengl-ui
description: >-
  Guia de integração segura de OpenGL + GLFW + Dear ImGui + Pick para a arquitetura
  híbrida (Hipótese A: CPU Ray Casting + exibição via textura OpenGL). Inclui regras
  rígidas de RAII e prevenção de vazamentos de memória (CPU e GPU/VRAM) para garantir
  estabilidade contínua durante apresentações de 1 hora. Use sempre que escrever ou
  modificar código de janela, OpenGL, framebuffer display, ImGui ou Pick.
---

# OpenGL Seguro, GLFW, Dear ImGui e Pick (Zero Memory Leaks)

> [!CAUTION]
> O executável final será operado continuamente por **~1 hora** na apresentação. Qualquer vazamento de memória (RAM ou VRAM) por frame, por re-renderização ou por redimensionamento causará lentidão progressiva ou *crash* em minutos. Siga **todas** as regras desta skill rigorosamente.

Consulte também o checklist detalhado de auditoria em [memory-safety-checklist.md](./references/memory-safety-checklist.md).

---

## 1. Arquitetura de Exibição (Sem `glDrawPixels` legado)

Em vez de `glDrawPixels` (deprecado e lento em drivers modernos), exiba o `Framebuffer` da CPU através de **uma única textura OpenGL (`GL_TEXTURE_2D`)** renderizada em um quad (ou dentro de uma janela `ImGui::Image`):

1. **Alocação Única (na inicialização):**
   - Crie a textura **uma vez** (`glGenTextures` + `glTexImage2D` com `GL_RGB8` / `GL_RGBA8`).
   - Aloque o vetor de pixels do `Framebuffer` na CPU (`std::vector<uint8_t>`) **uma vez**.
2. **Atualização no Loop (Zero Alocação):**
   - Use uma flag `bool needsRerender = true;`.
   - Só execute `renderer.render(scene, framebuffer)` quando a cena, câmera, luz ou projeção mudar!
   - Quando o framebuffer for atualizado, envie os pixels para a textura **já existente** usando **`glTexSubImage2D`** (nunca `glGenTextures` nem `glTexImage2D` a cada frame):
     ```cpp
     glBindTexture(GL_TEXTURE_2D, fbTex.id());
     glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
     glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0,
                     fb.width(), fb.height(),
                     GL_RGB, GL_UNSIGNED_BYTE, fb.data());
     ```
   - Só chame `glTexImage2D` novamente se `fb.width()` ou `fb.height()` **efetivamente mudarem** (e reutilize o mesmo `GLuint` da textura, sem gerar um novo ID).

---

## 2. Regras Anti-Vazamento (CPU e GPU/VRAM)

### 2.1 Padrões PROIBIDOS
- **PROIBIDO** chamar `glGenTextures`, `glGenBuffers`, `glGenVertexArrays`, `glCreateShader` ou `glCreateProgram` dentro do `while (!glfwWindowShouldClose(window))` ou dentro de callbacks de resize/render.
- **PROIBIDO** usar `new` / `delete` manuais para `Object`, `Texture`, `Framebuffer` ou buffers temporários. Use `std::unique_ptr`, `std::shared_ptr` ou contêineres por valor (`std::vector`).
- **PROIBIDO** acumular logs, histórico de *undo* ilimitado ou snapshots de framebuffer em memória durante a sessão (limite qualquer buffer de log a um tamanho fixo, ex.: ring buffer de 100 entradas).
- **PROIBIDO** esquecer `glDeleteTextures` / `glDeleteBuffers` / `glDeleteProgram` no encerramento ou em recriações.

### 2.2 Wrapper RAII Obrigatório para Recursos OpenGL
Todo recurso OpenGL deve ser encapsulado em uma classe RAII não-copiável (apenas movível):

```cpp
class GLTexture2D {
    GLuint id_ = 0;
    int width_ = 0, height_ = 0;
public:
    GLTexture2D() = default;
    ~GLTexture2D() { reset(); }

    GLTexture2D(const GLTexture2D&) = delete;
    GLTexture2D& operator=(const GLTexture2D&) = delete;

    GLTexture2D(GLTexture2D&& o) noexcept
        : id_(o.id_), width_(o.width_), height_(o.height_) {
        o.id_ = 0; o.width_ = 0; o.height_ = 0;
    }
    GLTexture2D& operator=(GLTexture2D&& o) noexcept {
        if (this != &o) {
            reset();
            id_ = o.id_; width_ = o.width_; height_ = o.height_;
            o.id_ = 0; o.width_ = 0; o.height_ = 0;
        }
        return *this;
    }

    void allocateOrResize(int w, int h) {
        if (id_ == 0) {
            glGenTextures(1, &id_);
            glBindTexture(GL_TEXTURE_2D, id_);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }
        if (w != width_ || h != height_) {
            width_ = w; height_ = h;
            glBindTexture(GL_TEXTURE_2D, id_);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
        }
    }

    void upload(const uint8_t* rgbData) const {
        glBindTexture(GL_TEXTURE_2D, id_);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width_, height_, GL_RGB, GL_UNSIGNED_BYTE, rgbData);
    }

    void reset() {
        if (id_ != 0) {
            glDeleteTextures(1, &id_);
            id_ = 0; width_ = 0; height_ = 0;
        }
    }

    GLuint id() const { return id_; }
};
```

> [!IMPORTANT]
> Destrua todos os wrappers OpenGL (`fbTex.reset()`) **antes** de chamar `glfwDestroyWindow(window)` e `glfwTerminate()`, enquanto o contexto OpenGL ainda está ativo.

---

## 3. Ciclo de Vida Seguro de GLFW + Dear ImGui (Vendorizado em `third_party/imgui/`)

O harness já disponibiliza o **Dear ImGui** vendorizado em `harness/third_party/imgui/` com os backends `imgui_impl_glfw` e `imgui_impl_opengl2` (**zero dependência de GLAD/GLEW**, compilando diretamente com `-lglfw -lGL`). **Sempre** inclua os `.cpp` do ImGui no `Makefile` (`APP_SRCS`, mantendo `TEST_SRCS` *headless*).

Siga exatamente esta ordem de inicialização e encerramento (ordem inversa na saída):

1. `glfwInit()` + `glfwSetErrorCallback(...)`
2. `glfwCreateWindow(...)` + `glfwMakeContextCurrent(window)` + `glfwSwapInterval(1)` *(vsync + `glfwWaitEventsTimeout(0.05)` evita 100% de CPU/GPU à toa)*
3. `IMGUI_CHECKVERSION(); ImGui::CreateContext();`
4. `ImGui_ImplGlfw_InitForOpenGL(window, true);`
5. `ImGui_ImplOpenGL2_Init();`
6. Criar `GLTexture2D` (RAII)
7. Loop principal (`while (!glfwWindowShouldClose(window))`)
8. **Encerramento (ordem obrigatória):**
   - `fbTex.reset();` (destruir todos os recursos GL)
   - `ImGui_ImplOpenGL2_Shutdown();`
   - `ImGui_ImplGlfw_Shutdown();`
   - `ImGui::DestroyContext();`
   - `glfwDestroyWindow(window);`
   - `glfwTerminate();`

### 3.1 Interface Gráfica Padronizada Obrigatória (`Painel de Controle`)
Para garantir **estilo, fontes, textos, caixas e funcionalidades 100% reproduzíveis** em qualquer projeto gerado com este harness, **NÃO reescreva `GLDisplay.h` / `GLDisplay.cpp` do zero**: instale sempre os arquivos canônicos mantidos nesta skill executando:

```bash
bash .agents/skills/cg-opengl-ui/scripts/install_standard_ui.sh <pasta-do-projeto>
```

Consulte a especificação completa do layout, paleta *Dark Slate*, textos e contrato de API em [ui-standard.md](./references/ui-standard.md) (e os arquivos fonte canônicos em [GLDisplay.h](./references/GLDisplay.h) e [GLDisplay.cpp](./references/GLDisplay.cpp)).

O `"Painel de Controle"` padronizado já entrega automaticamente:
1. **Câmera:** inputs numéricos exatos para `Eye`, `At`, `Up` (com checkbox *"Tratar Up como Ponto (`UpPoint - Eye`)"*), distância focal `d`, janela `xmin/xmax/ymin/ymax`, botões `Aplicar Camera`, `Zoom In/Out`, `Reset` e `Salvar Imagem (.ppm)`.
2. **Projeções:** Perspectiva / Ortográfica / Oblíqua, presets `1/2/3 Pontos de Fuga`, e controles de Oblíqua (`L` com presets Cabinet `0.5` / Cavalier `1.0` e ângulo `alpha`).
3. **Iluminação:** toggles e edição de Ambiente, Pontual, Spot (`cosCutoff`, `exponent`) e Direcional.
4. **Pick & Transformações ao Vivo:** exibição de `Raiz`, `Componente`, `Ponto 3D`, `AABB min` e status `1o Octante: OK` / alerta, com aplicação em tempo real (em torno do centro $T(C)\cdot M\cdot T(-C)$) de Translação, Escala, Rotação X/Y/Z, Rotação em Eixo Arbitrário (Quatérnio), Cisalhamento e Espelho em Plano Arbitrário.

---

## 4. Função de Pick (Requisito 5.1 — Obrigatório)

Quando o framebuffer é exibido dentro de uma viewport `ImGui::Image((ImTextureID)(intptr_t)fbTex.id(), imageSize)`:

1. Só processe o clique se o mouse estiver sobre a imagem e **não** capturado por controles de painel (`ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)`).
2. Converta a posição do clique para coordenadas de pixel `(px, py)` do framebuffer:
   ```cpp
   ImVec2 imgMin = ImGui::GetItemRectMin();
   ImVec2 imgSize = ImGui::GetItemRectSize();
   ImVec2 mouse = ImGui::GetMousePos();

   int px = static_cast<int>((mouse.x - imgMin.x) * fb.width()  / imgSize.x);
   int py = static_cast<int>((mouse.y - imgMin.y) * fb.height() / imgSize.y);
   px = std::clamp(px, 0, fb.width() - 1);
   py = std::clamp(py, 0, fb.height() - 1);
   ```
3. Dispare **um único raio** com `camera.generateRay(px, py, fb.width(), fb.height())` e chame `renderer.closestHit(scene, ray, hit)`.
4. **Pick Hierárquico:** se houver interseção, armazene `selectedRoot = hit.rootObject ? hit.rootObject : hit.object` (para mover/rotacionar/escalar/espelhar o objeto composto inteiro) e opcionalmente `selectedPart = hit.object` (para inspecionar o material da sub-parte atingida).
   - *(Atenção)* Usar sempre `ImGui::GetItemRectMin()` / `ImGui::GetItemRectSize()` evita desalinhamento do Pick quando a janela é redimensionada ou sofre *letterboxing*.

### 4.1 Atalhos de Teclado Integrados ao ImGui
- Processe atalhos de navegação (`WASD`/`QE`, setas para `Yaw`/`Pitch`, `Z`/`C` para `Roll`, `+`/`-` para `Zoom`) **somente** quando `!ImGui::GetIO().WantCaptureKeyboard`, evitando conflito ao digitar valores em campos numéricos da UI.
- Qualquer atalho ou controle alterado deve apenas marcar `needsRerender = true;` (nunca disparar renderização síncrona recursiva dentro de múltiplos callbacks).

---

## 5. Verificação de Erros OpenGL e Estabilidade

- Em builds de debug, verifique `glGetError()` ao final de cada frame (em uma função helper `checkGLErrors(__FILE__, __LINE__)`).
- Antes da apresentação final, execute o protocolo de **Soak Test** descrito em [memory-safety-checklist.md](./references/memory-safety-checklist.md) (e na skill `cg-build-test`).
