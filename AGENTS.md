# Regras do Workspace — Trabalho Final de Computação Gráfica (UFC 2026.2)

Este repositório contém o harness de desenvolvimento (regras e skills especializadas) para o trabalho final de **Computação Gráfica** em **C++**.

---

## 1. Arquitetura Oficial (Hipótese A)

- **Motor de Renderização:** **CPU Ray Casting em C++17** (paralelizável com OpenMP / `std::thread`).
- **Camada Gráfica e Janela:** **OpenGL + GLFW + Dear ImGui** (vendorizado em `third_party/imgui/` com `imgui_impl_glfw` + `imgui_impl_opengl2`, sem dependência de GLAD) usados exclusivamente para:
  1. Exibir o `Framebuffer` da CPU via textura 2D (`glTexSubImage2D` exibida em `ImGui::Image` — sem recriar textura a cada frame).
  2. Renderizar obrigatoriamente a interface gráfica padronizada (**Dear ImGui — `"Painel de Controle"`**, bônus 5.2), instalada de forma reproduzível via `bash .agents/skills/cg-opengl-ui/scripts/install_standard_ui.sh <pasta-do-projeto>` (ver `.agents/skills/cg-opengl-ui/references/ui-standard.md`).
  3. Capturar eventos de mouse/teclado para a função de **Pick** e navegação (`!ImGui::GetIO().WantCaptureKeyboard`).
- **NÃO omitir o Dear ImGui** em favor de GLFW puro e **NÃO substituir o Ray Casting por rasterização OpenGL:** o Requisito 6 exige imagem gerada por **ray casting** com resolução mínima de **500×500 pixels**.

---

## 2. Invariantes Obrigatórios do Projeto (`requisitos`)

Antes de finalizar qualquer tarefa ou feature, garanta que estas regras nunca sejam violadas:

1. **Primeiro Octante Obrigatório:** TODOS os vértices e pontos da superfície de todos os objetos da cena devem ter coordenadas do mundo estritamente positivas ($x > 0, y > 0, z > 0$).
2. **Coerência Temática:** O cenário deve representar um ambiente coeso (não objetos aleatórios flutuando).
3. **Resolução Mínima:** A imagem gerada por ray casting deve ter no mínimo **500 × 500 pixels**.
4. **Cobertura Completa de Primitivas:** Pelo menos 1 **Esfera**, 1 **Cilindro**, 1 **Cone** e 1 **Malha** (triângulos).
5. **Materiais e Textura:** Pelo menos **4 materiais distintos** e **1 textura aplicada**.
6. **Zero Vazamento de Memória (Estabilidade de 1 Hora):** O executável final será operado continuamente por até **1 hora** na apresentação.
   - Proibido usar `new`/`delete` manuais para recursos de cena ou OpenGL — use **RAII** (`std::unique_ptr`, `std::vector`, wrappers RAII para handles OpenGL).
   - Proibido alocar recursos OpenGL (`glGenTextures`, `glGenBuffers`, `glGenVertexArrays`, `glCreateShader`) dentro do loop principal ou a cada re-renderização.
   - Reutilize o buffer de pixels do `Framebuffer` e atualize a textura existente via `glTexSubImage2D`.

---

## 3. Skills Disponíveis (`.agents/skills/`)

Ative a skill correspondente sempre que trabalhar em uma área específica:

| Skill | Quando ativar |
| :--- | :--- |
| `cg-requisitos-checklist` | Planejar entregas, auditar aderência ao arquivo `requisitos`, checar pontuação de bônus e invariante do 1º octante. |
| `cg-modelagem-cena` | Projetar o cenário temático, criar objetos compostos (`CompositeObject` RAII) e prefabs em espaço local mantendo o 1º octante e Pick hierárquico. |
| `cg-matematica-intersecoes` | Implementar interseções raio-objeto (Esfera, Cilindro, Cone, Malha e variantes estendidas), transformações ($4\times4$, quatérnios, cisalhamento, espelho) e normais $(M^{-1})^T$. |
| `cg-camera-projecoes` | Implementar câmera (`Eye`, `At`, `Up`, `d`, `xmin/xmax/ymin/ymax`), navegação livre, zoom in/out, 1/2/3 pontos de fuga, projeção ortográfica e oblíqua. |
| `cg-iluminacao-materiais` | Implementar modelo de Phong, luzes (Ambiente, Pontual, Spot, Direcional), shadow rays, materiais e mapeamento UV/texturas (incluindo tiling planar). |
| `cg-aceleracao-performance` | Otimizar o CPU Ray Caster com AABB/BVH, paralelismo OpenMP thread-safe, early-exit em shadow rays e preview interativo. |
| `cg-opengl-ui` | Implementar janela GLFW, textura de framebuffer OpenGL, Dear ImGui, Pick hierárquico e **prevenção rigorosa de vazamentos de memória (CPU e GPU)**. |
| `cg-build-test` | Compilar com flags de otimização/sanitizers (`ASan`/`LSan`/`UBSan`), rodar testes unitários em GoogleTest e soak tests de memória. |

---

## 4. Índice dos Materiais de Referência (`material/` — Opcional)

Se a pasta local `material/` estiver presente no workspace, consulte os PDFs da disciplina quando houver dúvida sobre convenções matemáticas adotadas pelo professor (caso contrário, as fórmulas completas já estão documentadas nas skills em `.agents/skills/`):

- **Interseções Raio-Objeto:**
  - `material/Microsoft Word - 2019_IntersectionsWithRay.docx - 2019_01_IntersectionsWithRay.pdf`
  - `material/Microsoft Word - 2022_ValidacaoIntersecaoPontoFaceTriangular.docx - 2022_ValidacaoIntersecaoPontoFaceTriangular.pdf`
- **Representação de Objetos e Malhas:**
  - `material/Microsoft Word - 2021_Creto_Unidade2_RepresentacaoDeObjetos.docx - 2021_Creto_Unidade2_RepresentacaoDeObjetos.pdf`
- **Transformações, Normais e Quatérnios:**
  - `material/2026_MatrizDeTransformaçãoDosVetoresNormais.pdf`
  - `material/Microsoft Word - 2019_04_RotationUsingQuaternions.docx - 2019_04_RotationUsingQuaternions.pdf`
  - `material/2026_RotaçõesPorQuatérnios_PropriedadeComutativa.pdf`
- **Projeção Perspectiva e OpenGL:**
  - `material/2026_Creto_DeduçãoDaMatrizDeProjeçãoPerspectivaClássicaDoOpenGL.pdf`
- **Capítulos e Aulas Gerais:**
  - `material/Capitulo02.pdf` até `material/Capitulo07.pdf`, `material/Aula12.pdf`

---

## 5. Convenções de Código C++

- Padrão **C++17** (`-std=c++17 -Wall -Wextra`).
- Separação clara entre `include/` (ou `header/`) e `src/`.
- Sem variáveis globais mutáveis para estado de cena ou GPU; encapsular em classes com ciclo de vida explícito (RAII).
- Sempre separar a lógica pura de Ray Casting (compilável *headless*, sem GLFW/OpenGL) da camada de apresentação (`Display` / `UI`), permitindo testes automatizados com GoogleTest.
