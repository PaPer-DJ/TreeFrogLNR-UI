# TreeFrogLNR-UI · Interfaz de la SF3500

**1.0.0** · Versión estable para SF3500 · LaNaveRETRO

> [!IMPORTANT]
> **[Descargar o actualizar TreeFrogLNR →](https://github.com/PaPer-DJ/TreeFrogLNR#descargas)**
>
> En Windows x64, descarga [TreeFrogLNR Installer 0.1.6](https://github.com/PaPer-DJ/TreeFrogLNR/releases/download/lnr-v1.0.0/TreeFrogLNR-Installer-v0.1.6-Windows-x64.zip), extrae el ZIP en el PC y abre **TreeFrogLNR-Installer.exe**. El asistente te ayuda a identificar tu revisión, preparar una tarjeta nueva o actualizar TreeFrogLNR.
>
> Si prefieres instalar a mano en una tarjeta nueva, identifica tu revisión y descarga **una sola CLEAN-Base en formato 7z**. Extrae el archivo en el PC con [7-Zip](https://www.7-zip.org/), copia el contenido de `01_MICROSD` a la raíz y comprueba la tarjeta con `_02_VERIFICAR.html` antes de encender la consola.
>
> Si ya te arranca TreeFrogLNR o TreeFrogUI v2.0.0_g con el perfil SF3500, haz una copia de seguridad de `frogui/settings.txt` y usa el [ZIP de Update](https://github.com/PaPer-DJ/TreeFrogLNR/releases/download/lnr-v1.0.0/TreeFrogLNR-Update-SF3500-v1.0.0.zip) sobre un duplicado de tu instalación. Update restablece los ajustes del menú. [Cómo actualizar sin formatear](https://github.com/PaPer-DJ/TreeFrogLNR/blob/lnr-v1.0.0/docs/lnr/INSTALACION.md#actualizar-sin-empezar-de-cero)

[Identificar mi microSD](https://paper-dj.github.io/TreeFrogLNR/) · [Si no puedo leer la original](https://github.com/PaPer-DJ/TreeFrogLNR/blob/lnr/docs/lnr/INSTALACION.md#si-el-pc-no-reconoce-la-tarjeta) · [Comprobar mis BIOS](https://paper-dj.github.io/TreeFrogLNR/bios/) · [Guía visual](https://github.com/PaPer-DJ/TreeFrogLNR#un-paseo-por-la-consola)

[Guía rápida en PDF](https://raw.githubusercontent.com/PaPer-DJ/TreeFrogLNR/lnr/docs/lnr/TreeFrogLNR-Inicio.pdf) · [Manual completo en PDF](https://raw.githubusercontent.com/PaPer-DJ/TreeFrogLNR/lnr/docs/lnr/TreeFrogLNR-Manual.pdf)

| Selección de juegos | Ajustes del mando |
|:---:|:---:|
| ![Galería con cajas a la derecha](https://raw.githubusercontent.com/PaPer-DJ/TreeFrogLNR/lnr/docs/lnr/img/cajas.png) | ![Intervalo de sondeo rápido](https://raw.githubusercontent.com/PaPer-DJ/TreeFrogLNR/lnr/docs/lnr/img/sondeo.png) |

Estas capturas corresponden a la serie beta. La portada de la versión estable indica **1.0.0**.

## Dónde se desarrolla cada parte

Este repositorio contiene el código del menú, la navegación, las carátulas, la caché, la presentación de los ajustes y sus traducciones. La rama `lnr` parte de [FrogUI](https://github.com/tzubertowski/FrogUI/tree/77ebbd5da4214b557534388922a4dd416171229f), la revisión usada por TreeFrogUI v2.0.0_g.

[TreeFrogLNR](https://github.com/PaPer-DJ/TreeFrogLNR) fija la revisión de este menú en el submódulo `frogui` y la combina con el lanzador, PicoArch, las fuentes y el tema. Por ejemplo, aquí se elige la velocidad de sondeo y en PicoArch se leen los botones. Para que el menú, el lanzador y PicoArch funcionen juntos, utiliza el paquete del proyecto principal. Copiar solo `frogui_libretro.so` podría dejar opciones sin efecto.

La [versión estable 1.0.0](https://github.com/PaPer-DJ/TreeFrogLNR/releases/tag/lnr-v1.0.0) se identifica como `v1.0.0` en **START → Sistema → Versión del menú**. El perfil de la SF3500 arranca en español y utiliza los iconos **Default (Cosy)**. En **Apps** se mantiene el reproductor de música y MP3. Actualizar el menú deja intactos los archivos de aplicaciones anteriores.

## Favoritos y nombres de los juegos

Con **START → Biblioteca → Favoritos primero** activado, verás tus favoritos al principio de cada lista. Es la opción inicial. Cuando pulses **Y** para marcar un juego, el cursor pasará al siguiente de la lista que estabas recorriendo. Así puedes marcar varios seguidos aunque suban al principio. Si marcas el último, el cursor se queda en el último juego sin marcar. Cuando ya están todos marcados, se queda sobre el que acabas de añadir.

Si tu colección ya tiene un `gamelist.xml`, el menú aprovecha sus títulos automáticamente. Por ejemplo, esta entrada de `roms/32x/gamelist.xml` corresponde a un juego de 32X.

```xml
<gameList>
  <game>
    <path>./BC Racers (USA).zip</path>
    <name>BC Racers</name>
  </game>
</gameList>
```

En la lista verás **BC Racers**. Puedes buscar por ese título o por el nombre del archivo. Se mantienen el orden de los archivos, las rutas de lanzamiento, las partidas, los manuales y las carátulas. Si falta un título válido, verás el nombre habitual. En las subcarpetas tiene prioridad su propio catálogo. Si no existe, el menú busca la ruta relativa completa en el catálogo del sistema.

La primera vez que entres en la carpeta, el menú lee el XML local por bloques. Con **START → Biblioteca → Avanzado → Caché de archivos** activada, guarda un índice en `frogui/.cache/`. Al volver comprueba la fecha, el tamaño y pequeñas muestras del XML. Durante el desplazamiento los títulos se consultan en memoria. Si sustituyes un catálogo y se siguen viendo los títulos anteriores, usa **Reconstruir caché** en ese mismo menú y vuelve a entrar en el sistema.

## Qué cambia en la SF3500

- **START → Partidas → Velocidad Sondeo**. Rápida (LNR) consulta los botones de juego y la cruceta cada 4 ms y conserva pulsaciones breves hasta la lectura del núcleo. Clásica (Stock) recupera los 8 ms de TreeFrogUI. Es el intervalo de sondeo de PicoArch. El ritmo del juego y del hardware puede variar.
- **Turbo LNR** está activado de inicio en juegos compatibles de PicoArch. Ajusta la sincronización de audio y las esperas. Es independiente del sondeo. **Núcleo** respeta el formato que comunica el juego. Al elegir 4:3 o 16:9, el lanzador y PicoArch de la misma versión mantienen tu elección al cargar configuraciones antiguas.
- **START → Biblioteca → Ordenar sistemas**. Usa (A) para coger y soltar, la cruceta para mover, START para guardar, (B) para cancelar o (X) para recuperar el orden por familias. **SELECT** en un juego muestra las alternativas del sistema antes de la lista general. Para PlayStation, PCSX4ALL sigue como predeterminado y PCSX ReARMed es la primera alternativa instalada.
- **Avance al reiniciar** empieza en 5 s. Cambia en pasos de 5 s, mantén (X) para minutos o (Y) para horas. Un valor de 0 s desactiva la compensación. Las preferencias anteriores en minutos mayores que cero se conservan.
- **Volver a la lista** recupera tu juego al salir. **Sistema → Registros** arranca en Apagados. Si ves **REVISAR ARRANQUE** o **REVISAR PICOARCH**, [revisa los archivos de Update](https://github.com/PaPer-DJ/TreeFrogLNR/blob/lnr-v1.0.0/docs/lnr/LEEME.txt) y reinicia.

## Pantalla, manuales y partidas

- En **Juegos → Sistemas**, pulsa **Y** o **L2** para alternar entre la lista con vista previa y la rejilla de iconos. Ambos modos de Retrowave conservan el sistema seleccionado. También puedes elegir la vista y el paquete de iconos en **Ajustes → Biblioteca**. Dentro de un sistema, **Y** sigue gestionando los favoritos.
- Las carátulas aprovechan hasta **348 × 330 píxeles** en la SF3500 y **276 × 330** en las pantallas de 640 × 480. Se conserva la proporción. El contador pasa a la cabecera y el título se muestra una sola vez. Los iconos de sistemas en lista esperan 120 ms y comparten la caché con la rejilla.
- **Ajustes → Pantalla y sonido → Indicador de batería** permite elegir entre el icono original de la consola y el indicador LNR. En la SF3500, el modo LNR actualiza la estimación como máximo una vez por minuto. Si el sensor no responde, se conserva el indicador original. **Color por nivel** en la SF3500 usa rojo hasta el 38 % incluido, azul del 39 al 69 % y verde a partir del 70 % o durante la carga. El icono original lo actualiza la consola cuando cambia la carga.
- **Ajustes → Partidas** incluye **Audio del juego** (Estéreo o Mono) y **Formato de pantalla** (Núcleo, 4:3 o 16:9). Con el PicoArch de esta versión, Mono mezcla ambos canales para el altavoz. En GB350, el formato se configura al pausar. La reanudación rápida y el autoguardado con carga automática empiezan desactivados y respetan las preferencias guardadas.
- En la lista de juegos, pulsa **SELECT** sobre una ROM para consultar su manual si lo tienes. Por ejemplo, guarda `BC Racers (USA).pdf` en `roms/32x/media/manuals/` junto a la colección. El menú busca el PDF al abrir las opciones.

## Diseño y carátulas

- Retrowave-LNR presenta la portada, la lista y los ajustes con iconos, ayuda contextual y texto adaptado a 854 × 480 y 640 × 480. Los recursos de Atkinson Hyperlegible Bold, el esquema y el perfil están en el repositorio principal. El español adicional se instala en `frogui/lang/lnr/es_ES.json`.
- En **Ajustes → Biblioteca → Imágenes de juego** se elige Clásico, Cajas, Capturas, Logos o Sin imagen. Cajas es la selección inicial. Para `roms/32x/BC Racers (USA).zip` se busca `BC Racers (USA).png` dentro de `media/boxes`, `media/images` o `media/wheels` del mismo sistema, según la opción. Se conservan `.res` y las rutas anteriores. El selector de Recientes da prioridad a la captura de la partida.
- Si la imagen falta en memoria, la espera es de **250 ms** tras la última selección. En la lista de SF3500 se reservan hasta **2 MiB** para precargar, en pausas de navegación, hasta diez entradas en el sentido de avance y cinco en el inverso. Las miniaturas en memoria se muestran al instante. La cuadrícula da prioridad al juego seleccionado y resuelve como máximo una entrada nueva por fotograma. La caché de miniaturas tiene un presupuesto de 768 KiB. Las ausencias se recuerdan en RAM en la lista actual. El decodificador limita la entrada a 2.097.152 píxeles y 8.192 por lado. Se admite también RGB565 crudo de 250 × 250.
- Las fuentes se reservan al tamaño del archivo. Los alfabetos de respaldo se cargan bajo demanda. Cambiar de diseño conserva las preferencias de reanudación y autoguardado.

## Compilar el menú

Usa Linux x86-64 y el [SDK MIPS sf3000_toolchain_v0.1](https://github.com/game-de-it/sf3000/releases/tag/sf3000_toolchain_v0.1). Desde esta carpeta, con el SDK extraído en la ruta indicada o ajustada a tu equipo, ejecuta lo siguiente.

```bash
git submodule update --init
export SDK="$HOME/sf3000-work/sf3000toolchain/mipsel-buildroot-linux-gnu_sdk-buildroot"
export MIPS="$SDK/opt/ext-toolchain/bin/mips-mti-linux-gnu-"
export SYSROOT="$SDK/mipsel-buildroot-linux-gnu/sysroot"
export OUTDIR="$PWD/out"
export SOURCE_DATE_EPOCH=1798588800
./build_libretro.sh
sha256sum "$OUTDIR/frogui_libretro.so"
```

La compilación requiere Python 3 para validar los textos del menú y entrega **`out/frogui_libretro.so`** junto con **`out/frogui/lang/lnr/es_ES.json`**. Incluye los dos en cada versión, tanto en las instalaciones nuevas como en las actualizaciones. El español de LNR tiene su propia ruta para que puedas recuperar el menú anterior sin perder sus traducciones. El binario que figura en la raíz pertenece al proyecto original.

Para comprobar los idiomas, ejecuta `sh tests/lnr_language.sh`. La prueba simula una tarjeta recién preparada, una actualización que conserva los ajustes y una copia incompleta. En la SF3500, entra en **START → Sistema → Idioma** y pulsa **(A)** para alternar entre español e inglés. La cruceta recorre todos los idiomas. El cambio entre español e inglés se aplica al momento. Otros idiomas pueden reiniciarlo para cargar sus fuentes. PicoArch y el menú usan tablas de traducción independientes.

El compilador incluye la fecha en la pantalla de información. Con el SDK indicado, `SOURCE_DATE_EPOCH=1798588800` fija el 30 de diciembre de 2026 para esta versión.

## Pruebas de desarrollo

El lector de títulos acepta XML local en UTF-8 con rutas relativas. El límite es de 32 MiB de XML, 32.768 registros y 2 MiB para las cadenas de rutas y títulos por catálogo. Si se supera alguno de estos límites o el archivo está dañado, se mantienen los nombres de archivo. El lector descarta las rutas absolutas y las que intentan salir de la carpeta. Nunca abre los archivos mencionados por el XML.

Ejecuta `sh tests/lnr_d10.sh` para comprobar los ajustes de 1.0.0, el orden, la batería, la selección de núcleos, los favoritos y los títulos de `gamelist.xml`. La prueba simula una tarjeta con carpetas anidadas, títulos en UTF-8, cachés dañadas y un catálogo de 10.000 juegos. Comprueba también que mostrar los nombres al recorrer la lista no implica nuevas lecturas de la tarjeta. Usa `sh tests/lnr_art.sh` con un compilador C nativo para comprobar los límites de 249 y 250 ms, cancelación, rutas, transparencia, errores y expulsión de imágenes de la caché. `python3 tests/test_translations.py` comprueba las claves y los marcadores del español frente al inglés. Ejecuta `sh tests/lnr_manual.sh` para comprobar los PDF por juego y las colecciones anidadas. La prueba `tests/test_render_theme.c` se ejecuta desde `sdcard/frogui` del repositorio principal, donde están los esquemas originales.

FrogUI es obra de Tomasz Zubertowski, Desoxyn, Q_ta y demás colaboradores. Esta adaptación mantiene la [licencia de la interfaz](LICENSE) [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/deed.es). Cada dependencia conserva su licencia.

<details>
<summary>Documentación original de FrogUI para SF2000 y GB300</summary>

![FrogUI Logo](res/logo.jpg)

# FrogUI - Minimalistic Launcher for SF2000/GB300 consoles

FrogUI is a libretro-based launcher that provides a simple, clean interface for browsing and launching games on SF2000/GB300 handhelds.

📦 **[Installation Guide](INSTALLATION.md)** - Start here to install FrogUI on your device

⬇️ **[Latest Release](https://github.com/tzubertowski/FrogUI/releases)** - Download the latest version

📖 **[How to Use Guide](HOW_TO_USE.md)** - Complete setup and usage instructions

## Features
- **60+ emulator cores**: Support for Game Boy, GBA, NES, SNES, Genesis, Arcade, and [many more systems](HOW_TO_USE.md#complete-supported-systems-list)
- **Ease of use, no additional scripts required, just drag and drop**: Simple installation and ROM management
- **Hotkeys for Save State, Load and state index change**: Quick access to save states via hotkeys
- **Thumbnails**: Display game preview images in RGB565 format
- **Multiple themes**: Choose a colour scheme and optionally use the animated horizontal system carousel
- **Screenshots**: you can now take screenshots both in games and in the menu

## How It Works

### Directory Navigation
- When you start FrogUI, it shows only the folders in `/mnt/sda1/ROMS`
- Use **D-Pad Up/Down** to select a folder
- Press **A** to enter a folder
- Inside a folder, you'll see both subdirectories and game files
- Press **B** to go back to the parent directory
- Press **Select** to access settings:
  - **Main menu (folders)** + Select = Multicore/FrogUI settings
  - **Inside folder** + Select = Core settings for that system

### Launching Games
- Select a game file and press **A** to launch it directly
- FrogUI automatically determines which core to use based on the folder name
- The game boots immediately with the appropriate emulator

## Hotkeys

### In the launcher (FrogUI)

| Button | Action |
|--------|--------|
| D-Pad | Navigate |
| A | Enter folder / Launch game |
| B | Back |
| Y | Add / remove favourite |

### In-game (SF3000)

| Combo | Action |
|-------|--------|
| SELECT + START | Open emulator menu |
| SELECT + R | Quick save (slot 0) |
| SELECT + L | Quick load (slot 0) |
| SELECT + L1 | Screenshot (.bmp to `screenshots/`) |

## SF3000 Architecture

How the whole stack fits together on SF3000:

```
[boot] icube script (/mnt/sdcard/cubegm/icube)
         │
         └─► picoarch frogui_libretro.so    ← FrogUI runs AS a libretro core
                  │
                  │  user selects ROM
                  │
                  └─► fork()
                         │
                    [parent]          [child]
                    waitpid()         picoarch <game_core.so> <rom>
                    (blocks)               │
                       │             game plays
                       │             user exits
                       │                  │
                    resumes ◄─── child exits
                    FrogUI menu
```

### Why fork+exec?

picoarch holds `/dev/dis` (SF3000 display driver) open. A direct `exec()` would
try to reinit the display on an already-open fd and get a black screen.
`fork()` lets the parent keep `/dev/dis` alive while the child inherits it.
`RETRO_ENVIRONMENT_SHUTDOWN` is silently ignored by picoarch on SF3000, so
`fork+waitpid` is the only clean way to launch a game and return to the menu.

### Input

SF3000 button input comes from `cubevol` — a daemon that writes a bitmask to
shared memory at `/tmp/joy_key`. FrogUI reads it directly via `shmget/shmat`
because picoarch does not route `input_state_cb` to libretro cores on this device.

### sf3000_treefrogui

Separate repo that builds ~57 libretro emulator cores as MIPS32r2 Linux `.so`
files using the SF3000 cross-toolchain. These are the actual emulators picoarch
loads when a game is launched. See
[sf3000_treefrogui/cores.md](https://github.com/tzubertowski/sf3000_treefrogui/blob/master/cores.md)
for the full folder→core mapping table.

### File layout on SD card

```
/mnt/sdcard/
├── cubegm/
│   ├── icube                  ← boot loop (starts cubevol, runs picoarch+frogui)
│   ├── picoarch               ← libretro frontend binary
│   ├── cores/
│   │   ├── frogui_libretro.so ← this launcher
│   │   ├── gpsp_libretro.so   ← GBA emulator (MIPS dynarec)
│   │   └── ... (~57 cores)
│   └── lib/                   ← shared libs for picoarch
├── frogui/
│   └── settings.txt           ← theme + font config
├── FC/                        ← NES ROMs  → fceumm
├── SFC/                       ← SNES ROMs → snes9x2005+
├── GBA/                       ← GBA ROMs  → gpsp
└── ...                        ← other systems
```

## For Developers

🔧 **[Development Guide](DEVELOPMENT.md)** - Building from source, technical details, and contribution guidelines

## License

FrogUI is licensed under [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/). See [LICENSE](LICENSE) for full details.

**Non-Commercial Use Only** - You may not sell FrogUI or bundle it with devices for sale without explicit permission. For commercial licensing inquiries, contact the project maintainers.

## Credits

- Inspired by MinUI's clean interface design
- Built on the SF2000/GB300 multicore framework
- Uses the custom SF2000 filesystem implementation

</details>
