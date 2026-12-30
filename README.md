# CYBER ROOM REF

Proyecto C++/JUCE para REAPER en Windows. Incluye el plugin VST3, interfaz vectorial inspirada en la referencia visual y compilación automática con GitHub Actions.

## Qué incluye esta entrega

- Plugin estéreo VST3 con bypass, mezcla, ganancia, EQ de destino, mono, intercambio L/R, crossfeed sencillo, medidores y selector de perfiles.
- Importación básica de parámetros de filtros desde `.txt` o `.csv` con filas `frecuencia,ganancia,Q` (opcionalmente separadas por espacios o tabuladores). No interpreta directamente cualquier exportación de REW ni convierte una curva de respuesta en filtros.
- Aplicación `CyberRoomMeasure.exe`: selección de interfaz, guía de siete posiciones, barridos logarítmicos separados para L/R, captura de micrófono, promedio espacial básico, carga opcional de calibración del micrófono y exportación de doce filtros paramétricos para cargar en el VST3.
- Presets iniciales de EQ para varios audífonos. Se identifican como aproximaciones de arranque; no son perfiles medidos ni calibraciones verificadas. No redistribuimos archivos de AutoEq.
- Workflow de GitHub Actions que compila el VST3 y la aplicación de medición en Windows x64 y publica ambos como artifact.

## Límites técnicos de esta versión

- La medición es una primera implementación: estima magnitud con barrido, promedia siete posiciones y exporta un EQ paramétrico común para L/R. No es un reemplazo de un analizador acústico de laboratorio y no corrige por separado asimetrías de canales.
- El botón de medición dentro del VST3 queda deshabilitado; la captura se hace en `CyberRoomMeasure.exe`, que puede acceder a los dispositivos de entrada/salida fuera del DAW.
- Mixed Phase y Linear Phase todavía no están implementados; el plugin usa filtros IIR y deja esas opciones deshabilitadas. El selector no implica procesamiento FIR ni latencia lineal.
- Translation Check usa filtros EQ sencillos, no simulaciones acústicas de autos, teléfonos o laptops.
- Safe Headroom estima el realce de la curva; no es un limitador de picos ni una garantía contra clipping inter-sample.

Estos límites describen el alcance real de esta entrega.

## Compilar con GitHub Actions

1. Sube el contenido de esta carpeta a la raíz de un repositorio GitHub.
2. Conserva `.github/workflows/build-windows.yml` (GitHub incluye la carpeta oculta al subir con Git).
3. Abre **Actions** y espera a que `Build Windows VST3` termine.
4. Descarga el artifact `CYBER_ROOM_REF-Windows-x64`.
5. Extrae el ZIP. Copia `CyberRoomRef.vst3` a `%CommonProgramFiles%\VST3\` y conserva `CyberRoomMeasure.exe` junto al proyecto.
6. En REAPER, abre Preferences → Plug-ins → VST y vuelve a escanear. Ejecuta `CyberRoomMeasure.exe` para hacer las capturas y guardar un CSV que luego cargas con `LOAD .TXT` en el plugin.

GitHub Actions obtiene JUCE 8.0.4 desde su repositorio durante la configuración, así que el runner requiere acceso de red.

## Compilación local

Requiere Visual Studio 2022 con C++ Desktop, CMake 3.22 o superior y Git.

```powershell
cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target CyberRoomRef_VST3 CyberRoomMeasure
```

## Audífonos y datos

Los nombres de marca y modelo se usan para identificar los presets. Las curvas incluidas son valores de partida escritos en el proyecto; no se presentan como mediciones propias de los modelos. Antes de redistribuir perfiles tomados de terceros, hay que verificar y documentar la licencia de cada fuente.
