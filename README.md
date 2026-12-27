# TreeFrogLNR-UI

**v0.1.0-beta.2 · En pruebas para SF3500**

Este es el menú de [TreeFrogLNR](https://github.com/PaPer-DJ/TreeFrogLNR) de LaNaveRETRO. La rama `lnr` parte de [FrogUI](https://github.com/tzubertowski/FrogUI/tree/77ebbd5da4214b557534388922a4dd416171229f), la revisión usada por TreeFrogUI v2.0.0_g. La beta.1 ha arrancado en una SF3500 física. La beta.2 se ha comprobado en QEMU y está pendiente de probar en la consola.

## Cambios desde la beta.1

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
./build_libretro.sh
sha256sum "$OUTDIR/frogui_libretro.so"
```

El resultado de la compilación es **`out/frogui_libretro.so`**. El binario que figura en la raíz pertenece al proyecto original. No lo instales como beta de TreeFrogLNR.

El compilador incluye la fecha en la pantalla Info. Para reproducir la beta.2 byte por byte en Debian 13 con GCC 6.3.0 del SDK y `libfaketime`, ejecuta la compilación con la fecha original solo para ese proceso.

```bash
env TZ=UTC FAKETIME='@2026-12-27 12:00:00' FAKETIME_DONT_FAKE_MONOTONIC=1 \
    LD_PRELOAD=/usr/lib/x86_64-linux-gnu/faketime/libfaketime.so.1 \
    ./build_libretro.sh
```

El binario de prueba mide 1.485.940 bytes. Su SHA-256 es `26c79947f6289954995aa904a7d0adebc21b5c99a9188ced7eeade70c68580c0`.

## Pruebas de desarrollo

Ejecuta `sh tests/lnr_art.sh` con un compilador C nativo para comprobar los límites de 499 y 500 ms, cancelación, rutas, transparencia, errores y expulsión de imágenes de la caché. `python3 tests/test_translations.py` comprueba las claves de reasignación. La prueba `tests/test_render_theme.c` se ejecuta desde `sdcard/frogui` del repositorio principal, donde están los esquemas originales.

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
