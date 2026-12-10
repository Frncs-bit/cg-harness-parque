---
name: cg-modelagem-cena
description: >-
  Guia de modelagem hierárquica de cenas 3D no Ray Caster usando o padrão Composite
  com RAII (CompositeObject), construção de prefabs em espaço local, posicionamento
  estrito no primeiro octante, integração orgânica das transformações bônus e Pick
  hierárquico. Use ao projetar o cenário, criar objetos compostos reutilizáveis ou
  organizar a hierarquia da cena.
---

# Modelagem de Cena, Objetos Compostos e Prefabs

Use esta skill para estruturar cenas temáticas ricas e organizadas sem poluir o `main.cpp` e sem violar o invariante do primeiro octante nem as regras de RAII.

---

## 1. Padrão `CompositeObject` (RAII + AABB)

Agrupe primitivas relacionadas (ex.: árvore, banco, poste, mesa, fonte) em objetos compostos que herdam de `Object`:

- **Posse exclusiva (zero leak):** armazene sub-componentes em `std::vector<std::unique_ptr<Object>>`. Nunca use `new`/`delete` manuais e garanta `virtual ~Object() = default;`.
- **Transformações sem *baking* destrutivo:** `CompositeObject` possui sua própria `modelMatrix` / `invModelMatrix` / `normalMatrix` (ou propaga a matriz composta para os filhos). Prefira o modelo de espaço local ($M^{-1}$) descrito em `cg-matematica-intersecoes` para que escala não-uniforme, cisalhamento e espelhamento funcionem em qualquer primitiva filha.
- **AABB envoltória obrigatória:** pré-calcule e atualize a `AABB` do grupo sempre que adicionar filhos ou alterar a transformação; em `intersect()`, descarte o grupo imediatamente se o raio não atingir a AABB (ver `cg-aceleracao-performance`).

```cpp
class CompositeObject : public Object {
    std::string name_;
    std::vector<std::unique_ptr<Object>> children_;
    AABB worldBounds_;
public:
    explicit CompositeObject(std::string name) : name_(std::move(name)) {}

    void addChild(std::unique_ptr<Object> child) {
        children_.push_back(std::move(child));
        recomputeBounds();
    }

    bool intersect(const Ray& ray, float tMin, float tMax, HitRecord& hit) const override {
        if (!worldBounds_.intersect(ray, tMin, tMax)) return false;
        bool hitAnything = false;
        float closest = tMax;
        for (const auto& child : children_) {
            if (child->intersect(ray, tMin, closest, hit)) {
                hitAnything = true;
                closest = hit.t;
                hit.rootObject = this; // preserva hit.object (folha) e marca a raiz lógica
            }
        }
        return hitAnything;
    }
};
```

---

## 2. Convenção de Prefabs em Espaço Local

Construa cada objeto composto como uma função factory ou subclasse reutilizável em **espaço local padronizado**:

1. **Base apoiada em $y = 0$** e **centrado em $(0, *, 0)$** no plano $XZ$ (ex.: tronco da árvore nasce em `(0, 0, 0)` e cresce em $+Y$; pernas do banco começam em `y = 0`).
2. **Posicionamento no mundo via composição $T \cdot R \cdot S$:** instancie o prefab quantas vezes precisar na cena aplicando uma única matriz composta (ex.: `trans(15, 0.1f, 12) * rotY(angle) * scale(...)`).
3. **Rotação em torno de pivô local:** ao articular sub-partes de um prefab (ex.: braços de um poste, galhos inclinados), use sempre $T(P_{\text{pivô}}) \cdot R \cdot T(-P_{\text{pivô}})$.

---

## 3. Cenário no Primeiro Octante ($x > 0, y > 0, z > 0$)

Um erro recorrente em cenas com chão e paredes de fundo é usar **planos infinitos** passando por `(0, 0, 0)`, o que viola $x > 0, y > 0, z > 0$ (pois planos infinitos entram nos octantes negativos e tocam a coordenada `0`).

- **Use planos finitos ou placas com espessura:** modele o piso e paredes de fundo como planos limitados (`[minX, maxX] x [minZ, maxZ]` ou discos) ou malhas/paralelepípedos inteiramente contidos em $[x_0, x_1] \times [y_0, y_1] \times [z_0, z_1]$ com $x_0, y_0, z_0 > 0$.
- **Margem positiva de segurança:** posicione o topo do piso em `y = 0.1f` (ou superior) e todos os objetos apoiados em `y >= 0.1f`, garantindo que nenhum vértice nem AABB tenha coordenada $\le 0$ mesmo após rotações, cisalhamento ou espelhamento.

---

## 4. Integração Orgânica das Transformações Bônus

Em vez de objetos isolados apenas para demonstrar transformações, integre-as naturalmente na narrativa visual da cena:

- **Cisalhamento (`+0.5`):** pernas inclinadas de banquetas/mesas, telhados ou toldos inclinados, árvores sob vento.
- **Espelhamento em plano arbitrário (`+0.5`):** duplicação simétrica de elementos orgânicos (árvores, esculturas, bancos ou alas de um ambiente), sempre verificando se a translação final mantém o objeto no 1º octante.
- **Rotação em eixo arbitrário via Quatérnios (Obrigatório):** inclinação de galhos, objetos apoiados em diagonais ou rotação interativa do objeto selecionado via Pick.

---

## 5. Identidade Hierárquica (Pick vs. Auto-Sombra)

- Mantenha dois ponteiros no `HitRecord`:
  - `const Object* object` (primitiva folha atingida — usada para material/textura).
  - `const Object* rootObject` (objeto composto lógico — usado pelo **Pick** para selecionar/mover o objeto inteiro na UI).
- **NÃO pule `rootObject` no cálculo de sombra (`shadow ray`):** componentes de um mesmo objeto composto (ex.: tampo da mesa sobre o pedestal, copa da árvore sobre o tronco, bacia superior da fonte sobre a inferior) **devem** projetar sombra uns nos outros. Evite *shadow acne* deslocando a origem do raio por `P + N * eps` (ver `cg-iluminacao-materiais`).
