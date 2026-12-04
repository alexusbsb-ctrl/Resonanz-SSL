# Resonanz D-274 — VST3 Nativo (C++20 / JUCE)

Instrumento virtual de piano de cauda acústico sintetizado por modelagem física e matemática em tempo real:

- Cordas rígidas com inarmonicidade de Euler-Bernoulli (\(f_n = n f_0 \sqrt{1 + B n^2}\))
- Curva de afinação esticada de Railsback e referência A4 ajustável (432–448 Hz)
- Impacto não-linear martelo-corda com filtro pente de ponto de ataque (\(\alpha = x_h/L\))
- Batimento de uníssono em tricordes, ressonância simpática e 20 teclas agudas sem abafador (MIDI 89+)
- Tampo harmônico modal em abeto (5 formantes), tampa de cauda e reverberação de sala de concerto
- 3 pedais MIDI: Sustain (CC64), Sostenuto (CC66) e Una Corda (CC67)
- 4 presets acústicos: *Concert D-274*, *Studio M-180*, *Chamber Brillante* e *Feltro Cinema*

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