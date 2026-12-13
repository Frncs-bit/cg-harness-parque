# Padrão Oficial de Interface Gráfica (Dear ImGui) — Harness CG

Todos os projetos gerados pelo harness devem utilizar **exatamente** a implementação canônica de interface em:
- `references/GLDisplay.h`
- `references/GLDisplay.cpp`

Para instalar em um projeto novo (ou atualizar um existente), execute:
```bash
bash .agents/skills/cg-opengl-ui/scripts/install_standard_ui.sh <pasta-do-projeto>
```

---

## 1. Layout e Estilo Visual Padronizado (`applyStandardStyle()`)

- **Janela dividida em 2 painéis fixos (`NoMove | NoResize | NoCollapse`):**
  - **Esquerda (`370 px`):** `"Painel de Controle"`
  - **Direita (restante):** `"Viewport (Clique Esq = Pick)"` exibindo o `Framebuffer` via `ImGui::Image` mantendo proporção.
- **Tema e Métricas:**
  - Base `ImGui::StyleColorsDark()` com paleta *Dark Slate* (`WindowBg (0.10, 0.11, 0.13)`, `Header (0.18, 0.24, 0.33)`, `Button (0.20, 0.30, 0.44)`, `CheckMark (0.45, 0.78, 1.00)`).
  - `WindowRounding = 0.0f`, `FrameRounding = 4.0f`, `GrabRounding = 4.0f`, `ScrollbarRounding = 4.0f`.
  - `WindowPadding = (10, 10)`, `FramePadding = (6, 4)`, `ItemSpacing = (8, 6)`.
  - Fonte padrão do Dear ImGui (100% ASCII sem acentos nos rótulos para evitar glifos quebrados na fonte bitmap embutida).

---

## 2. Seções e Textos Padronizados do `"Painel de Controle"`

1. **Cabeçalho:** `Resolucao: WxH | Render: X ms` + linha de status verde.
2. **`1. Camera (Eye / At / Up / d / Janela)`** *(aberta por padrão)*:
   - `Eye`, `At`, `Up Vector` / `Up Point` + checkbox `"Tratar Up como Ponto (UpPoint - Eye)"`.
   - `Dist. Focal (d)`, `xmin / xmax`, `ymin / ymax`.
   - Botões: `Aplicar Camera`, `Zoom In (+)`, `Zoom Out (-)`, `Reset Camera (R)`.
   - Exportação: `Arquivo PPM` (padrão `render.ppm`) + botão `Salvar Imagem (.ppm)`.
3. **`2. Projecoes e Pontos de Fuga`** *(aberta por padrão)*:
   - Radio buttons: `Perspectiva (P)`, `Ortografica (O)`, `Obliqua (B)`.
   - Presets: `1 Ponto (1)`, `2 Pontos (2)`, `3 Pontos (3)`.
   - Na Oblíqua: `Fator L`, `Angulo alpha (graus)`, botões `Cabinet (0.5, 45)` e `Cavalier (1.0, 45)`.
4. **`3. Iluminacao (Phong + Sombras)`**:
   - `Ambiente` (`ColorEdit3`), `Luz Pontual (F1)` + posição, `Luz Spot (F2)` + posição/`cosCutoff`/`Expoente`, `Luz Direcional (F3)` + direção.
5. **`4. Pick e Transformacoes ao Vivo`** *(aberta por padrão)*:
   - Exibe `Raiz`, `Componente`, `Ponto 3D`, `AABB min` e status **`1o Octante: OK`** (verde) ou **`ALERTA: fora do 1o Octante!`** (vermelho).
   - Controles e botões: `Aplicar Translacao`, `Aplicar Escala`, `Aplicar Rotacao X/Y/Z`, `Aplicar Rotacao Quaternio`, `Aplicar Cisalhamento`, `Aplicar Espelho Plano`.

---

## 3. Contrato Esperado das Classes do Projeto

Para que `GLDisplay.h`/`GLDisplay.cpp` compilem sem alterações em qualquer projeto do harness:
- `AABB` (`Math.h`): `center()` e `isStrictlyFirstOctant()`.
- `Camera` (`Camera.h`): `lookAt`, `lookAtUpPoint`, `setFocalDistance`, `setWindow`, `setProjection(type, resetWindow)`, `setObliqueParams`, `zoomIn`, `zoomOut`, `moveForward/Right/Up`, `yaw/pitch/roll` e getters (`eye`, `at`, `up`, `focalDistance`, `xmin`, `xmax`, `ymin`, `ymax`, `obliqueL`, `obliqueAlpha`, `projection`).
- `Scene` (`Scene.h`): `ambientLight`, `pointLight`, `spotLight`, `dirLight` e `Object* findMutableRoot(const Object*)`.
- `Renderer` (`Renderer.h`): `render(scene, camera, fb, selectedRoot)` e `pick(scene, camera, px, py, w, h, hit)`.
- `main.cpp`: passar `CameraPresets` para `GLDisplay::runInteractive(...)`.
