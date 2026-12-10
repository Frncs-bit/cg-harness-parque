---
name: cg-aceleracao-performance
description: >-
  Guia de otimização e aceleração espacial para o CPU Ray Caster em C++17:
  caixas envoltórias (AABB slab method) em malhas e objetos compostos, BVH,
  paralelismo seguro com OpenMP, early-exit em shadow rays e modo preview
  interativo. Use ao otimizar tempo de renderização, implementar AABB/BVH ou
  paralelizar o Renderer.
---

# Aceleração Espacial e Performance no CPU Ray Caster

Cenas ricas (~150–300 primitivas + múltiplas luzes pontuais/spot/direcional) em $\ge 500\times500$ pixels exigem aceleração espacial e paralelismo para manter navegação interativa fluida durante a apresentação de 1 hora.

---

## 1. AABB (*Slab Method*) em Múltiplos Níveis

Aplique caixas envoltórias alinhadas aos eixos (`AABB`) em **três níveis**:

1. **Por `Mesh`:** descarte raios que não interceptam a AABB da malha antes de testar seus triângulos.
2. **Por `CompositeObject`:** descarte todo o grupo composto (ex.: 20 primitivas de um carrinho ou árvore) em $O(1)$ antes de testar os filhos.
3. **BVH na `Scene` (recomendado quando houver > 15 objetos):** árvore binária de AABBs construída uma vez ao carregar a cena (e reconstruída/atualizada apenas quando um objeto é transformado na UI).

### Implementação rápida do *Slab Method*
```cpp
struct AABB {
    Vector3 min{ 1e30f,  1e30f,  1e30f};
    Vector3 max{-1e30f, -1e30f, -1e30f};

    bool intersect(const Ray& r, float tMin, float tMax) const {
        for (int axis = 0; axis < 3; ++axis) {
            float invD = 1.0f / r.dir[axis];
            float t0 = (min[axis] - r.origin[axis]) * invD;
            float t1 = (max[axis] - r.origin[axis]) * invD;
            if (invD < 0.0f) std::swap(t0, t1);
            tMin = t0 > tMin ? t0 : tMin;
            tMax = t1 < tMax ? t1 : tMax;
            if (tMax < tMin) return false;
        }
        return true;
    }
};
```
- **Atenção a objetos transformados:** ao computar a AABB no mundo de um objeto com `modelMatrix` $M$, transforme os **8 cantos** da AABB local por $M$ e tire o `min`/`max` resultante (garante precisão sob rotação, escala, cisalhamento e espelhamento).
- **Atenção a faces finas / planos alinhados aos eixos:** adicione um padding mínimo (`1e-4f`) quando `min[axis] == max[axis]` para evitar caixas degeneradas de espessura zero.

---

## 2. Paralelismo Seguro com OpenMP

Use OpenMP no loop principal do `Renderer::render()` (habilitado no perfil Release com `-fopenmp`):

```cpp
const Camera camSnapshot = camera; // cópia imutável antes da região paralela

#pragma omp parallel for schedule(dynamic, 4)
for (int py = 0; py < height; ++py) {
    for (int px = 0; px < width; ++px) {
        Ray ray = camSnapshot.generateRay(px, py, width, height);
        Color c = traceRay(scene, ray);
        fb.setPixel(px, py, c); // escrita exclusiva no índice (py * width + px)
    }
}
```

### Regras de *Thread-Safety* Obrigatórias
- **Zero mutação durante o render:** `Scene::closestHit`, `Scene::anyHit`, `Object::intersect`, `Texture::sample` e `Light::evaluate` devem ser estritamente `const` e não escrever em nenhum membro da classe ou variável estática/global.
- **Schedule `dynamic`:** pixels que atingem o céu/fundo terminam muito mais rápido do que pixels que atingem objetos complexos; `schedule(dynamic, 4)` balanceia a carga entre os núcleos da CPU.
- **Zero alocação dentro do loop de pixels:** não crie `std::vector`, `std::string` ou `std::shared_ptr` por pixel; use apenas structs pequenas na stack (`Ray`, `HitRecord`, `Color`).

---

## 3. Otimização de *Shadow Rays*

Em cenas com muitas luzes (ex.: 1 sol + 1 pontual + 6 spots), shadow rays dominam o tempo de CPU:

1. **Ordem de descarte antes de lançar o raio:**
   - Se `N.dot(L) <= 0.0f`, pule imediatamente (superfície de costas para a luz).
   - Para `SpotLight`, verifique se o ponto está dentro do cone (`cosGamma >= cosCutoff`) **antes** de lançar o shadow ray.
2. **Use `anyHit()` em vez de `closestHit()`:** retorne `true` na primeira interseção encontrada em `(eps, tMax)` sem ordenar nem calcular normais/UVs.

---

## 4. Modo Preview Interativo (Opcional para UI)

Para manter 30–60 FPS aparentes enquanto o usuário arrasta sliders do ImGui ou navega com `WASD`:

- Mantenha um buffer reutilizável ou fator de escala de render (`renderScale = 0.5f` durante interação ativa -> ex.: `250x250`, e `1.0f` -> $\ge 500\times500$ assim que o usuário soltar o controle ou após ~150 ms de inatividade).
- A textura OpenGL (`GLTexture2D`) faz upscale automático na tela com `GL_LINEAR` sem alocar novos recursos se o framebuffer final for preenchido em blocos ou se a textura for redimensionada apenas entre 2 tamanhos fixos (ou ainda mais simples: preencher blocos $2\times2$ no mesmo `Framebuffer` de tamanho fixo `W x H`, garantindo **zero** realocação de memória CPU ou GPU!).
