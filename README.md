# Harness de Computação Gráfica (UFC 2026.2)

Repositório de suporte ao desenvolvimento assistido por agentes de IA para o trabalho final de **Computação Gráfica** em **C++17**, estruturado com regras permanentes ([AGENTS.md](AGENTS.md)) e skills especializadas em [`.agents/skills/`](.agents/skills/).

Somente `AGENTS.md` e `.agents/skills/` já contêm todas as especificações matemáticas, arquiteturais e de validação necessárias para gerar cenas 3D completas a partir de prompts.

---

## Arquitetura do Projeto Final (Hipótese A)

O harness orienta a geração de projetos com uma **arquitetura híbrida** que atende integralmente aos requisitos do trabalho (em especial **Ray Casting obrigatório $\ge 500\times500$**):

- **Ray Casting na CPU (C++17 + OpenMP):** interseções exatas (Esfera, Cilindro, Cone, Malha e variantes), transformações ($4\times4$, quatérnios, cisalhamento, espelho em plano arbitrário), iluminação de Phong (Ambiente, Pontual, Spot, Direcional), sombras (*shadow rays*), texturas UV, aceleração espacial (AABB/BVH) e projeções (Perspectiva, Ortográfica, Oblíqua).
- **OpenGL + GLFW + Dear ImGui:** exibição eficiente do `Framebuffer` como textura 2D (`glTexSubImage2D`), interface gráfica interativa (bônus de `+0.5` a `+1.0`) e captura de cliques para **Pick hierárquico** — com gerenciamento rigoroso de memória via RAII para suportar sessões contínuas de 1 hora sem vazamentos.

---

## Estrutura do Repositório

```text
harness/
├── AGENTS.md                           # Regras globais e invariantes do trabalho
├── README.md                           # Este arquivo
└── .agents/
    └── skills/                         # Skills modulares para o desenvolvimento assistido
        ├── cg-requisitos-checklist/    # Checklist de requisitos obrigatórios, bônus e 1º octante
        ├── cg-modelagem-cena/          # Composição hierárquica (CompositeObject RAII) e prefabs
        ├── cg-matematica-intersecoes/  # Interseções, matrizes 4x4, quatérnios e normais
        ├── cg-camera-projecoes/        # Câmera (Eye/At/Up/d/janela), zoom, fuga, ortográfica/oblíqua
        ├── cg-iluminacao-materiais/    # Phong, luzes (Ambiente/Pontual/Spot/Direcional), sombras e UV
        ├── cg-aceleracao-performance/  # AABB/BVH, OpenMP thread-safe e preview interativo
        ├── cg-opengl-ui/               # GLFW, OpenGL, Dear ImGui, Pick e zero vazamentos (RAII)
        └── cg-build-test/              # Makefile, GoogleTest, ASan/UBSan e render headless (PPM)
```

*(Pastas opcionais como `material/`, `codigos/` e o arquivo `requisitos` são ignoradas pelo Git e não são necessárias para usar o harness.)*

---

## Pré-requisitos (Linux)

- **Manjaro / Arch Linux:**
  ```bash
  sudo pacman -S gcc make glfw gtest mesa
  ```
- **Ubuntu / Debian (ou WSL2):**
  ```bash
  sudo apt update && sudo apt install -y g++ make libglfw3-dev libgl1-mesa-dev libgtest-dev
  ```

---

## Como Usar

1. Abra esta pasta (`harness/`) no seu agente/IDE de IA (Antigravity, Claude Code, Cursor, Codex, etc.) que suporte `AGENTS.md` e `.agents/skills/`.
2. Peça ao agente para criar uma nova pasta de projeto com o tema desejado. Exemplo de prompt:

   > Crie um projeto em `meu-cenario/` seguindo as regras do `AGENTS.md` e as skills em `.agents/skills/`. O tema será um **observatório astronômico em uma colina à noite**, contendo todos os requisitos obrigatórios e bônus (esfera, cilindro, cone, malha, 4+ materiais, textura, transformações com cisalhamento e espelho, luzes ambiente/pontual/spot/direcional, sombras, projeções perspectiva/ortográfica/oblíqua, presets de 1/2/3 pontos de fuga, Pick hierárquico e interface Dear ImGui). Compile, rode os testes unitários (incluindo validação do 1º octante e ASan/UBSan) e gere um `preview.ppm` para conferirmos o resultado.

3. Itere com prompts de refinamento visual (ajustando iluminação, materiais, proporções ou ângulos de câmera) usando o `preview.ppm` / `preview.png` gerado em modo *headless* ou abrindo o executável interativo.

---

## Resumo de Pontuação

- **Obrigatórios:** Coerência temática; 1º octante ($x,y,z>0$); Esfera, Cilindro, Cone e Malha; 4+ materiais; 1+ textura; Translação, Rotação (eixo coordenado + eixo arbitrário via mudança de base ou quatérnios) e Escala; Luz Pontual e Ambiente; Câmera (`Eye`, `At`, `Up`, `d`, `xmin/xmax/ymin/ymax`); Projeção Perspectiva (zoom in/out); Sombras; Pick; Imagem por Ray Casting $\ge 500\times500$.
- **Itens de Bônus:**
  - Cisalhamento (`+0.5`)
  - Espelho em relação a plano arbitrário (`+0.5`)
  - Luz Spot (`+1.0`) e Luz Direcional (`+0.5`)
  - Perspectiva com 1, 2 e 3+ pontos de fuga (`+0.5` cada = `+1.5`)
  - Projeção Ortográfica (`+0.5`) e Oblíqua (`+0.5`)
  - Interface Gráfica (`+0.5` a `+1.0`)
  - Criatividade e beleza (`até +1.0`)
