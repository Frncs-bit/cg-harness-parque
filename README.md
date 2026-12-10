# Harness de Computação Gráfica (UFC 2026.2)

Repositório de suporte ao desenvolvimento do trabalho final de **Computação Gráfica** em **C++17**, estruturado com regras permanentes ([AGENTS.md](file:///home/arthpds/Documents/UFC/2026.2/cg/harness/AGENTS.md)), skills especializadas em `.agents/skills/`, materiais teóricos da disciplina e códigos de exemplo documentados.

---

## Arquitetura do Projeto Final (Hipótese A)

O projeto final adota uma **arquitetura híbrida** que atende integralmente ao [requisitos](file:///home/arthpds/Documents/UFC/2026.2/cg/harness/requisitos) (em especial ao **Requisito 6: Ray Casting obrigatório $\ge 500\times500$**):

- **Ray Casting na CPU (C++17 + OpenMP):** interseções exatas (Esfera, Cilindro, Cone, Malha), transformações ($4\times4$, quatérnios, cisalhamento, espelho em plano arbitrário), iluminação de Phong (Ambiente, Pontual, Spot, Direcional), sombras (*shadow rays*), texturas e projeções (Perspectiva, Ortográfica, Oblíqua).
- **OpenGL + GLFW + Dear ImGui:** exibição eficiente do `Framebuffer` como textura 2D (`glTexSubImage2D`), interface gráfica interativa (bônus de +0.5 a +1.0) e captura de cliques para **Pick** — com gerenciamento rigoroso de memória via RAII para suportar sessões contínuas de 1 hora sem vazamentos.

---

## Estrutura do Repositório

```text
harness/
├── AGENTS.md                       # Regras globais e invariantes do trabalho
├── README.md                       # Este arquivo
├── requisitos                      # Especificação oficial e pontuações da apresentação final
├── .agents/
│   └── skills/                     # Skills modulares para o desenvolvimento assistido
│       ├── cg-requisitos-checklist/
│       ├── cg-matematica-intersecoes/
│       ├── cg-camera-projecoes/
│       ├── cg-iluminacao-materiais/
│       ├── cg-opengl-ui/
│       └── cg-build-test/
├── codigos/                        # Códigos de exemplo da disciplina (com READMEs)
│   ├── estrutura-dados/            # ListMesh, Winged-Edge e Half-Edge (C++ puro)
│   ├── hemisferio/                 # Superfície de revolução Bézier com VBO (FreeGLUT + GLEW)
│   └── projeto-base-cpp/           # Ray Tracer CPU base com exibição via GLFW + OpenGL
└── material/                       # PDFs de aulas, capítulos e notas técnicas
```

---

## Códigos de Exemplo Existentes

Cada projeto de exemplo possui um `README.md` com pré-requisitos, dependências e comandos exatos de compilação e execução no Linux:

1. **[estrutura-dados](file:///home/arthpds/Documents/UFC/2026.2/cg/harness/codigos/estrutura-dados/README.md)** — Implementação em C++17 puro das estruturas de malha `ListMesh`, `WingedEdgeMesh` e `HalfEdgeMesh` para um tetraedro.
2. **[hemisferio](file:///home/arthpds/Documents/UFC/2026.2/cg/harness/codigos/hemisferio/README.md)** — Superfície de revolução (curva de Bézier / hemisfério) usando VBO e `glMultiDrawElements` com OpenGL + FreeGLUT + GLEW (inclui guia de ajuste dos `#include` de macOS para Linux).
3. **[projeto-base-cpp](file:///home/arthpds/Documents/UFC/2026.2/cg/harness/codigos/projeto-base-cpp/README.md)** — Ray Tracer base em CPU com esferas, câmera, iluminação de Phong, sombras e janela GLFW + OpenGL (inclui alerta sobre o arquivo duplicado `Janela 2.cpp`).

---

## Resumo de Pontuação (`requisitos`)

- **Obrigatórios:** Coerência temática; 1º octante ($x,y,z>0$); Esfera, Cilindro, Cone e Malha; 4+ materiais; 1+ textura; Translação, Rotação (eixo coordenado + eixo arbitrário via mudança de base ou quatérnios) e Escala; Luz Pontual e Ambiente; Câmera (`Eye`, `At`, `Up`, `d`, `xmin/xmax/ymin/ymax`); Projeção Perspectiva (zoom in/out); Sombras; Pick; Imagem por Ray Casting $\ge 500\times500$.
- **Itens de Bônus:**
  - Cisalhamento (`+0.5`)
  - Espelho em relação a plano arbitrário (`+0.5`)
  - Luz Spot (`+1.0`) e Luz Direcional (`+0.5`)
  - Perspectiva com 1, 2 e 3+ pontos de fuga (`+0.5` cada = `+1.5`)
  - Projeção Ortográfica (`+0.5`) e Oblíqua (`+0.5`)
  - Interface Gráfica (`+0.5` a `+1.0`)
  - Criatividade e beleza (`até +1.0`)
