# Resonanz D-274 v2.0 — VST3 Nativo (C++20 / JUCE)

Instrumento virtual de piano de cauda sintetizado por modelagem física em tempo real, agora com recursos inspirados no Pianoteq 9.

## Novidades da v2.0

- **Polifonia 64 vozes** (antes 24) e **24 parciais por nota** (antes 14), com roubo inteligente da voz mais silenciosa
- **Meio-pedal real**: CC64 contínuo controla quanto os abafadores tocam as cordas
- **Ruído do abafador** ao soltar a tecla e **ruído mecânico do pedal**
- **Curva de velocidade** (toque leve ↔ pesado) e **faixa dinâmica** em dB (20–60)
- **Martelo não-linear**: o feltro endurece com a força do toque
- **Condição do instrumento**: envelhecimento com desafinação por nota e desgaste dos martelos
- **Escala duplex / alíquota**: ressonâncias agudas acima do comprimento útil das cordas
- **Ressonância simpática** ampliada (harmônicos e sub-harmônicos, mais forte com o pedal)
- **7 temperamentos históricos** com tônica selecionável: Igual, Werckmeister III, Kirnberger III, Vallotti, Mesotônico 1/4, Pitagórico, Justo
- **Posição de microfone**: distância (perto/longe com reflexões iniciais e perda de agudos) e largura estéreo por parcial
- **Sala nova**: reverberação de 8 combs + 4 allpass com tamanho de sala e pré-delay
- **Pitch bend** com faixa ajustável (0–12 semitons)
- **Novos instrumentos**: Cravo, Celesta e Vibrafone (com motor de trêmolo), além de Piano, Rhodes, Synth e Pad
- **6 presets novos** (20 no total): Bach Werckmeister III, Concert D-274 Player, Honky-Tonk Saloon, Baroque Harpsichord, Celesta Nutcracker, Vibraphone Motor
- Tampo com 7 modos, filtro DC, medidor de saída e indicador de meio-pedal na interface
- Interface ampliada (1180×660) com 5 seções: Martelo, Cordas, Tampo & Mecânica, Sala & Microfone, Afinação

## Base física

- Cordas rígidas com inarmonicidade de Euler-Bernoulli (\(f_n = n f_0 \sqrt{1 + B n^2}\))
- Curva de afinação esticada de Railsback e A4 ajustável (432–448 Hz)
- Filtro pente do ponto de ataque (\(\alpha = x_h/L\)), batimento de uníssono, 20 teclas agudas sem abafador (MIDI 89+)
- Pedais MIDI: Sustain (CC64, contínuo), Sostenuto (CC66), Una Corda (CC67)

## Compilação automática no GitHub (sem instalar nada)

1. Conecte este projeto ao GitHub (ou faça push para um repositório no GitHub).
2. Abra a aba **Actions** no GitHub e execute ou acompanhe o workflow **Build Resonanz D-274 VST3**.
3. Ao terminar, baixe o arquivo `.zip` correspondente ao seu sistema em **Artifacts**:
   - `Resonanz-D274-VST3-Windows.zip` (`.vst3`)
   - `Resonanz-D274-VST3-macOS.zip` (`.vst3` + `.component` AU)
   - `Resonanz-D274-VST3-Linux.zip` (`.vst3`)
4. Para publicar uma **Release** automática com os binários prontos, crie uma tag `v1.0.0` e envie ao GitHub.

## Onde instalar o arquivo `.vst3` na sua DAW

- **Windows:** `C:\Program Files\Common Files\VST3\`
- **macOS:** `/Library/Audio/Plug-Ins/VST3/` (e `/Library/Audio/Plug-Ins/Components/` para AU)
- **Linux:** `~/.vst3/`

## Compilação local (opcional)

Requer CMake 3.22+ e um compilador C++20 (MSVC, Clang ou GCC). O JUCE 8.0.6 é baixado automaticamente pelo CMake.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```
## Imagem do instrumento (palco)
O centro da interface mostra uma foto do instrumento selecionado (Piano, Rhodes, Synth/Pad, Cravo, Celesta/Vibrafone), com transicao suave. As imagens ficam em `Assets/` e sao embutidas no plugin via `juce_add_binary_data`.
