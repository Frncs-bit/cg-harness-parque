---
name: cg-iluminacao-materiais
description: >-
  Guia de implementação do modelo de iluminação de Phong, fontes luminosas
  (Ambiente, Pontual, Spot e Direcional), cálculo de sombras via shadow rays,
  materiais distintos e mapeamento UV/texturas no Ray Caster. Use ao implementar
  ou depurar shading, luzes, sombras ou texturas.
---

# Iluminação, Sombras, Materiais e Texturas

## 1. Modelo de Iluminação (Phong)

Para um ponto de interseção $P$ com normal unitária $N$ e vetor de visão $V = \text{normalize}(-D)$:

$$I = k_a \odot I_{\text{amb}} + \sum_{l \in \text{LuzesAtivas}} f_{\text{sombra}}(l) \cdot f_{\text{spot/aten}}(l) \cdot \left[ (k_d^{\text{eff}} \odot I_l)\max(0, N \cdot L) + (k_s \odot I_l)\max(0, R \cdot V)^m \right]$$

Onde:
- $R = 2(N \cdot L)N - L$ (vetor de reflexão).
- $k_d^{\text{eff}}$ é o $k_d$ do material (ou multiplicado/substituído pela cor da textura amostrada em $(u, v)$ quando o objeto possui textura).
- Ao final, faça `clamp(0.0f, 1.0f)` em cada canal RGB.

---

## 2. Tipos de Fontes Luminosas

| Tipo | Requisito | Vetor $L$ | Distância para Shadow Ray (`tMax`) | Fator Extra |
| :--- | :--- | :--- | :--- | :--- |
| **Ambiente** | Obrigatório | — | Sem sombra | $k_a \odot I_{\text{amb}}$ |
| **Pontual** | Obrigatório | $\text{normalize}(P_{\text{luz}} - P)$ | $\|P_{\text{luz}} - P\| - \epsilon$ | Atenuação opcional $1/(c_0 + c_1 d + c_2 d^2)$ |
| **Direcional** | Bônus (`+0.5`) | $\text{normalize}(-\mathbf{d}_{\text{luz}})$ | $+\infty$ | Constante (luz paralela, ex.: Sol) |
| **Spot** | Bônus (`+1.0`) | $\text{normalize}(P_{\text{luz}} - P)$ | $\|P_{\text{luz}} - P\| - \epsilon$ | Se $\cos\gamma = (-L) \cdot \mathbf{d}_{\text{spot}} < \cos\theta_{\max} \implies 0$; senão $(\cos\gamma)^e$ |

- Exponha na interface ImGui checkboxes para **ligar/desligar** cada luz individualmente durante a apresentação (facilita demonstrar cada fonte luminosa isoladamente).

---

## 3. Sombras (*Shadow Rays* — Obrigatório)

- Origem do raio de sombra deslocada ao longo da normal para evitar *shadow acne*:
  ```cpp
  Ray shadowRay(hit.point + N * EPS, L);
  ```
- **Otimização (`anyHit`):** para shadow rays não precisamos da interseção mais próxima — retorne `true` assim que **qualquer** objeto interceptar o raio em `[EPS, tMax]`.
- Se `N.dot(L) <= 0.0f`, o ponto já está do lado oposto à luz — pule o teste de shadow ray diretamente.
- **Auto-sombra em objetos compostos:** nunca pule todo o `rootObject` (`CompositeObject`) ao testar shadow rays — componentes de um mesmo objeto composto (ex.: tampo sobre base, bacia superior sobre inferior) devem projetar sombra uns nos outros. Confie no deslocamento `hit.point + N * EPS`.

---

## 4. Materiais (Mínimo 4) e Textura (Mínimo 1)

### 4.1 Materiais Distintos
Crie pelo menos 4 presets bem diferenciados visualmente (ex.: madeira fosca, metal polido com `shininess` alto, cerâmica/vidro colorido, pedra/concreto difuso).

### 4.2 Mapeamento UV e Texturas
- **Esfera (local):** $u = 0.5 + \frac{\text{atan2}(P_z, P_x)}{2\pi}$, $v = 0.5 - \frac{\arcsin(\text{clamp}(P_y, -1, 1))}{\pi}$.
- **Cilindro (local, $y \in [0, H]$):** $u = 0.5 + \frac{\text{atan2}(P_z, P_x)}{2\pi}$, $v = 1 - P_y / H$.
- **Cone (local, $y \in [0, H]$):** $u = 0.5 + \frac{\text{atan2}(P_z, P_x)}{2\pi}$, $v = 1 - P_y / H$.
- **Malha:** interpolar $(u, v)$ dos 3 vértices usando coordenadas baricêntricas $(\alpha, \beta, \gamma)$.
- **Plano Finito com *Tiling* (pisos, paredes, água, tabuleiros):** projete $(P_l - P_0)$ na base ortonormal local $(U, V)$ do plano e aplique repetição periódica:
  ```cpp
  float u = std::fmod(coordU * textureScale, 1.0f); if (u < 0.0f) u += 1.0f;
  float v = std::fmod(coordV * textureScale, 1.0f); if (v < 0.0f) v += 1.0f;
  int px = std::clamp(static_cast<int>(u * texW), 0, texW - 1);
  int py = std::clamp(static_cast<int>((1.0f - v) * texH), 0, texH - 1);
  ```
  *(Use sempre `std::clamp` em `px` e `py` para evitar leitura fora dos limites quando `u == 1.0f` ou `v == 0.0f`.)*
- **Carregamento seguro (zero leak):** carregue cada textura **uma única vez** na inicialização em um `TextureCache` (encapsulando `stbi_load` + `stbi_image_free` em RAII e copiando para `std::vector<uint8_t>`). Nunca recarregue a mesma imagem do disco em cada instância de objeto nem dentro do loop de renderização.

### 4.3 Armadilhas Comuns de Shading com Textura
- **Não zere `k_a` em objetos texturizados:** inicialize `k_a` com valores válidos (ex.: `0.2` ou proporcional à textura) para que áreas fora de luz direta não fiquem totalmente pretas.
- **Mantenha `k_s` independente da textura:** a cor amostrada da textura deve modular `k_d` (e opcionalmente `k_a`), mas **não** sobrescrever `k_s` — caso contrário o brilho especular perde realismo em materiais dielétricos (madeira envernizada, água, cerâmica).
