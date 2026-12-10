# Checklist de Prevenção de Vazamentos (CPU + GPU/VRAM) para Sessões de 1 Hora

Use este checklist antes de fechar qualquer PR/milestone que toque OpenGL, GLFW, ImGui, Framebuffer ou cena.

## 1. Auditoria de Código (GPU / VRAM)

- [ ] **Textura do Framebuffer:** `glGenTextures` é chamado **no máximo 1 vez** durante toda a execução do programa.
- [ ] **Upload de Pixels:** O loop principal usa `glTexSubImage2D` (nunca `glTexImage2D` repetido com mesmo tamanho, e nunca `glGenTextures`).
- [ ] **Shaders / VBOs / VAOs:** Se utilizados para o quad fullscreen, são criados uma única vez na inicialização e destruídos via RAII antes de `glfwDestroyWindow`.
- [ ] **Limpeza de Texturas de ImGui:** Nenhum `ImGui::Image` aponta para textura recriada por frame; nenhuma fonte (`ImFontAtlas`) é reconstruída dentro do loop.
- [ ] **VSync Ativo:** `glfwSwapInterval(1)` habilitado para evitar *busy-loop* a milhares de FPS consumindo CPU/GPU desnecessariamente.
- [ ] **Renderização sob Demanda (`dirty flag`):** O Ray Casting na CPU só roda quando há mudança real de estado (`needsRerender == true`), não 60 vezes por segundo parado.

## 2. Auditoria de Código (CPU / RAM)

- [ ] **Zero `new` / `delete` manuais** fora de fábricas com `std::make_unique` / `std::make_shared`.
- [ ] **Reuso do `Framebuffer`:** O `std::vector<uint8_t>` do framebuffer é alocado uma vez e apenas redimensionado quando `width`/`height` mudam.
- [ ] **Cache de Texturas:** Arquivos de textura são lidos do disco uma única vez e compartilhados via referência/ponteiro inteligente (`std::shared_ptr<const Texture>`).
- [ ] **Sem Crescimento Ilimitado de Contêineres:** Nenhum `std::vector` de histórico, eventos, logs ou objetos temporários cresce a cada frame ou clique de Pick.
- [ ] **Threads / OpenMP:** Se usar threads manuais, usar pool fixo ou `std::jthread`/join garantido (nunca criar threads *detached* por frame). Preferir `#pragma omp parallel for schedule(dynamic, 16)`.

## 3. Testes de Estabilidade (Antes da Apresentação)

### 3.1 Build com AddressSanitizer + LeakSanitizer (LSan)
Compilar o binário (ou a suíte de testes *headless*) com:
```bash
g++ -std=c++17 -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer ...
```
Ao fechar a aplicação normalmente (pressionando `ESC` ou fechando a janela), o LeakSanitizer deve reportar **0 bytes vazados** no código da aplicação *(nota: drivers Mesa/OpenGL às vezes exibem vazamentos internos conhecidos; use arquivo de supressão `LSAN_OPTIONS=suppressions=lsan.supp` apenas para bibliotecas do sistema, nunca para seu próprio código)*.

### 3.2 Soak Test de Memória (10–15 minutos contínuos)
1. Inicie a aplicação e monitore o consumo de RSS (`VmRSS`) a cada 5 segundos:
   ```bash
   watch -n 5 "ps -o pid,rss,vsz,%mem,%cpu,comm -p \$(pgrep -f raytracer)"
   ```
2. Durante o teste, execute repetidamente todas as ações da apresentação:
   - Arrastar sliders de câmera (`Eye`, `At`, `Up`, `d`, janela)
   - Alternar entre Perspectiva (1/2/3 pontos de fuga), Ortográfica e Oblíqua
   - Ligar/desligar luzes (Ambiente, Pontual, Spot, Direcional)
   - Clicar em objetos com **Pick** e aplicar transformações (translação, rotação, escala, cisalhamento, espelho)
   - Redimensionar a janela
3. **Critério de Aprovação:** Após o aquecimento inicial (primeiros 10 segundos), `RSS` deve permanecer **estável (platô)**, sem tendência crescente monotônica.
