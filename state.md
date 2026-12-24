---
created: 2026-12-02
last_updated: 2026-12-24
---

# diapason — state

Qué es verdad ahora.

## Project

diapason: afinador estroboscópico de precisión, plugin VST3, CLAP y LV2 (AU en macOS) y aplicación independiente, con JUCE 9. Libre (AGPLv3) y gratuito. Sale de un laboratorio local, no publicado, donde se construyó también una versión Rust y el banco de pruebas que mide el núcleo; aquí solo vive la versión que se publica.

## Status

**Fase:** draft. Repo público; releases v0.1.0 y v0.1.1 publicadas el 2026-12-02 (instalador y zip, compilados por `release.yml`). v0.1.1 lleva todo lo que sigue; sus dos archivos se descargan sin cuenta, con versión 0.1.1 e icono, y el zip trae los cuatro formatos y las 27 licencias. Instalador de la 0.1.1 probado por mykl: bien. Tras la 0.1.0, el instalador deja elegir entre carpetas estándar y carpetas propias para los plugins (recordadas en la actualización), y la licencia se muestra sin pedir aceptarla. Icono: la joya encendida de la fila de afinado sobre el vinilo negro, dibujada por `tools/icon.py` con la geometría de `drawPilot`; lo llevan el `.exe` (`ICON_BIG`), el instalador y la entrada de desinstalación. Ventana: el editor acepta cualquier tamaño que le dé el programa; el aparato se escala a su proporción y se centra, y el panel llena el resto (antes REAPER pintaba de blanco el hueco cuando su ancho mínimo superaba el del editor). El asa de redimensionar de JUCE no se dibuja: en Lit el tornillo de la esquina es el asa, en Dark y Light dos trazos. Capturas de la guía rehechas.

- Código: núcleo de medida (`core/`, sin JUCE, con su test) y plugin (`plugin/`), copiados de `impls/juce` del laboratorio el 2026-12-02. Cambios respecto al laboratorio: comentarios sin referencias a él; preferencias en `$XDG_CONFIG_HOME` o `~/.config/diapason/` en Linux; AU en macOS; JUCE y clap-juce-extensions descargados por CMake y fijados a commit
- Documentación: README en inglés según el canon; guía en `docs/guide/` en inglés (capturas en `img/`) y en español (capturas en `img/es/`, interfaz en español). Las capturas se hacen con `local/tools/capture_guide.py <repo> <idioma> [trabajos]` desde la copia de REAPER; el script del laboratorio (`.archive/.../capture_guide.py`) apuntaba a rutas que ya no existen y queda superado. Con los tres paneles abiertos el editor no cabe en la pantalla: `panels` y la imagen del README muestran PARTIALS y MEASUREMENT. Las capturas inglesas salvo `panels` y `settings` son de antes del 2026-12-06 (otras señales, pies de foto acordes)
- Copia de REAPER para probarlo a mano: `local/reaper-diapason` (ignorada por git: lleva grabaciones de terceros), con sus lanzadores y `LEEME.txt`. Aquí desde el 2026-12-04
- Distribución: `installer/package.ps1` empaqueta el zip y el instalador (Inno Setup, `installer/diapason.iss`). `ci.yml` compila y pasa el test en Windows, macOS y Linux; en Windows empaqueta el zip y el instalador (artefacto `diapason-windows`) y en macOS el zip universal de `installer/package-macos.sh` (artefacto `diapason-macos`). `release.yml`, con una etiqueta `vX.Y.Z` que coincide con la versión de `CMakeLists.txt`, hace lo mismo y lo publica como release
- Verificado en Windows (2026-12-02): compila con las dependencias descargadas por CMake, test del núcleo, Steinberg 537/537 (`-e`), pluginval rigor 10 sin fallos, clap-validator 31/0/12 saltados con el aviso del envoltorio de siempre (`state-invalid-random`); el zip se genera. Sin verificar: instalar y desinstalar con el instalador, y probar en macOS y Linux
- Remoto público `memoriainfinita/diapason` desde el 2026-12-02. Primera CI (`fc8cfcb`) en verde en Windows, macOS y Linux: compila y pasa el test en los tres. En Windows, Inno Setup compila el instalador (8,3 MB) y el zip (14,9 MB), en el artefacto `diapason-windows`
- Idiomas (2026-12-06, sin release): todo texto del panel y del lector de pantalla pasa por `TRANS`, con el inglés de clave; cada idioma es un archivo en `plugin/lang/` (hoy `es.txt`), con `@name`, `@notes` (nombre de notas por defecto) y `@decimal`. Fila nueva en AJUSTES: NOTAS (letras, solfeo con La3 = 440, alemán) e IDIOMA (Sistema por defecto, English, Español). Los parámetros del host siguen en inglés. Las fuentes solo cubren latín (Latin-1 y Latin Ext-A en Barlow): otro alfabeto pide otra fuente. Probado con un pseudoidioma un 40 % más largo: cabe en los tres temas. En los visores (B612 Mono, ancho fijo) el signo decimal, coma o punto, se dibuja en media casilla, centrado por su tinta (la fuente no lo centra en la casilla): a casilla entera «293,66477» se leía «293, 66477» (decidido por mykl el 2026-12-06). En la app independiente quedan en inglés los textos fijos de JUCE («Options», el aviso de entrada silenciada); los que pasan por TRANS están traducidos. El desplegable de IDIOMA, como las teclas, no deja el foco marcado tras un clic
- Validado en Windows el 2026-12-06 con los idiomas: pluginval rigor 10, clap-validator 31/0 (el aviso `state-invalid-random` de siempre), Steinberg 537/537, test del núcleo
- Lector de pantalla: NVDA 2026.3.1 dice los avisos del plugin (11/11 en inglés, 10/10 en español) con REAPER al frente. La causa de lo intermitente era la regla de NVDA: descarta una notificación UIA si su foco está en otro proceso (`event_UIA_notification`, compara `appModule`). Banco en `local/tools/live_nvda.py` (máster silenciado, REAPER al frente, informe del foco por segundo)
- App independiente (2026-12-06, sin release): no tiene salida (un afinador no necesita sonar), así que JUCE no ve realimentación posible ni muestra el aviso «Audio input is muted» ni su casilla; como JUCE silencia la entrada por defecto con o sin realimentación, el procesador la desilencia por `StandalonePluginHolder` al arrancar. Hasta la 0.1.1 una instalación nueva arrancaba sorda hasta pulsar «Unmute». Probado: arranque como primera vez sin aviso y con la entrada guardada como no silenciada; sin probar con señal real en la entrada
- Preferencias en `diapason/preferences.settings` desde el 2026-12-06. Antes en `diapason/diapason.settings`, que en Windows es también el archivo de la app independiente de JUCE: dos `PropertiesFile` sobre uno, y la app podía pisar al cerrarse un cambio de preferencias de la sesión. La primera vez se copian del archivo viejo solo las claves propias; el viejo queda para la app. Probado en Windows con las preferencias de mykl (copia en `local/.backups/appdata-diapason-*`)
- Octava: el «A 3» que NVDA dijo con «Barrido −40 a +40 c» es correcto. `04-barrido.wav` barre A3 (215 a 225 Hz, con armónicos), no A4; el núcleo no tiene error de octava ahí (medido el 2026-12-06)
- CI: `ci.yml` pasa pluginval v1.0.4 (VST3; LV2 en Linux; AU y auval en macOS) y clap-validator 0.4.1, después del empaquetado de Windows (un fallo de validación no cuesta el artefacto). Primera ejecución completa en verde el 2026-12-06 (`9833e12`): pluginval VST3 en los tres, LV2 en Linux (SUCCESS; desde el 2026-12-24 un fallo ahí hace fallar la ejecución), AU en macOS, auval «AU VALIDATION SUCCEEDED», clap-validator 32/0 en macOS. Los zips de Linux y macOS de clap-validator traen un tar.gz dentro. macOS compila universal (arm64 y x86_64 en los cinco binarios)
- Auditoría y arreglos (2026-12-24, sin release):
  - Núcleo: lee hasta 5000 Hz (Do8 se perdía al ir alto, o afinado con La = 442); los anillos de las notas agudas funcionan con los parciales que caben bajo la mitad de la frecuencia de muestreo (antes se apagaban todos); `Analyzer::retune` y `Strobe::setSampleRate` cambian A4 y reloj sin perder la medida (automatizar A4 dejaba el panel sin nota). El banco del laboratorio, 133 pasadas, da lo mismo con el núcleo anterior y el nuevo en todas las familias
  - Tests: `core/tests/analyzer_test.cpp`, nuevo (las 88 teclas, frecuencias de muestreo, A4 de 400 a 480, inarmonicidad, vibrato, ruido, silencio, cambio de A4 y reloj en marcha), y el Do8 en `strobe_test.cpp`. Los dos fallan contra el núcleo anterior
  - Panel: un texto que no es número no cambia el valor; en Light no hay LUZ DEL DISCO (los anillos son tinta) y AJUSTES se cierra sobre su fila; NOTAS vuelve a la del idioma al pulsar otra vez la tecla elegida, o la del propio idioma; al abrir la ventana no se muestra una nota antigua
  - Preferencias: cada programa escribe solo lo que cambió en él, con cerrojo entre procesos, y recoge cada segundo lo que guardó otro
  - Render sin conexión: el afinador no escucha (antes perdía casi todo el audio y encendía DROP); el audio pasa intacto
  - macOS: la compilación no fijaba versión mínima (el CI usa macOS 26); ahora macOS 11, sin comprobar hasta que corra el CI, que la anota al empaquetar. La guía explica cómo instalar el zip
- Firma: Azure Artifact Signing solo valida a particulares de EE. UU. y Canadá. Vía recomendada, SignPath Foundation (gratuita para código abierto; el editor del certificado es la fundación). La solicitud es de mykl

**Retomar por:** probar en el Mac de mykl el zip `diapason-macos` que hace el CI con el push del 2026-12-24 (trae los arreglos y pide macOS 11 o posterior). README y guía describen cosas que la 0.1.1 no trae (idiomas, app con la entrada abierta, estos arreglos) hasta que haya versión nueva: lo decide mykl.

## TODO

- [ ] Lector de pantalla: JAWS y Narrador sin probar. El lado del plugin está verificado (notificaciones UIA; NVDA las dice todas con el host al frente). Narrador no deja registro de lo que dice, así que no se automatiza como NVDA: el banco `live_narrator.py` (2026-12-06) dependía de oído y foco y quedó archivado en `local/.backups`. Queda a quien lo use de verdad
- [ ] macOS: auval y pluginval en CI preparados; el CI guarda un zip universal (`diapason-macos`, firmado ad hoc con `installer/package-macos.sh`, sin notarizar). Probarlo a mano en el Mac de mykl
- [ ] Linux: pluginval (VST3 y LV2) y clap-validator en verde en CI; probarlo a mano
- [ ] Firma del instalador: solicitud a SignPath Foundation (mykl); después, adaptar `release.yml` a su flujo

## Aparcado

- Modo de objetivos (acordes): el núcleo ya mide varias notas a la vez (`Config::targets`) y el plugin le pasa la lista vacía. Aparcado por mykl el 2026-12-02
