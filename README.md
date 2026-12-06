# Resonanz SSL (VST3)
Simulador de console analógico estilo SSL anos 80 com modelagem física (transformador com histerese, op-amp assimétrico, acoplamento DC), EQ 4 bandas com Q dinâmico, HPF, compressor de bus VCA, oversampling 4x, VU meters vintage, limiter brickwall + soft clipper de segurança e proteção NaN/Inf/denormal na saída.

## Compilar (GitHub)
Envie para um repositório GitHub: o workflow `.github/workflows/build-windows.yml` compila em Windows x64 e publica o `.vst3` em **Actions → Artifacts**.
Copie `Resonanz SSL.vst3` para `C:\Program Files\Common Files\VST3`.

## Local
cmake -B build -G "Visual Studio 17 2022" -A x64 && cmake --build build --config Release
