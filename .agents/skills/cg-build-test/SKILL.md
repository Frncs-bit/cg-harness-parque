---
name: cg-build-test
description: >-
  Procedimento padronizado para compilar o projeto C++ de Computação Gráfica no Linux
  (Manjaro/Arch e Ubuntu), executar testes unitários em GoogleTest, rodar verificações
  com AddressSanitizer/UBSan e gerar renders headless (PPM) para validação rápida.
  Use ao configurar build, compilar, depurar crashes/leaks ou validar mudanças.
---

# Build, Testes Unitários e Validação de Memória

## 1. Perfis de Compilação (`g++` / `Makefile`)

Mantenha três perfis claros no `Makefile` do projeto final:

| Perfil | Flags recomendadas | Uso |
| :--- | :--- | :--- |
| **Debug + Sanitizers** | `-std=c++17 -g -O1 -Wall -Wextra -fsanitize=address,undefined -fno-omit-frame-pointer` | Desenvolvimento diário e detecção imediata de *leaks*, *out-of-bounds* e *UB*. |
| **Release (Apresentação)** | `-std=c++17 -O3 -march=native -fopenmp -DNDEBUG -Wall -Wextra` | Execução rápida na apresentação (OpenMP paraleliza o loop de linhas do Ray Caster). |
| **Testes (Headless)** | `-std=c++17 -g -O1 -Wall -Wextra -fsanitize=address,undefined ... -lgtest -lgtest_main -pthread` | Rodar testes unitários de matemática, interseções e cena **sem** precisar de janela/display. |

## 2. Separação Headless vs GUI

- Mantenha todo o núcleo de Ray Casting (`Vector3`, `Matrix4`, `Quaternion`, `Ray`, `Camera`, `Scene`, `Object`, `Sphere`, `Cylinder`, `Cone`, `Mesh`, `Material`, `Light`, `Renderer`, `Framebuffer`) **independente de GLFW e OpenGL**.
- Adicione um exportador simples para **PPM (P6 ou P3)** no `Framebuffer` (~15 linhas de C++ sem dependências) para gerar imagens de teste $\ge 500\times500$ via linha de comando (útil para validação automatizada e regressão visual).

## 3. Suíte Mínima de Testes Unitários (GoogleTest)

Sempre mantenha testes automatizados para:
1. **Invariante do 1º Octante:** carregar a cena final e validar `bounds.min.x > 0 && bounds.min.y > 0 && bounds.min.z > 0` para todos os objetos.
2. **Interseções:** casos positivos, negativos e tangentes para Esfera, Cilindro (lateral + tampas), Cone (lateral + base) e Malha (triângulos).
3. **Transformações e Normais:**
   - Ortogonalidade de $N_w = (M^{-1})^T N_l$ sob escala não-uniforme e cisalhamento.
   - Idempotência do espelho ($M_{\text{espelho}}^2 = I$).
   - Equivalência de rotação por quatérnio com rotação matricial em X/Y/Z.
4. **Projeções:** verificar que raios ortográficos são paralelos a `-w` e raios oblíquos seguem o ângulo/fator configurado.
5. **Stress Test de Memória (Headless):** renderizar 200 frames consecutivos alterando câmera/transformações sob `-fsanitize=address,undefined` e confirmar **0 leaks**.

## 4. Dependências no Linux

- **Manjaro / Arch Linux:**
  ```bash
  sudo pacman -S gcc make glfw gtest mesa
  ```
- **Ubuntu / Debian (incluindo WSL2 com WSLg):**
  ```bash
  sudo apt update && sudo apt install -y g++ make libglfw3-dev libgl1-mesa-dev libgtest-dev
  ```
- **Bibliotecas *vendored* (`third_party/`):**
  - **Dear ImGui** (núcleo + `imgui_impl_glfw.cpp` + `imgui_impl_opengl3.cpp`) e **`stb_image.h`** (para texturas PNG/JPG) podem ser baixados diretamente para `third_party/` do projeto ou reutilizados de uma pasta compartilhada.

Linkagem típica do executável final no Linux:
```bash
-lglfw -lGL -ldl -lpthread -lm
```
*(adicione `-fopenmp` na compilação e linkagem quando habilitar paralelismo OpenMP).*
