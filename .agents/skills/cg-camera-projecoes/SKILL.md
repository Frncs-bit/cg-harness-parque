---
name: cg-camera-projecoes
description: >-
  Guia para implementar o sistema de câmera (Eye, At, Up, distância focal d,
  janela xmin/xmax/ymin/ymax), controle de zoom in/out, presets de 1, 2 e 3 pontos
  de fuga e projeções Perspectiva, Ortográfica e Oblíqua no Ray Caster. Use ao
  implementar ou ajustar Camera, Viewport ou presets de apresentação.
---

# Câmera e Projeções no Ray Caster

## 1. Sistema de Coordenadas da Câmera (`Eye`, `At`, `Up`)

Dados `eye` ($E$), `at` ($A$) e `up` ($U_{\text{world}}$ ou ponto acima de `eye` — atenção: o arquivo `requisitos` menciona *"Up point"*, então suporte tanto `upPoint` quanto vetor `up` com conversão clara `upVec = upPoint - eye` ou documente o campo na UI):

```cpp
// Base ortonormal destra (Right-Handed), alinhada ao projeto-base-cpp:
// Câmera olha na direção -w
Vector3 w = (eye - at).normalized();
Vector3 u = upVec.cross(w).normalized();
Vector3 v = w.cross(u).normalized();
```

- **Validação de segurança:** se `eye == at` ou `upVec` for colinear a `w`, proteja contra divisão por zero (use um fallback de `upVec` ou impeça na UI).

---

## 2. Parâmetros Adicionais da Janela (`d`, `xmin`, `xmax`, `ymin`, `ymax`)

O Requisito 2.2 exige explicitamente:
- **Distância focal `d`** ($d > 0$): distância do `eye` ao plano de projeção (localizado em $z_c = -d$ no espaço da câmera).
- **Janela no plano de projeção:** `xmin`, `xmax`, `ymin`, `ymax` (em coordenadas da câmera).

Para um pixel `(px, py)` em uma imagem `width x height` (com `py = 0` no topo):
```cpp
float sx = (px + 0.5f) / static_cast<float>(width);
float sy = (py + 0.5f) / static_cast<float>(height);

float x_c = xmin + sx * (xmax - xmin);
float y_c = ymax - sy * (ymax - ymin); // y cresce para cima na câmera
```

### Zoom In / Zoom Out (Requisito 3.1.1 — Obrigatório)
Existem duas formas equivalentes (ambas podem ser expostas na UI):
- **Zoom In (diminuir campo de visão):** reduzir `(xmax - xmin)` e `(ymax - ymin)` em torno do centro da janela **ou** aumentar a distância focal `d`.
- **Zoom Out (aumentar campo de visão):** aumentar `(xmax - xmin)` e `(ymax - ymin)` **ou** diminuir `d`.

---

## 3. Geração de Raios por Tipo de Projeção

### 3.1 Projeção Perspectiva (Obrigatório)
- Origem do raio: `origin = eye`
- Ponto na janela no mundo: `P_win = eye + u * x_c + v * y_c - w * d`
- Direção: `dir = (P_win - eye).normalized() = (u * x_c + v * y_c - w * d).normalized()`

### 3.2 Projeção Ortográfica (`+0.5`)
- Todos os raios são paralelos à direção de visada `-w`.
- Origem do raio: `origin = eye + u * x_c + v * y_c`
- Direção: `dir = -w`
- *(Dica)* Mantenha `eye` fora da AABB da cena para que nenhum objeto fique atrás do plano de origem dos raios ortográficos.

### 3.3 Projeção Oblíqua (`+0.5`)
Na projeção oblíqua (Cavaleira ou Cabinet), os raios são paralelos entre si, mas **inclinados** em relação ao plano de projeção por um fator $L$ e ângulo $\alpha$ (ex.: Cavaleira: $L = 1.0, \alpha = 45^\circ$; Cabinet: $L = 0.5, \alpha = 45^\circ$ ou $63.4^\circ$):
- Origem do raio: `origin = eye + u * x_c + v * y_c`
- Direção no espaço da câmera:
  $$\mathbf{d}_c = (-L \cos\alpha,\; -L \sin\alpha,\; -1)$$
- Direção no mundo:
  ```cpp
  Vector3 dir = (u * (-L * std::cos(alpha)) + v * (-L * std::sin(alpha)) - w).normalized();
  ```
- Exponha `L` (com presets Cavaleira/Cabinet) e `alpha` na interface gráfica.

---

## 4. Receita para 1, 2 e 3 Pontos de Fuga (`+1.5` total)

Para demonstrar claramente na apresentação (com objetos alinhados aos eixos do mundo $X, Y, Z$ no 1º octante, centrados em torno de $C = (c_x, c_y, c_z)$):

| Configuração | Alinhamento do Plano de Projeção | Como posicionar `Eye` e `At` |
| :--- | :--- | :--- |
| **1 Ponto de Fuga (`+0.5`)** | Paralelo a 2 eixos (ex.: $X$ e $Y$), interceptando apenas $Z$. | `Eye = (cx, cy, cz + dist)`, `At = (cx, cy, cz)`, `Up = (0, 1, 0)`. A direção de visada é estritamente paralela a $-Z$. |
| **2 Pontos de Fuga (`+0.5`)** | Paralelo a 1 eixo (vertical $Y$), interceptando $X$ e $Z$. | `Eye = (cx + dx, cy, cz + dz)` com $dx \ne 0, dz \ne 0$, `At = (cx, cy, cz)` (mesma altura `cy`!), `Up = (0, 1, 0)`. Verticais permanecem paralelas; linhas em $X$ e $Z$ convergem para 2 pontos no horizonte. |
| **3 Pontos de Fuga (`+0.5`)** | Não paralelo a nenhum eixo ($X, Y, Z$ todos interceptam o plano). | `Eye = (cx + dx, cy + dy, cz + dz)` com $dx, dy, dz$ todos não-nulos (ex.: vista de cima ou de baixo em diagonal), `At = (cx, cy, cz)`, `Up = (0, 1, 0)`. |

- **Boas práticas para a apresentação:** crie botões de **Preset** na interface ImGui ("1 Ponto de Fuga", "2 Pontos de Fuga", "3 Pontos de Fuga", "Ortográfica", "Oblíqua Cavaleira", "Oblíqua Cabinet") que atualizam `Eye`, `At`, `Up` e o tipo de projeção em **tempo real** (nunca deixe presets comentados no `main.cpp` exigindo recompilação).

---

## 5. Navegação Interativa Livre (1ª Pessoa)

Além da edição direta de `Eye`, `At` e `Up` na UI, implemente movimentos incrementais para navegar pela cena durante a apresentação:
- **Translação nos eixos locais da câmera:**
  - `moveRight(step)`: `eye += u * step; at += u * step;` (`A` / `D`)
  - `moveUp(step)`: `eye += v * step; at += v * step;` (`Q` / `E`)
  - `moveForward(step)`: `eye += (-w) * step; at += (-w) * step;` (`W` / `S`)
- **Rotação (`yaw`, `pitch`, `roll`) via Quatérnio:** rotacione a base `(u, v, -w)` em torno de `v` (`yaw`, setas Esq/Dir), `u` (`pitch`, setas Cima/Baixo) e `-w` (`roll`, `Z` / `C`), atualizando `at = eye - w * dist` e `up = v`.
- **Re-ortonormalização obrigatória:** após cada rotação incremental, recalcule `w = w.normalized()`, `u = v.cross(w).normalized()`, `v = w.cross(u).normalized()` para impedir deriva numérica (*drift*) ao longo de 1 hora de uso contínuo.

---

## 6. API Obrigatória para Pedidos ao Vivo na Prova (`Camera.h` + CLI)

Para responder instantaneamente quando o professor definir novos parâmetros de câmera e pedir uma nova imagem:
- **Em `Camera.h`:** exponha obrigatoriamente `lookAt(eye, at, up)`, `lookAtUpPoint(eye, at, upPoint)` (que calcula `upVec = upPoint - eye`), `setFocalDistance(float d)`, `setWindow(xmin, xmax, ymin, ymax)`, `setObliqueParams(float L, float alphaRad)`, `setProjection(ProjectionType type, bool resetWindow = true)` e todos os getters correspondentes.
- **Em `main.cpp`:** suporte flags de linha de comando (`--headless <out.ppm>`, `--res <W> <H>`, `--eye`, `--at`, `--up` / `--up-point`, `--d`, `--window`, `--proj`, `--oblique`) permitindo gerar novas imagens sem recompilar, além dos controles equivalentes no painel Dear ImGui.
