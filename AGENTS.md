# PaPer-DJ/TreeFrogLNR-UI · Continuidad de desarrollo

- Antes de retomar el trabajo, lee [CONTINUIDAD.md](CONTINUIDAD.md), comprueba el estado local y contrasta la rama y los commits con la versión que se va a probar.
- En este fork la rama de integración de LaNaveRETRO es `lnr`. Las rutas de equipo y ramas de los proyectos originales que figuran más abajo son referencias históricas. Mantén el trabajo en los forks de PaPer-DJ. TreeFrogLNR consume una revisión concreta de este menú. Coordina los cambios de código con la distribución y conserva la referencia publicada cuando solo cambie documentación.
- Al cerrar un hito, actualiza la documentación técnica con los motivos, alternativas descartadas, pruebas, límites y siguiente paso. Distingue el estado de desarrollo de lo publicado y las pruebas físicas de las simulaciones.
- Conserva fuera del repositorio conversaciones, datos privados y registros sin revisar. Mantén `AGENTS.md` y `CONTINUIDAD.md` fuera de las bases, instaladores y actualizaciones. Verifica los archivos finales al empaquetar. Documentar un hito no autoriza a publicar una versión.
- Consulta también [la continuidad de la distribución](https://github.com/PaPer-DJ/TreeFrogLNR/blob/lnr/CONTINUIDAD.md). Si solo cambia documentación, conserva las versiones distribuidas. Para un cambio funcional, verifica los idiomas, las carátulas, la navegación y la compatibilidad con el lanzador y PicoArch antes de integrar la revisión del menú.
- Usa los [pasos de compilación y prueba](README.md) correspondientes a la revisión que se va a probar. Una entrega nueva requiere permiso específico.

## Alcance de las instrucciones heredadas

Las notas de FrogUI que siguen describen el entorno del proyecto de origen. En este fork prevalece el apartado de LaNaveRETRO para ramas, directorios y repositorios de integración. Mantén las precauciones sobre trabajo local, alias, traducciones y comportamiento de la interfaz.

# FrogUI agent instructions

## Canonical checkout and branches

- Canonical source checkout: `/home/tomaszz/sf3000-work/FrogUI`.
- For the FrogUI core used by TreeFrogUI on the R36SX/SF3000 family, integrate
  into `r36sx`. `master` is not that device integration branch.
- Work on the canonical checkout. Do not make duplicate clones or worktrees,
  including under `/tmp`; do not edit a detached submodule copy as the source
  of truth.
- Use at most one feature branch at a time. Rebase it onto the current
  integration branch while preserving tested behavior. Ask for explicit user
  approval before merging into `r36sx`.
- Keep existing system aliases, friendly labels, theme artwork fallbacks,
  translations, and the shared pill animation when integrating UI work. A
  feature branch based on an older snapshot must not replace the current
  integration source wholesale.
- After a FrogUI change is integrated, update the `frogui` gitlink in
  `/home/tomaszz/sf3000-work/sf3000_treefrogui` on TreeFrogUI `main` to that
  exact commit. Do not pin a stale feature branch snapshot.

## Preserve local work

- Inspect status before switching branches or rebasing. Preserve modified,
  untracked, and generated files; never clean or reset them to make a checkout
  tidy. Record any stash used so it can be recovered.
