---
created: 2026-12-02
last_updated: 2026-12-02
---

# diapason — state

Qué es verdad ahora.

## Project

diapason: afinador estroboscópico de precisión, plugin VST3, CLAP y LV2 (AU en macOS) y aplicación independiente, con JUCE 9. Libre (AGPLv3) y gratuito. Sale del laboratorio `0_draft\diapason-v0`, donde se construyó también una versión Rust y el banco de pruebas que mide el núcleo; aquí solo vive la versión que se publica.

## Status

**Fase:** draft. Preparado para publicar; sin remoto.

- Código: núcleo de medida (`core/`, sin JUCE, con su test) y plugin (`plugin/`), copiados de `impls/juce` del laboratorio el 2026-12-02. Cambios respecto al laboratorio: comentarios sin referencias a él; preferencias en `$XDG_CONFIG_HOME` o `~/.config/diapason/` en Linux; AU en macOS; JUCE y clap-juce-extensions descargados por CMake y fijados a commit
- Documentación: README en inglés según el canon; guía en `docs/guide/` en inglés y español, con capturas hechas por script (`impls/juce/tools/daw/capture_guide.py` del laboratorio, en su REAPER portátil)
- Distribución: `release.yml` construye en Windows, con una etiqueta `vX.Y.Z` que coincide con la versión de `CMakeLists.txt`, el instalador (Inno Setup, `installer/diapason.iss`) y el zip. `ci.yml` compila y pasa el test en Windows, macOS y Linux
- Probado solo en Windows. macOS y Linux sin compilar en local

**Retomar por:** lo que decida mykl.

## TODO

- [ ] Lector de pantalla: oír la lectura con NVDA, JAWS o Narrador. La entrega a NVDA es intermitente (aparcado en el laboratorio)
- [ ] macOS: probar, pasar auval
- [ ] Linux: probar
- [ ] Interfaz en más idiomas: hoy solo inglés
- [ ] Firma del instalador (sin firmar, SmartScreen avisa)
