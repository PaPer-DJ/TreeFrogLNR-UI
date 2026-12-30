# TreeFrogLNR-UI

**v0.1.0-beta.4 · Beta pública para SF3500** · [Descarga e instalación](https://github.com/PaPer-DJ/TreeFrogLNR/releases/tag/lnr-v0.1.0-beta.4) · [Guía visual de LaNaveRETRO](https://github.com/PaPer-DJ/TreeFrogLNR#readme)

Este es el menú de [TreeFrogLNR](https://github.com/PaPer-DJ/TreeFrogLNR) de LaNaveRETRO. La rama `lnr` parte de [FrogUI](https://github.com/tzubertowski/FrogUI/tree/77ebbd5da4214b557534388922a4dd416171229f), la revisión usada por TreeFrogUI v2.0.0_g. Para instalar la beta utiliza el paquete del proyecto principal. El menú necesita el lanzador, PicoArch y los recursos de la misma versión.

## Novedades de la beta.4

- **Biblioteca → Volver a la lista** recupera el juego desde el que saliste. Viene activado. **Favoritos primero** ordena tus juegos marcados al principio de la lista si lo activas.
- **Sistema → Registros** ofrece Apagados, Solo errores, Rendimiento y Completo. El valor inicial es Apagados. Las partidas y los estados siguen disponibles. **Sistema → Versión del menú** identifica esta compilación.
- **Partidas → Prioridad arcade** permite comparar Normal y Alta en los núcleos FBA compatibles de CPS1 y Neo Geo en la SF3500. El lanzador y el contador de rendimiento forman parte del [proyecto principal](https://github.com/PaPer-DJ/TreeFrogLNR).
- El indicador LNR comparte la última lectura durante un minuto en la SF3500. Se ocultan las alternativas de fábrica que fallaron al arrancar o dejaron los controles sin respuesta en las pruebas.
- Si la portada indica **REVISAR ARRANQUE** o **REVISAR PICOARCH**, comprueba que copiaste el paquete completo en la raíz y reinicia la consola.

## Pantalla, manuales y partidas

- En **Juegos → Sistemas**, pulsa **Y** o **L2** para alternar entre la lista con vista previa y la rejilla de iconos. Ambos modos de Retrowave conservan el sistema seleccionado. También puedes elegir la vista y el paquete de iconos en **Ajustes → Biblioteca**. Dentro de un sistema, **Y** sigue gestionando los favoritos.
- Las carátulas aprovechan hasta **348 × 330 píxeles** en la SF3500 y **276 × 330** en las pantallas de 640 × 480. Se conserva la proporción. El contador pasa a la cabecera y el título se muestra una sola vez. Las carátulas nuevas mantienen la espera de 500 ms. Los iconos de sistemas en lista esperan 120 ms y comparten la caché con la rejilla.
- **Ajustes → Pantalla y sonido → Indicador de batería** permite elegir entre el icono original de la consola y el indicador LNR. En la SF3500, el modo LNR actualiza la estimación como máximo una vez por minuto. Si el sensor no responde, se conserva el indicador original. **Color por nivel** usa rojo por debajo del 30 %, azul del 30 al 69 % y verde a partir del 70 % o durante la carga. El icono original lo actualiza la consola cuando cambia la carga.
- **Ajustes → Partidas** incluye **Audio del juego** (Estéreo o Mono) y **Formato de pantalla** (Núcleo, 4:3 o 16:9). Con el PicoArch de esta beta, Mono mezcla ambos canales para el altavoz. En GB350, el formato se configura al pausar. La reanudación rápida y el autoguardado con carga automática empiezan desactivados y respetan las preferencias guardadas.
- En la lista de juegos, pulsa **SELECT** sobre una ROM para consultar su manual si lo tienes. Por ejemplo, guarda `BC Racers (USA).pdf` en `roms/32x/media/manuals/` junto a la colección. El menú busca el PDF al abrir las opciones.

## Diseño y carátulas

- Retrowave-LNR presenta la portada, la lista y los ajustes con iconos, ayuda contextual y texto adaptado a 854 × 480 y 640 × 480. Los recursos de Atkinson Hyperlegible Bold, el esquema y el perfil están en el repositorio principal. El español adicional se instala en `frogui/lang/lnr/es_ES.json`.
- En **Ajustes → Biblioteca → Imágenes de juego** se elige Clásico, Cajas, Capturas, Logos o Sin imagen. Cajas es la selección inicial. Para `roms/32x/BC Racers (USA).zip` se busca `BC Racers (USA).png` dentro de `media/boxes`, `media/images` o `media/wheels` del mismo sistema, según la opción. Se conservan `.res` y las rutas anteriores. El selector de Recientes da prioridad a la captura de la partida.
- Una imagen nueva espera **500 ms** desde el último cambio de selección. La caché responde al instante. La cuadrícula da prioridad al juego seleccionado y resuelve como máximo una entrada nueva por fotograma. La caché de miniaturas tiene un presupuesto de 768 KiB. Las ausencias se recuerdan en RAM en la lista actual. El decodificador limita la entrada a 2.097.152 píxeles y 8.192 por lado. Se admite también RGB565 crudo de 250 × 250.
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

El resultado de la compilación es **`out/frogui_libretro.so`**. El binario que figura en la raíz pertenece al proyecto original. No lo instales como beta de TreeFrogLNR.

El compilador incluye la fecha en la pantalla de información. Con el SDK indicado, `SOURCE_DATE_EPOCH=1798588800` fija el 30 de diciembre de 2026 para esta beta.

## Pruebas de desarrollo

Ejecuta `sh tests/lnr_art.sh` con un compilador C nativo para comprobar los límites de 499 y 500 ms, cancelación, rutas, transparencia, errores y expulsión de imágenes de la caché. `python3 tests/test_translations.py` comprueba las claves de reasignación. Ejecuta `sh tests/lnr_manual.sh` para comprobar los PDF por juego y las colecciones anidadas. La prueba `tests/test_render_theme.c` se ejecuta desde `sdcard/frogui` del repositorio principal, donde están los esquemas originales.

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
