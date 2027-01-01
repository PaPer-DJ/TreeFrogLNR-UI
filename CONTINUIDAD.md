# TreeFrogLNR-UI · Cómo continuar el menú

**Último hito documentado, 1.0.0 para SF3500 · 1 de enero de 2027**

El menú organiza la biblioteca, dibuja la interfaz y guarda opciones. Durante las partidas, el lanzador y el emulador aplican buena parte de esas opciones. La prioridad es poder encontrar y lanzar un juego con pocos pasos y conservar la respuesta de los controles incluso con una colección grande.

## Antes de cambiar el código

- La rama de integración de este fork es `lnr`. Revisa `git status --short --branch` y `git log -1 --oneline` y conserva cualquier trabajo local. Desarrolla en la copia de **PaPer-DJ/TreeFrogLNR-UI**. Las rutas y ramas históricas de FrogUI pertenecen al entorno original.
- La [distribución estable](https://github.com/PaPer-DJ/TreeFrogLNR/tree/lnr-v1.0.0) fija el menú en [aafcf182](https://github.com/PaPer-DJ/TreeFrogLNR-UI/commit/aafcf182cf45470a853be9e645b7a4d9e3303e18). Desde ese repositorio, `git ls-tree HEAD frogui` indica qué revisión se integra en la rama que tengas abierta. Un commit de documentación posterior puede dejar intacta esa referencia.
- Para reproducir la 1.0.0 usa la [guía de compilación de la distribución](https://github.com/PaPer-DJ/TreeFrogLNR/blob/lnr-v1.0.0/docs/lnr/COMPILAR.md). El [README de esta interfaz](README.md) explica cómo compilar solo el menú. El binario histórico de la raíz procede del proyecto original. Usa la salida de [build_libretro.sh](build_libretro.sh).
- Si el problema solo se manifiesta dentro del juego, revisa también el [lanzador](https://github.com/PaPer-DJ/TreeFrogLNR/blob/lnr/assets/lnr/zhijack-sf3500.sh) y el [parche de PicoArch](https://github.com/PaPer-DJ/TreeFrogLNR/blob/lnr/patches/picoarch-lnr.patch). Cambiar solo el menú puede dejar ajustes visibles que el resto del sistema no sabe aplicar.

## Decisiones que conviene preservar

### La ruta identifica el juego

Antes, marcar un favorito podía mandar el cursor al principio de una lista de cientos de títulos. Con **Favoritos primero** activado, toma como referencia el siguiente juego de la lista anterior a la reordenación. Si se marca el último, busca el último aún sin marcar. Cuando todos son favoritos, conserva el que se acaba de añadir. Al regresar de una partida interesa recuperar el juego que se lanzó. Son dos comportamientos distintos. Revisa [favoritos](favorites.c) y el [bucle de la interfaz](frogui_libretro.c).

El índice de [gamelist.xml](lnr_gamelist.h) permite mostrar nombres completos en los sistemas arcade. La ruta sigue sirviendo para lanzar la ROM y asociar la partida, el manual y la carátula. Prueba dos archivos con el mismo título y rutas distintas. La búsqueda admite nombre visible y nombre de archivo. El catálogo local de una subcarpeta tiene prioridad. Si falta, se busca la ruta relativa en el catálogo del sistema.

El lector trata el XML local en UTF-8 por bloques. Los límites de la referencia son 32 MiB de XML, 32.768 registros y 2 MiB para cadenas por catálogo. Si el catálogo es inválido o excede el presupuesto, debe seguir siendo posible jugar por nombre de archivo. Rechaza rutas absolutas y salidas de la carpeta. La opción de caché permite conservar un índice en `frogui/.cache/`. Vuelve a comprobar tamaño, fecha y muestras del XML antes de reutilizarlo. Durante el desplazamiento se resuelven los títulos en memoria.

### Qué tiene que aparecer al mover la cruceta

- [Carátulas](lnr_art.c) y [vista](lnr_view.c). Para `roms/32x/BC Racers (USA).zip`, conserva `BC Racers (USA).png` bajo `media/boxes`, `media/images` o `media/wheels`. Respeta también las imágenes antiguas en `.res`. En Recientes tiene prioridad la captura de la partida.
- El retraso inicial de 500 ms se redujo a **250 ms** cuando la imagen falta en memoria. Si está en caché, muéstrala sin reiniciar esa espera. La SF3500 admite hasta **2 MiB** en la lista, con precarga de hasta diez posiciones en la dirección de avance y cinco a la inversa, según el espacio disponible. Recordar una ausencia evita buscarla continuamente durante la navegación.
- La cuadrícula dispone de 768 KiB para miniaturas y prioriza la selección, con una entrada nueva como máximo por fotograma. Los iconos de sistemas en lista esperan 120 ms. No confundas esos presupuestos con la memoria del catálogo XML. Al cambiar las dimensiones de una imagen vuelve a medir el consumo.
- [Orden de sistemas](lnr_order.h) y [editor](lnr_order_editor.inc). Preserva el orden personalizado y la selección al alternar lista y rejilla. En sistemas, Y o L2 cambia la vista. Dentro de la lista de juegos, Y gestiona favoritos.
- [Manuales](lnr_manual.h). Conserva la lectura de PDF con MuPDF y la asociación por nombre de archivo al cambiar los títulos visibles. La retirada de Rockbox de las bases no afecta a esta función.

### Idioma y preferencias en una actualización

Una instalación con una copia incompleta del idioma o ajustes heredados podía quedarse en inglés. Comprueba [es_ES.json](lang/builtin/es_ES.json), genera el archivo completo en `out/frogui/lang/lnr/es_ES.json` y entrega el binario junto a las traducciones. Comprueba por separado la pausa de PicoArch. El [perfil de la distribución](https://github.com/PaPer-DJ/TreeFrogLNR/blob/lnr/sdcard/frogui/settings.txt) recupera el español, Default (Cosy) y Favoritos primero. Mantén la reanudación rápida y el autoguardado con carga automática desactivados de inicio.

Al revisar [el menú de ajustes](lnr_menu.inc), comprueba las ayudas en español y las dos anchuras de referencia, 854 y 640 píxeles. La ayuda debe explicar el resultado del cambio. En la SF3500, el [porcentaje de batería](lnr_battery_minute.h) se actualiza como máximo una vez por minuto para evitar oscilaciones. El rojo hasta el 38 % incluido es un aviso conservador. La cifra sigue siendo una estimación.

### Alcance de las opciones durante el juego

- **Turbo LNR** ajusta sincronización y esperas en PicoArch compatible. **Velocidad Sondeo** controla por separado la lectura de botones a 4 u 8 ms. La opción rápida también retiene pulsaciones breves. Para comparar, cambia una sola de las dos opciones por partida.
- **Mono** mezcla los dos canales para el altavoz. **Estéreo** conserva la separación con auriculares. Comprueba la proporción del núcleo y los modos forzados sobre una configuración heredada. Tanto las preferencias como la implementación del emulador afectan al resultado.
- Al usar SELECT, conserva las alternativas compatibles al principio. Para PlayStation, PCSX4ALL sigue como predeterminado y PCSX ReARMed es la primera alternativa instalada. Evita reintroducir como opciones preferentes núcleos de fábrica que fallaron al arrancar o dejaron el sistema sin controles.

## Pruebas que acotan una regresión

Ejecuta desde la raíz de la interfaz las pruebas relacionadas con el cambio, con el entorno indicado en el [README](README.md).

```sh
sh tests/lnr_language.sh
python3 tests/test_translations.py
sh tests/lnr_art.sh
sh tests/lnr_manual.sh
sh tests/lnr_d10.sh
```

| Si cambia… | Comprobación mínima adicional |
| --- | --- |
| Idioma o tema | En una copia actualizada y en otra limpia, cambiar español → inglés → español, abrir la pausa, reiniciar y comprobar los iconos y las ayudas. |
| Favoritos o catálogo | Marcar varios seguidos, el último y todos. Probar títulos repetidos, subdirectorios, XML inválido y un índice dañado. Verificar la ROM real al volver del juego. |
| Galería | Probar una carátula en memoria, una nueva y una ausente. Cambiar de sentido y de sistema. Comprobar la espera a 249 y 250 ms según el estado de caché. |
| Sonido, sondeo o salida | Repetir el mismo tramo con enemigos sin el contador visible. Contrastar ambos ejecutables de PicoArch según el [plan de pruebas](https://github.com/PaPer-DJ/TreeFrogLNR/blob/lnr/docs/lnr/PRUEBAS.md). |

La RC4 se probó en una SF3500. Las comprobaciones de software de la estable no certifican el comportamiento de cada consola. Al cerrar un cambio, registra la revisión y el entorno probados, el problema, el motivo, los descartes y la siguiente comprobación. Indica si el cambio está integrado en la distribución o solo en este repositorio. Mantén la documentación de desarrollo fuera del contenido que se instala en la tarjeta.
