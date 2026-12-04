---
created: 2026-12-02
last_updated: 2026-12-04
---

# diapason — state

Qué es verdad ahora.

## Project

diapason: afinador estroboscópico de precisión, plugin VST3, CLAP y LV2 (AU en macOS) y aplicación independiente, con JUCE 9. Libre (AGPLv3) y gratuito. Sale de un laboratorio local, no publicado, donde se construyó también una versión Rust y el banco de pruebas que mide el núcleo; aquí solo vive la versión que se publica.

## Status

**Fase:** draft. Repo público; releases v0.1.0 y v0.1.1 publicadas el 2026-12-02 (instalador y zip, compilados por `release.yml`). v0.1.1 lleva todo lo que sigue; sus dos archivos se descargan sin cuenta, con versión 0.1.1 e icono, y el zip trae los cuatro formatos y las 27 licencias. Instalador de la 0.1.1 probado por mykl: bien. Tras la 0.1.0, el instalador deja elegir entre carpetas estándar y carpetas propias para los plugins (recordadas en la actualización), y la licencia se muestra sin pedir aceptarla. Icono: la joya encendida de la fila de afinado sobre el vinilo negro, dibujada por `tools/icon.py` con la geometría de `drawPilot`; lo llevan el `.exe` (`ICON_BIG`), el instalador y la entrada de desinstalación. Ventana: el editor acepta cualquier tamaño que le dé el programa; el aparato se escala a su proporción y se centra, y el panel llena el resto (antes REAPER pintaba de blanco el hueco cuando su ancho mínimo superaba el del editor). El asa de redimensionar de JUCE no se dibuja: en Lit el tornillo de la esquina es el asa, en Dark y Light dos trazos. Capturas de la guía rehechas.

- Código: núcleo de medida (`core/`, sin JUCE, con su test) y plugin (`plugin/`), copiados de `impls/juce` del laboratorio el 2026-12-02. Cambios respecto al laboratorio: comentarios sin referencias a él; preferencias en `$XDG_CONFIG_HOME` o `~/.config/diapason/` en Linux; AU en macOS; JUCE y clap-juce-extensions descargados por CMake y fijados a commit
- Documentación: README en inglés según el canon; guía en `docs/guide/` en inglés y español, con capturas hechas por script (`.archive/diapason-v0/impls/juce/tools/daw/capture_guide.py`, local y sin publicar; apunta aún a una ruta del entorno de pruebas que ya no existe)
- Copia de REAPER para probarlo a mano: `local/reaper-diapason` (ignorada por git: lleva grabaciones de terceros), con sus lanzadores y `LEEME.txt`. Aquí desde el 2026-12-04
- Distribución: `installer/package.ps1` empaqueta el zip y el instalador (Inno Setup, `installer/diapason.iss`). `ci.yml` compila y pasa el test en Windows, macOS y Linux, y en Windows empaqueta y guarda el resultado como artefacto. `release.yml`, con una etiqueta `vX.Y.Z` que coincide con la versión de `CMakeLists.txt`, hace lo mismo y lo publica como release
- Verificado en Windows (2026-12-02): compila con las dependencias descargadas por CMake, test del núcleo, Steinberg 537/537 (`-e`), pluginval rigor 10 sin fallos, clap-validator 31/0/12 saltados con el aviso del envoltorio de siempre (`state-invalid-random`); el zip se genera. Sin verificar: instalar y desinstalar con el instalador, y probar en macOS y Linux
- Remoto público `memoriainfinita/diapason` desde el 2026-12-02. Primera CI (`fc8cfcb`) en verde en Windows, macOS y Linux: compila y pasa el test en los tres. En Windows, Inno Setup compila el instalador (8,3 MB) y el zip (14,9 MB), en el artefacto `diapason-windows`. Sin release todavía

**Retomar por:** lo que decida mykl.

## TODO

- [ ] Lector de pantalla: oír la lectura con NVDA, JAWS o Narrador. La entrega a NVDA es intermitente (aparcado en el laboratorio). 2026-12-04, con el binario publicado y NVDA 2026.3.1 en silencio (`live_nvda.py --debug`, 25 s de barrido): NVDA recibe y pone en cola las 6 notificaciones UIA del plugin (`diapason.tuning`) pero no dice ninguna, y su foco sale de REAPER (24 líneas de otras ventanas). El plugin entrega; queda ver si es la regla del foco de NVDA
- [ ] macOS: probar, pasar auval
- [ ] Linux: probar
- [ ] Interfaz en más idiomas: hoy solo inglés
- [ ] Firma del instalador (sin firmar, SmartScreen avisa)
