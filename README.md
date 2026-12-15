# La Pauta HarmoniEQ

Ecualizador VST3 de seis bandas con procesamiento armonico. JUCE 8 + CMake, Windows 64 bits.

## Funciones
- Seis bandas peak: Freq, Gain, Q, Bypass; modo Off / Harmonic / Exciter / Saturation con Amount y Mix.
- Entrada y salida con medidores.
- Analizador FFT de la salida (4096 puntos, 15 FPS), curva real de los filtros y seis puntos.
- Ventana compacta 380 x 380 (unos 10 x 10 cm al 100 % de escala de Windows), redimensionable; recuerda el tamano en el proyecto.
- Dibujo por software (sin GPU). El audio no reserva memoria ni usa mutex.

## Uso del grafico
- Arrastrar un punto: frecuencia y ganancia. Rueda: Q. Doble clic: ganancia a 0. Clic derecho: bypass.
- Linea blanca: ecualizador. Linea ambar: realce adicional de los modos armonicos con senal baja.

## Compilar
```powershell
cmake -S . -B build -A x64 -DHQ_BUILD_TESTS=ON
cmake --build build --config Release --target LaPautaHarmoniEQ_VST3 HarmoniEQTests
build\HarmoniEQTests_artefacts\Release\HarmoniEQTests.exe capturas
```

GitHub Actions compila, ejecuta las pruebas, valida con pluginval, crea el instalador y publica el ZIP
`La-Pauta-HarmoniEQ-Windows-Release`.
