# Vaso Loco (VST3, Windows 64 bits)

Distorsión de bajo + simulación de gabinete, hecha con JUCE 8.

## Controles
Input · Gate · Gain · Bass · Mids · Treble · Presence · Blend · Level · Output (todas 0–10) + botón CAB.
Doble clic en una perilla = valor por defecto.

## Presets (8, aparecen en el menú del plugin y en la lista de presets del DAW)
Init, Clean Sub, Modern Metal, Grind Rock, Vintage Fuzz, Djent Clank, Slap Punch, DI Raw (sin cab)

## Cómo obtener el .vst3 para Windows (sin instalar nada)
1. Crea un repositorio en GitHub y sube TODO el contenido de esta carpeta (incluida .github).
2. Ve a la pestaña Actions -> "Build Vaso Loco (Windows VST3)" -> Run workflow.
3. Al terminar (~10 min) descarga el artefacto "VasoLoco-VST3-Windows".
4. Copia la carpeta "Vaso Loco.vst3" a:  C:\Program Files\Common Files\VST3\
5. Reaper / Cubase / FL Studio: re-escanea plugins (en FL Studio: Options > Manage plugins > Find installed plugins).

## Compilar en tu PC (opcional)
Requiere Visual Studio 2022 (Desktop C++) y CMake:
    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release --target VasoLoco_VST3
Resultado: build\VasoLoco_artefacts\Release\VST3\Vaso Loco.vst3
