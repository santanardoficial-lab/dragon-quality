# DRAGON THREE — BY DRAGON
Sintetizador VST3 polifónico (hasta 64 voces), 50 presets de fábrica. C++17 + JUCE 8.

## Opción A: compilar en GitHub (sin instalar nada)
1. Crea un repositorio nuevo y sube TODO el contenido de esta carpeta (incluida `.github`).
2. Si `.github` no se subió: Add file > Create new file, nombre `.github/workflows/build.yml`, y pega su contenido.
3. Pestaña **Actions** > "Compilar DRAGON THREE". Al quedar en verde, abre la ejecución.
4. En **Artifacts** descarga `DRAGON-THREE-Instalador`.

## Opción B: compilar en tu PC
Instala Visual Studio (carga "Desarrollo para el escritorio con C++"), CMake y Git. En la carpeta del proyecto:

    cmake -B build -A x64
    cmake --build build --config Release

Resultado: `build\DragonThree_artefacts\Release\VST3\DRAGON THREE.vst3`

## Instalar en FL Studio
1. Ejecuta el instalador, o copia la carpeta `DRAGON THREE.vst3` a `C:\Program Files\Common Files\VST3\`.
2. FL Studio > Options > Manage plugins > Find installed plugins.
3. Channel Rack > + > DRAGON THREE.

## Controles
- **Frecuencia 1 / 2**: armónico (1 a 16) del oscilador 1 y 2.
- **Modulación**: cantidad de FM del oscilador 2 sobre el 1.
- **Desb**: desplazamiento en semitonos del oscilador 2.
- **Afinación**: afina todo el instrumento. **Octava**: transpone por octavas.
- **Efectos**: pulsa el botón y activa la casilla. El botón queda iluminado.
- **Edit**: osciladores, unison, ruido, intensidad y decay del filtro.
- **Presets**: rueda del ratón para desplazar; estrella para favorito.
- **MIDI**: velocity, pitch bend (±2), CC1, CC7, CC11, CC64, CC71 resonancia, CC72 release, CC73 ataque, CC74 corte, CC75 decay.

Presets de usuario y favoritos: `%APPDATA%\BY DRAGON\DRAGON THREE\`

JUCE se usa bajo AGPLv3 o licencia comercial: revisa https://juce.com antes de vender el plugin.
