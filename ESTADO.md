# Estado del rediseno v1.1

## Modificado
- `Source/Dsp.h` (nuevo), `PluginProcessor.*`: coeficientes sin reservar memoria, suavizado sin clics,
  bloqueo de DC en armonicos, Bypass por banda y ganancia de entrada (parametros nuevos; los de v1.0 no cambian).
- `PluginEditor.*`: interfaz nueva, analizador, medidores, tamano compacto y redimensionable.
- `tests/Tests.cpp`, workflow, instalador (1.1.0; ya no abre permisos de escritura en Common Files\VST3).

## Verificado con pruebas automaticas
Respuesta de cada banda, Q, bypass, armonicos, 22-192 kHz, buffers 1-4096, sin reservas de memoria,
estado y presets v1.0, tamanos de ventana.

## Falta (solo se puede hacer en tu PC)
- Probar en REAPER: instalar, mover puntos, automatizar, guardar/abrir proyecto, medir CPU.
- Comparar el aspecto con tu imagen de referencia.

## Posibles siguientes pasos
- Compensar el volumen de los modos armonicos (cambiaria el sonido de proyectos existentes).
- Oversampling opcional para reducir aliasing en Saturation.
