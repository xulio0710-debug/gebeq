# gebeq

Ecualizador VST3 de cuatro controles (C++/JUCE 8) inspirado en el API 560. No es una emulación certificada ni un producto de API.

## Compilar en Windows
Requisitos: Visual Studio 2022 ("Desarrollo para el escritorio con C++"), CMake 3.22+ y Git.

    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release

Copia la carpeta `build\gebeq_artefacts\Release\VST3\gebeq.vst3` a `C:\Program Files\Common Files\VST3\` y reescanea plugins en tu DAW.

Sin Visual Studio: sube el contenido de esta carpeta (incluida `.github`) a un repositorio de GitHub, abre Actions, ejecuta "Compilar gebeq" y descarga el artefacto.

## DSP
| Control (0 a 12) | dB por paso |
|---|---|
| LOW | 250 Hz -1; 500 Hz -0,3 |
| MID | 500, 1k, 2k Hz +0,3 |
| HIGH | 4k -0,1; 8k +0,4 |
| BRIGTH | 16k +1 |

7 campanas "matched" (Vicanek) en serie, doble precisión, latencia 0, valores continuos. El motor admite negativos (cut y boost simétricos); la interfaz va de 0 a 12 como la imagen.
Cada banda recibe exactamente el valor de la tabla y las curvas se suman, como los faders de un 560. No se compensa el solapamiento, así que la respuesta total en cada centro es mayor que el valor de la banda.

## Curvas
- Medidas en la gráfica "Proportional Q filters of the 560b" de la ficha de API: Q = 0,15 / 0,24 / 0,34 / 0,44 / 0,55 / 0,69 a 2 / 4 / 6 / 8 / 10 / 12 dB. Error de ajuste inferior a 0,1 dB RMS sobre la imagen.
- Supuestos: 5 dB por división (sin rotular); la misma forma en las 7 frecuencias; boost = espejo del cut (así lo indica API); Q a 0 dB extrapolado.
- Es la versión 560b y una sola frecuencia. Cómo interactúan varias bandas en el circuito real no se ha verificado: aquí van en serie.

## Extras (no son parte del 560)
- HPF: Butterworth 12 dB/oct, -3 dB a 70 Hz. Apagado por defecto.
- Auto Gain (activado por defecto): calculado a partir de la curva (ponderación rosa 40 Hz-16 kHz), no del audio; no incluye el HPF. Bloquea GAIN.
- GAIN manual: 0 a +12 dB. No hay limitador.

## Comprobación del DSP
    g++ -std=c++17 -O2 tests/response.cpp -o response && ./response
