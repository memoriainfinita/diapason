# Guía de diapason

[English version](README.md)

diapason es un afinador estroboscópico de precisión para cualquier instrumento, libre y gratuito, como plugin de audio y como aplicación independiente. Mide la nota que suena y cada uno de sus seis primeros parciales.

El plugin no toca el audio: lo deja pasar tal cual.

Las capturas de esta guía muestran la interfaz en español, con las notas en solfeo. El idioma y el nombre de las notas se eligen en AJUSTES.

![Tema Lámpara con PARCIALES y MEDIDA abiertos: un Do2 de piano, con su inarmonicidad](img/es/panels.png)

## Instalación

Para Windows 10 o posterior (64 bits), desde las [releases](https://github.com/memoriainfinita/diapason/releases):

- **Instalador** (`-setup.exe`): eliges los formatos, y si los plugins van a las carpetas estándar de la tabla o a carpetas tuyas. Si eliges las tuyas, añádelas en los ajustes de plugins de tu programa de audio. Se desinstala desde la configuración de Windows, como cualquier programa. diapason no está firmado, así que SmartScreen puede avisar la primera vez: *Más información* y después *Ejecutar de todas formas*.
- **Zip**: copias tú cada formato a su carpeta.

| Formato | Archivo | Carpeta estándar |
|---|---|---|
| VST3 | `diapason.vst3` (carpeta) | `C:\Program Files\Common Files\VST3\` |
| CLAP | `diapason.clap` | `C:\Program Files\Common Files\CLAP\` |
| LV2 | `diapason.lv2` (carpeta) | `C:\Program Files\Common Files\LV2\` |
| Aplicación independiente | `diapason.exe` | Donde se quiera |

Después, pide al programa de audio que vuelva a buscar plugins. diapason aparece como analizador, entre los efectos. Basta con un formato: el que use tu programa.

### macOS

Aún no hay release para macOS: los plugins se han probado en Apple Silicon; falta probar la aplicación independiente con una entrada real. Cada ejecución del [CI](https://github.com/memoriainfinita/diapason/actions/workflows/ci.yml) guarda una versión de prueba, para Apple Silicon e Intel, macOS 11 o posterior: abre la última que terminó bien y descarga `diapason-macos` de sus artefactos (hace falta una cuenta de GitHub). La descarga trae otro zip dentro: descomprime también ese.

| Formato | Archivo | Carpeta |
|---|---|---|
| Audio Unit | `diapason.component` | `~/Library/Audio/Plug-Ins/Components/` |
| VST3 | `diapason.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| CLAP | `diapason.clap` | `~/Library/Audio/Plug-Ins/CLAP/` |
| LV2 | `diapason.lv2` | `~/Library/Audio/Plug-Ins/LV2/` |
| Aplicación independiente | `diapason.app` | `/Applications/` |

No está notarizada, así que macOS bloquea lo que viene de la descarga. Quita la cuarentena en Terminal, en la carpeta `diapason` ya descomprimida, antes de copiar:

```bash
xattr -dr com.apple.quarantine .
```

La aplicación independiente toma el audio de la entrada que se elija en su ventana de opciones de audio. Solo escucha: no tiene salida, así que no puede realimentarse, y su entrada nunca se silencia.

## La ventana

- **El arco**, en el centro: la nota, la aguja, los anillos estroboscópicos y el rombo de afinado.
- **PÉRDIDA**, arriba a la izquierda.
- **Tres teclas**, arriba a la derecha: PARCIALES, MEDIDA y AJUSTES. Cada una abre su panel debajo del arco; la ventana crece o encoge para hacerle sitio.

## El arco

### La nota

Dentro del arco, en grande, el nombre de la nota con su octava (La3, Do#2; A4, C#3 en letras); debajo, la desviación en cents (`-3,0 c`). Sin señal, una raya y «Sin nota». La nota se mantiene medio segundo después de dejar de sonar.

![Un La3 afinado: los anillos quietos y el rombo encendido](img/es/arc.png)

### La aguja y la escala

La escala exterior va de −50 a +50 cents y no es lineal: el centro está abierto para leer bien los cents pequeños. Marcas en 0, 1, 2, 5, 10, 20 y 50 cents a cada lado; números en 0, 5, 10 y 50.

### Los anillos

Seis anillos, uno por parcial: el 1 (la fundamental) es el más interior y el 6 el más exterior. Sus números están bajo el arco, a la derecha.

- Cada anillo gira a la velocidad de la desviación de su parcial y se para cuando está afinado. Si la nota está baja gira hacia la izquierda; si está alta, hacia la derecha.
- El brillo de cada anillo dice cuánto se puede fiar de ese parcial: con ruido o con un parcial débil, el anillo se apaga.
- En un sonido inarmónico (un piano, una cuerda rígida) los parciales altos están más altos que n veces la fundamental, así que sus anillos giran aunque la nota esté afinada. Es física, no un error.

### Bajo el arco

A la izquierda, la referencia (`La3 = 440,0 Hz`). En el centro, las flechas y el rombo:

| Lo que se ve | Qué significa |
|---|---|
| Rombo encendido | Afinado: la desviación y su incertidumbre (2σ) caben las dos en la tolerancia |
| Rombo hueco, sin flechas | Dentro de la tolerancia, pero con demasiada incertidumbre para decir que está afinado |
| Una flecha | Fuera de la tolerancia: a la izquierda, baja; a la derecha, alta |
| Dos flechas | Más de 10 cents fuera |

El rombo empieza a brillar al acercarse a tres veces la tolerancia y solo se enciende del todo cuando está afinado.

![Un La3 15 cents alto: dos flechas a la derecha y los anillos girando](img/es/sharp.png)

## PÉRDIDA

Se enciende si el análisis no da abasto y pierde audio, y se queda encendido dos segundos. Con cualquier señal normal no debe encenderse nunca. Mientras el host renderiza sin conexión, más rápido que el tiempo real, diapason no escucha: no muestra nota, y el audio pasa igual que siempre. En los temas Oscuro y Claro es un punto rojo.

## PARCIALES

Una fila por parcial, del 1 al 6: su desviación en cents frente a n veces la nota temperada, con su incertidumbre (±), y su nivel en dB.

## MEDIDA

| Celda | Qué es |
|---|---|
| FRECUENCIA | Frecuencia del primer parcial, en Hz, con su incertidumbre |
| INARMONICIDAD | Coeficiente de inarmonicidad B, si el sonido lo tiene |
| EDAD | A cuántos milisegundos atrás corresponde la lectura |
| PERIODICIDAD | Cuánto se parece la señal a un sonido periódico |
| VIBRATO | Frecuencia (Hz) y profundidad (cents) del vibrato, mientras lo hay |
| DERIVA | Velocidad a la que se mueve la altura (cents por segundo), mientras se mueve |

VIBRATO y DERIVA solo llevan valor cuando se detectan durante tres cuadros seguidos, y lo mantienen tres cuartos de segundo.

Con vibrato, la nota que se mide es la altura central, que es la que afina quien toca.

![MEDIDA con vibrato: 5,5 Hz y 30 cents; la nota que se ve es la altura central](img/es/measurement.png)

## AJUSTES

| Ajuste | Qué hace | Valores |
|---|---|---|
| LA3 | Altura de referencia (A4 en letras) | 400 a 480 Hz; 440 por defecto |
| RELOJ | Error medido del reloj de la interfaz de audio, en ppm. Cada lectura se corrige con él | −1000 a +1000; 0 por defecto |
| TOLERANCIA | Desviación, en cents, que se da por afinada | 0,1 a 10; 1,0 por defecto |
| VELOCIDAD | Velocidad de giro de los anillos | 100, 200 o 400 % |
| SIN MOVIMIENTO | Los anillos dejan de girar; su brillo sigue diciendo cuánto se puede fiar de cada parcial | Encendido o apagado |
| TEMA | Aspecto | Oscuro, Claro o Lámpara |
| LUZ DEL DISCO | Color de la luz del disco, en Oscuro y Lámpara | Blanco cálido, Ámbar, Verde, Azul hielo, Rojo |
| ESFERA | Esfera del arco, solo en Lámpara | Crema, Disco o Cristal |
| NOTAS | Cómo se nombran las notas: letras (C D E), solfeo (Do Re Mi) o alemán (C D H, con B para La# y los sostenidos en -is: Cis, Dis) | Por defecto, como las nombra el idioma: solfeo en español; pulsar otra vez la tecla elegida vuelve a eso |
| IDIOMA | Idioma del panel y de lo que dice el lector de pantalla | Sistema (el del sistema, si diapason lo tiene; si no, inglés), English o Español |

En solfeo, las octavas se numeran como en España, Francia e Italia: el La de 440 Hz es La3, el que en letras se llama A4. La leyenda de la referencia sigue al nombre de las notas (LA3, A4).

Los números llevan el separador decimal del idioma; al escribir un valor, los campos aceptan coma o punto. Lo que no es un número deja el valor como estaba.

Los campos numéricos (LA3, RELOJ, TOLERANCIA) se cambian arrastrando arriba o abajo (con Mayúsculas, en pasos finos), con la rueda del ratón, con las flechas del teclado, o con doble clic para escribir el valor.

La referencia y el reloj son parámetros del plugin: se guardan con cada proyecto y el host puede automatizarlos. En el host conservan sus nombres en inglés («A4», «Clock correction») para que un proyecto se abra igual en cualquier idioma. Todo lo demás son preferencias de la persona: valen para todas las ventanas de diapason abiertas, también en otro programa, y se recuerdan entre sesiones. Se guardan en `preferences.settings`, en `%APPDATA%\diapason\` en Windows, `~/Library/Application Support/diapason/` en macOS y `~/.config/diapason/` en Linux; la versión 0.1 las guardaba en `diapason.settings` en la misma carpeta, y la primera vez que se abre una versión posterior las toma de ahí.

![El panel AJUSTES](img/es/settings.png)

## Temas

| Oscuro | Claro |
|---|---|
| ![Tema Oscuro](img/es/dark.png) | ![Tema Claro](img/es/light.png) |

Lámpara imita un aparato físico: pintura arrugada, pilotos de cristal, teclas que se hunden y visores de cristal ahumado. Su esfera puede ser crema impresa (Crema), del color de la luz del disco (Disco) o de cristal ahumado (Cristal).

![Esferas Crema, Disco en ámbar, verde y azul, y Cristal](img/es/faces.png)

## Teclado y lector de pantalla

- Todos los controles se alcanzan con Tab, en el mismo orden en que se leen.
- El foco solo se marca al moverse con el teclado; un clic no lo deja marcado.
- Cada control tiene nombre para el lector de pantalla, y los conmutadores dicen si están encendidos.
- Las lecturas son texto accesible, en el idioma del panel:
  - **Afinación**: la nota y su estado, por ejemplo «Si 0, bajo, 3,0 cents», «La 3 afinado» o «La 3 sin confirmar». Los sostenidos se dicen con la palabra: «Fa sostenido 3».
  - **Estado**: «Sin muestras perdidas» o el total de muestras perdidas.
  - **Parciales** y **Medida**, con el contenido de sus paneles cuando están abiertos.
- En Windows, cada cambio de la afinación se anuncia en el momento, con la voz del propio lector de pantalla. NVDA dice estos avisos mientras su foco está en el programa de audio que aloja diapason (o en la aplicación independiente), como hace con cualquier aplicación: con el foco en otro programa, calla.

## Consejos

- Si una grabación o un instrumento sale a menudo con el rombo hueco, la medida es más incierta que la tolerancia: sube TOLERANCIA o mejora la señal: con menos ruido, la incertidumbre baja.
- Si la referencia de la sala no es 440 Hz, cambia LA3: un tono a 442 Hz con La3 = 440 sale a +7,9 cents.
- Una nota muy grave tarda algo más en asentarse; una muy aguda tiene menos parciales.
