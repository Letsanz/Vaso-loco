# Vaso Loco Ultra v2.1 (VST3, Windows 64 bits)

Plataforma de bajo con preamp tipo B7K / Vintage, efectos, cabinas y EQ. Hecho con JUCE 8.

## Contenido
- Preamp: B7K Ultra y Vintage Ultra. Drive, Level, Blend, Master, Attack (3 pos), Grunt (3 pos),
  Bass, Lo Mids (500 Hz / 1 kHz / 250 Hz), Hi Mids (1.5 kHz / 3 kHz / 750 Hz), Treble.
  Pedales Distortion y Bypass con LED.
- Pre efectos: Compressor, Auto-Wah, Octaver, Fuzz.
- Cabinas: 2x10 y 8x10, posición de micro, Tweeter, Sub Kick, Bass Reflex.
- EQ gráfico de 9 bandas + High Pass / Low Pass.
- Post efectos: Chorus (graves centrados) y Delay (con ping-pong).
- Global: Input, Gate, Output, Transpose (-12 a +12 semitonos) y Global Lock (mantiene Input, Gate, Output y Transpose al cambiar de preset).
- 30 presets originales (menú superior y lista de programas del DAW).

## Cómo reemplazar el proyecto en tu GitHub
1. Descomprime este zip.
2. En tu repositorio: Add file > Upload files.
3. Arrastra TODO el contenido (CMakeLists.txt, LEEME.md, carpeta Source, carpeta .github).
   Los archivos con el mismo nombre se reemplazan; Presets.cpp es nuevo.
4. Commit changes. La compilación empieza sola (pestaña Actions, ~10 min).
5. Descarga el artefacto VasoLoco-VST3-Windows y copia "Vaso Loco.vst3" a
   C:\Program Files\Common Files\VST3\
