---
name: cg-requisitos-checklist
description: >-
  Checklist rastreável dos requisitos obrigatórios e bônus do trabalho final de
  Computação Gráfica (UFC 2026.2). Use esta skill ao planejar features, auditar
  conformidade com o arquivo requisitos, validar o invariante do primeiro octante
  ou preparar o roteiro da apresentação final.
---

# Checklist e Auditoria de Requisitos (CG UFC 2026.2)

Use esta skill para verificar se o projeto atende a todos os itens obrigatórios e bônus do trabalho (espelhados abaixo a partir do arquivo `requisitos`, caso esteja presente no workspace).

## 1. Matriz de Requisitos e Pontuação

### Cenário e Objetos
- [ ] **1.1 Coerência temática (Obrigatório):** cena com narrativa visual coesa (ex.: sala/escritório, farol costeiro, mesa de laboratório, praça, observatório).
- [ ] **1.2 Primeiro Octante (Obrigatório):** TODOS os vértices e pontos extremos (AABB) de todos os objetos devem satisfazer $x > 0, y > 0, z > 0$ em coordenadas do mundo.
- [ ] **1.3.1 Tipos de objetos (Obrigatório — mínimo 1 de cada):**
  - [ ] Esfera
  - [ ] Cilindro (corpo + tampas superior e inferior)
  - [ ] Cone (superfície lateral + base circular)
  - [ ] Malha triangular (ex.: prisma, telhado, mobiliário ou objeto composto)
- [ ] **1.3.2 Materiais (Obrigatório):** pelo menos **4 materiais distintos** ($k_a, k_d, k_s, m$).
- [ ] **1.3.3 Textura (Obrigatório):** pelo menos **1 textura aplicada** via coordenadas UV.

### Transformações
- [ ] **1.4.1 Translação (Obrigatório)**
- [ ] **1.4.2 Rotação em torno de X, Y ou Z (Obrigatório)**
- [ ] **1.4.2 Rotação em torno de eixo arbitrário (Obrigatório — 1 método):** mudança de sistemas de coordenadas **ou** quatérnios (recomendado implementar quatérnios).
- [ ] **1.4.3 Escala (Obrigatório)**
- [ ] **1.4.4 Cisalhamento (`+0.5`)**
- [ ] **1.4.5 Espelho em relação a plano arbitrário (`+0.5`)**

### Fontes Luminosas e Sombras
- [ ] **1.5.1 Luz Pontual (Obrigatório)**
- [ ] **1.5.2 Luz Spot (`+1.0`)**
- [ ] **1.5.3 Luz Direcional (`+0.5`)**
- [ ] **1.5.4 Luz Ambiente (Obrigatório)**
- [ ] **4. Sombra (Obrigatório):** cálculo via *shadow rays* para todas as luzes ativas.

### Câmera e Projeções
- [ ] **2.1 Especificação da Câmera (Obrigatório):** `Eye`, `At` (lookAt), `Up`.
- [ ] **2.2 Parâmetros Adicionais (Obrigatório):** distância focal `d` e janela em coordenadas de câmera (`xmin, xmax, ymin, ymax`).
- [ ] **3.1 Projeção Perspectiva (Obrigatório):**
  - [ ] **3.1.1.1 Zoom out** (aumentar campo de visão via janela ou `d`) (Obrigatório)
  - [ ] **3.1.1.2 Zoom in** (diminuir campo de visão via janela ou `d`) (Obrigatório)
  - [ ] **3.1.2.1 1 ponto de fuga (`+0.5`)**
  - [ ] **3.1.2.2 2 pontos de fuga (`+0.5`)**
  - [ ] **3.1.2.3 3 ou mais pontos de fuga (`+0.5`)**
- [ ] **3.2 Projeção Ortográfica (`+0.5`)**
- [ ] **3.3 Projeção Oblíqua (`+0.5`)**

### Interatividade, Resolução e Qualidade
- [ ] **5.1 Função de Pick (Obrigatório):** clicar na imagem seleciona o objeto atingido pelo raio e exibe/permite manipular suas propriedades.
- [ ] **5.2 Interface Gráfica (`+0.5 a +1.0`):** painel Dear ImGui controlando câmera, projeções, luzes, transformações e presets.
- [ ] **6. Ray Casting $\ge 500\times500$ (Obrigatório):** imagem final gerada por ray casting com largura $\ge 500$ e altura $\ge 500$.
- [ ] **7. Criatividade e Beleza (`até +1.0`):** composição harmônica, contraste de materiais, iluminação bem equilibrada.

---

## 2. Protocolo de Auditoria Automática

Sempre que modificar a cena ou adicionar objetos/transformações, valide:

1. **Invariante do 1º Octante:**
   - Implemente `AABB Object::worldBounds() const` em cada objeto.
   - Em teste unitário (GoogleTest) e no carregamento da cena, verifique:
     ```cpp
     assert(bounds.min.x > 0.0f && bounds.min.y > 0.0f && bounds.min.z > 0.0f);
     ```
   - Atenção especial após **espelhamento**, **rotação** ou **cisalhamento**: garanta que a transformação resultante não empurre vértices para coordenadas $\le 0$.
   - **Planos de cenário (chão/paredes):** nunca use planos infinitos passando por `(0, 0, 0)` nem apoie objetos exatamente em `y = 0.0f`; use planos finitos (ou placas com espessura) deslocados para $x, y, z > 0$ (ex.: piso em `y >= 0.1f`).
2. **Cobertura Real de Transformações Bônus e GUI (Obrigatório antes de concluir):**
   - Confirme que `Scene.h` **instancia** pelo menos 1 objeto usando `Mat4::shear(...)` e pelo menos 1 objeto usando `Mat4::mirrorPlane(...)`, ambos passando no teste do 1º octante (não basta apenas implementar as funções em `Math.h`).
   - Confirme que o `Makefile` compila e vincula o **Dear ImGui** (`../third_party/imgui/`) e que o painel permite editar `Eye/At/Up/UpPoint/d/janela`, projeções, luzes e aplicar transformações ao objeto selecionado via Pick em tempo real.
3. **Estabilidade de Apresentação (1 Hora):**
   - Verifique na skill `cg-opengl-ui` que todos os controles de câmera, presets de pontos de fuga, pick e alternância de projeções funcionam repetidamente sem aumento de consumo de RAM ou VRAM.

---

## 3. Referência Rápida aos PDFs de `material/` (Opcional)

Se a pasta `material/` estiver disponível localmente no workspace:

- Interseções raio-esfera/cilindro/cone: `material/Microsoft Word - 2019_IntersectionsWithRay.docx - 2019_01_IntersectionsWithRay.pdf`
- Validação ponto-triângulo: `material/Microsoft Word - 2022_ValidacaoIntersecaoPontoFaceTriangular.docx - 2022_ValidacaoIntersecaoPontoFaceTriangular.pdf`
- Malhas e representação: `material/Microsoft Word - 2021_Creto_Unidade2_RepresentacaoDeObjetos.docx - 2021_Creto_Unidade2_RepresentacaoDeObjetos.pdf`
- Transformação de normais: `material/2026_MatrizDeTransformaçãoDosVetoresNormais.pdf`
- Quatérnios: `material/Microsoft Word - 2019_04_RotationUsingQuaternions.docx - 2019_04_RotationUsingQuaternions.pdf`
- Projeção perspectiva: `material/2026_Creto_DeduçãoDaMatrizDeProjeçãoPerspectivaClássicaDoOpenGL.pdf`
