---
name: cg-matematica-intersecoes
description: >-
  Guia de implementação e validação matemática em C++ para interseções raio-objeto
  (esfera, cilindro, cone, malha triangular), transformações afins 4x4 (translação,
  escala, rotação, cisalhamento, espelho em plano arbitrário), rotação por quatérnios
  e transformação de normais. Use ao escrever ou depurar geometria e interseções.
---

# Matemática, Transformações e Interseções Raio-Objeto

## 1. Estratégia Unificada: Espaço Local vs Espaço do Mundo

Para suportar **todas as transformações** (escala não-uniforme, rotação arbitrária, cisalhamento e espelho) em **qualquer primitiva** (esfera, cilindro, cone, malha) sem reescrever fórmulas de interseção:

1. Cada objeto armazena sua matriz de modelo $M$ (`modelMatrix`) e a inversa $M^{-1}$ (`invModelMatrix`) + transposta da inversa $(M^{-1})^T$ (`normalMatrix`), recalculadas **apenas quando a transformação muda** (nunca dentro do loop de pixels).
2. Ao testar um raio do mundo $R_w(t) = O_w + t \cdot D_w$:
   - Transforme o raio para o espaço local do objeto:
     $$O_l = M^{-1} \cdot (O_w, 1)^T, \qquad D_l = M^{-1} \cdot (D_w, 0)^T$$
   - **NÃO normalize $D_l$** (ou, se normalizar, reescale o $t$ encontrado de volta). Mantendo $D_l$ sem normalizar, o parâmetro $t$ encontrado no espaço local é **idêntico** ao $t$ no espaço do mundo!
   - Calcule o ponto de interseção no mundo: $P_w = O_w + t \cdot D_w$.
   - Transforme a normal local $N_l$ para o mundo usando a matriz de normais (referência opcional em `material/2026_MatrizDeTransformaçãoDosVetoresNormais.pdf`, se presente):
     $$N_w = \text{normalize}\!\left((M^{-1})^T \cdot N_l\right)$$
   - **Cuidado com Espelho (determinante negativo):** se $\det(M) < 0$, a orientação da superfície se inverte; verifique se $N_w \cdot D_w > 0$ e, quando apropriado para objetos fechados atingidos por fora, ajuste o sinal da normal (`if (N_w.dot(D_w) > 0) N_w = -N_w;` ou multiplique por $\text{sign}(\det(M))$ em malhas).
- **Evite o anti-padrão de transformação *baked*:** não aplique `M` diretamente em atributos geométricos (`centro = M * centro`, `eixo = M * eixo`), pois isso quebra escala não-uniforme e cisalhamento em esferas/cilindros/cones e costuma gerar bugs ao esquecer de recalcular matrizes auxiliares ou inverter normais corretamente. Use sempre o fluxo via `invModelMatrix`.

---

## 2. Interseções no Espaço Local (Canônico)

Sempre aceite interseções somente no intervalo `tMin <= t <= tMax` (com `eps = 1e-4f`).

### 2.1 Esfera Canônica (centro $(0,0,0)$, raio $R=1$)
- Equação: $\|O + tD\|^2 = 1 \implies a t^2 + 2 b t + c = 0$, com $a = D\cdot D$, $b = O\cdot D$, $c = O\cdot O - 1$.
- Discriminante $\Delta = b^2 - ac$. Se $\Delta < 0$, sem interseção.
- Teste $t_1 = (-b - \sqrt{\Delta})/a$ e depois $t_2 = (-b + \sqrt{\Delta})/a$.
- Normal local: $N_l = P_l$ (já unitária se $R=1$).

### 2.2 Cilindro Canônico (eixo $Y$, $y \in [0, H]$, raio $R=1$)
Teste **três** partes e fique com o menor $t$ válido:
1. **Superfície lateral:** projete no plano $XZ$:
   - $a = D_x^2 + D_z^2$, $b = O_x D_x + O_z D_z$, $c = O_x^2 + O_z^2 - R^2$.
   - Para cada raiz válida $t$, verifique se $y = O_y + t D_y \in [0, H]$.
   - Normal local: $(P_x, 0, P_z) / R$.
2. **Tampa inferior ($y = 0$):** se $|D_y| > \epsilon$, $t = -O_y / D_y$; válido se $P_x^2 + P_z^2 \le R^2$. Normal: $(0, -1, 0)$.
3. **Tampa superior ($y = H$):** se $|D_y| > \epsilon$, $t = (H - O_y) / D_y$; válido se $P_x^2 + P_z^2 \le R^2$. Normal: $(0, +1, 0)$.

### 2.3 Cone Canônico (base em $y = 0$ com raio $R$, vértice em $(0, H, 0)$)
Seja $k = R / H$ (então $x^2 + z^2 = k^2 (H - y)^2$):
1. **Superfície lateral:** seja $y' = O_y - H$.
   - $a = D_x^2 + D_z^2 - k^2 D_y^2$
   - $b = O_x D_x + O_z D_z - k^2 y' D_y$
   - $c = O_x^2 + O_z^2 - k^2 (y')^2$
   - Resolva $a t^2 + 2 b t + c = 0$ (trate o caso degenerado $|a| < \epsilon \implies t = -c/(2b)$).
   - Valide $y = O_y + t D_y \in [0, H]$.
   - Normal local: $\text{normalize}(P_x,\; k \sqrt{P_x^2 + P_z^2},\; P_z)$.
2. **Base circular ($y = 0$):** se $|D_y| > \epsilon$, $t = -O_y / D_y$; válido se $P_x^2 + P_z^2 \le R^2$. Normal: $(0, -1, 0)$.

### 2.4 Malha Triangular (Triângulo $V_0, V_1, V_2$)
- Use **Möller–Trumbore** ou interseção raio-plano + coordenadas baricêntricas (referência opcional em `material/Microsoft Word - 2022_ValidacaoIntersecaoPontoFaceTriangular.docx - 2022_ValidacaoIntersecaoPontoFaceTriangular.pdf`, se presente).
- Envolva cada malha em uma **AABB (Bounding Box)** local para descartar rapidamente raios que não interceptam a caixa antes de iterar pelos triângulos.
- Normal da face: $\text{normalize}((V_1 - V_0) \times (V_2 - V_0))$ (ou interpolação baricêntrica das normais dos vértices para *smooth shading*).

### 2.5 Primitivas Paramétricas Estendidas (Opcional, no Espaço Local)
Estas extensões multiplicam a qualidade visual de objetos compostos (bacias, aros, rodas, luminárias, tabuleiros) mantendo compatibilidade total com `invModelMatrix`:
- **Cilindro Oco (Anelar, $0 < R_{\text{int}} < R_{\text{ext}}$):** teste a lateral externa ($R_{\text{ext}}$, normal para fora), a lateral interna ($R_{\text{int}}$, normal apontando para o eixo: $-(P_x, 0, P_z)/R_{\text{int}}$) e as tampas anelares ($R_{\text{int}}^2 \le P_x^2 + P_z^2 \le R_{\text{ext}}^2$).
- **Cone Truncado (*Frustum*, corte em $y \in [0, H_{\text{cut}}]$, $H_{\text{cut}} < H$):** restrinja a lateral a $y \in [0, H_{\text{cut}}]$ e adicione tampa superior opcional em $y = H_{\text{cut}}$ com raio $R_{\text{top}} = R(1 - H_{\text{cut}} / H)$ e normal $(0, +1, 0)$.
- **Semiesfera / Esfera Cortada:** teste ambas as raízes $t_1$ e $t_2$ descartando pontos com $P_y < 0$ (cúpula) ou $P_y > 0$ (bacia/tigela); se o raio atingir a face interna ($N_l \cdot D_l > 0$), inverta $N_l = -N_l$.
- **Plano Finito (em $y = 0$, normal $(0, +1, 0)$):** aceite o ponto $P_l$ apenas se estiver dentro do disco ($P_x^2 + P_z^2 \le R^2$) ou do retângulo ($P_x \in [x_{\min}, x_{\max}] \land P_z \in [z_{\min}, z_{\max}]$).
- **Elipsoide:** não exige classe dedicada — use a **Esfera Canônica** com matriz de escala não-uniforme `scale(rx, ry, rz)` via $M^{-1}$.

---

## 3. Matrizes de Transformação $4\times4$ e Quatérnios

### 3.1 Cisalhamento (Shear — `+0.5`)
Exemplo de cisalhamento em $X$ proporcional a $Y$ ($s_{xy}$) e $Z$ ($s_{xz}$):
$$
S = \begin{bmatrix}
1 & s_{xy} & s_{xz} & 0 \\
s_{yx} & 1 & s_{yz} & 0 \\
s_{zx} & s_{zy} & 1 & 0 \\
0 & 0 & 0 & 1
\end{bmatrix}
$$

### 3.2 Espelho em Relação a um Plano Arbitrário (`+0.5`)
Dado um plano passando por um ponto $P_0$ com normal unitária $\mathbf{n} = (n_x, n_y, n_z)$:
1. Translade para a origem: $T(-P_0)$.
2. Aplique a matriz de Householder (reflexão na origem):
   $$H(\mathbf{n}) = I - 2\,\mathbf{n}\mathbf{n}^T = \begin{bmatrix} 1-2n_x^2 & -2n_xn_y & -2n_xn_z & 0 \\ -2n_xn_y & 1-2n_y^2 & -2n_yn_z & 0 \\ -2n_xn_z & -2n_yn_z & 1-2n_z^2 & 0 \\ 0 & 0 & 0 & 1 \end{bmatrix}$$
3. Translade de volta: $T(P_0)$.
4. Matriz final: $M_{\text{espelho}} = T(P_0) \cdot H(\mathbf{n}) \cdot T(-P_0)$.

### 3.3 Rotação em Eixo Arbitrário via Quatérnios (Obrigatório)
Para rotacionar um ponto em torno de um eixo unitário $\mathbf{u}$ passando por $P_0$ por um ângulo $\theta$:
- Construa o quatérnio unitário $q = \left(\cos\frac{\theta}{2},\; \mathbf{u}\sin\frac{\theta}{2}\right)$ (referência opcional em `material/Microsoft Word - 2019_04_RotationUsingQuaternions.docx - 2019_04_RotationUsingQuaternions.pdf`, se presente).
- Converta $q = (w, x, y, z)$ para a matriz $4\times4$ de rotação $R(q)$ e componha:
  $$M_{\text{rot}} = T(P_0) \cdot R(q) \cdot T(-P_0)$$
- O mesmo padrão $T(P_0) \cdot M_{\text{local}} \cdot T(-P_0)$ aplica-se a qualquer rotação, escala ou cisalhamento em torno de um pivô arbitrário $P_0$ (ex.: articulação de hastes e galhos).

---

## 4. Verificação Obrigatória (Testes Unitários)

Antes de considerar qualquer primitiva ou transformação concluída, crie testes GoogleTest cobrindo:
- Raio acertando centro, borda tangente e errando Esfera, Cilindro (lateral + tampas), Cone (lateral + base) e Triângulo.
- Ortogonalidade da normal transformada: para dois vetores tangentes transformados $M\mathbf{t}_1, M\mathbf{t}_2$, confirmar $N_w \cdot (M\mathbf{t}_i) \approx 0$ mesmo sob escala não-uniforme e cisalhamento.
- Espelho aplicado duas vezes retorna à identidade ($M_{\text{espelho}}^2 = I$).
- Rotação por quatérnio em torno de eixo coordenado coincide com a matriz clássica $R_x, R_y, R_z$.
