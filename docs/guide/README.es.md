# Guía de diapason

[English version](README.md)

diapason es un afinador estroboscópico de precisión, libre y gratuito, como plugin de audio y como aplicación independiente. Mide la nota que suena y cada uno de sus seis primeros parciales, y muestra siempre cuánto se puede fiar de la medida.

El plugin no toca el audio: lo deja pasar tal cual.

![Tema Lit con los tres paneles abiertos](img/panels.png)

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

La aplicación independiente toma el audio de la entrada que se elija en su ventana de opciones de audio.

## La ventana

- **El arco**, en el centro: la nota, la aguja, los anillos estroboscópicos y el rombo de afinado.
- **DROP**, arriba a la izquierda.
- **Tres teclas**, arriba a la derecha: PARTIALS, MEASUREMENT y SETTINGS. Cada una abre su panel debajo del arco; la ventana crece o encoge para hacerle sitio.

## El arco

### La nota

Dentro del arco, en grande, el nombre de la nota con su octava (A4, C#3); debajo, la desviación en cents (`-3.0 c`). Sin señal, una raya y «No note». La nota se mantiene medio segundo después de dejar de sonar.

![Un F#4 0,9 cents alto, dentro de la tolerancia: los anillos casi quietos y el rombo encendido](img/arc.png)

### La aguja y la escala

La escala exterior va de −50 a +50 cents y no es lineal: el centro está abierto para leer bien los cents pequeños. Marcas en 0, 1, 2, 5, 10, 20 y 50 cents a cada lado; números en 0, 5, 10 y 50.

### Los anillos

Seis anillos, uno por parcial: el 1 (la fundamental) es el más interior y el 6 el más exterior. Sus números están bajo el arco, a la derecha.

- Cada anillo gira a la velocidad de la desviación de su parcial y se para cuando está afinado. Si la nota está baja gira hacia la izquierda; si está alta, hacia la derecha.
- El brillo de cada anillo dice cuánto se puede fiar de ese parcial: con ruido o con un parcial débil, el anillo se apaga.
- En un sonido inarmónico (un piano, una cuerda rígida) los parciales altos están más altos que n veces la fundamental, así que sus anillos giran aunque la nota esté afinada. Es física, no un error.

### Bajo el arco

A la izquierda, la referencia (`A4 = 440.0 Hz`). En el centro, las flechas y el rombo:

| Lo que se ve | Qué significa |
|---|---|
| Rombo encendido | Afinado: la desviación y su incertidumbre (2σ) caben las dos en la tolerancia |
| Rombo hueco, sin flechas | Dentro de la tolerancia, pero con demasiada incertidumbre para decir que está afinado |
| Una flecha | Fuera de la tolerancia: a la izquierda, baja; a la derecha, alta |
| Dos flechas | Más de 10 cents fuera |

El rombo empieza a brillar al acercarse a tres veces la tolerancia y solo se enciende del todo cuando está afinado.

![Un F#2 17,5 cents alto: dos flechas a la derecha y los anillos girando](img/sharp.png)

## DROP

Se enciende si el análisis no da abasto y pierde audio, y se queda encendido dos segundos. Con cualquier señal normal no debe encenderse nunca. En los temas Dark y Light es un punto rojo.

## PARTIALS

Una fila por parcial, del 1 al 6: su desviación en cents frente a n veces la nota temperada, con su incertidumbre (±), y su nivel en dB.

## MEASUREMENT

| Celda | Qué es |
|---|---|
| FREQUENCY | Frecuencia del primer parcial, en Hz, con su incertidumbre |
| INHARMONICITY | Coeficiente de inarmonicidad B, si el sonido lo tiene |
| AGE | A cuántos milisegundos atrás corresponde la lectura |
| PERIODICITY | Cuánto se parece la señal a un sonido periódico |
| VIBRATO | Frecuencia (Hz) y profundidad (cents) del vibrato, mientras lo hay |
| DRIFT | Velocidad a la que se mueve la altura (cents por segundo), mientras se mueve |

VIBRATO y DRIFT solo llevan valor cuando se detectan durante tres cuadros seguidos, y lo mantienen tres cuartos de segundo.

Con vibrato, la nota que se mide es la altura central, que es la que afina quien toca.

![MEASUREMENT con vibrato: 4,5 Hz y 13 cents; la nota que se ve es la altura central](img/measurement.png)

## SETTINGS

| Ajuste | Qué hace | Valores |
|---|---|---|
| A4 | Tono de referencia | 400 a 480 Hz; 440 por defecto |
| CLOCK | Error medido del reloj de la interfaz de audio, en ppm. Cada lectura se corrige con él | −1000 a +1000; 0 por defecto |
| IN TUNE WITHIN | Desviación, en cents, que se acepta como afinada | 0,1 a 10; 1,0 por defecto |
| STROBE SPEED | Velocidad de giro de los anillos | 100, 200 o 400 % |
| REDUCE MOTION | Los anillos dejan de girar; su brillo sigue diciendo cuánto se puede fiar de cada parcial | Encendido o apagado |
| THEME | Aspecto | Dark, Light o Lit |
| DISC LIGHT | Color de la luz del disco | Warm white, Amber, Green, Ice blue, Red |
| METER | Esfera del arco, solo en Lit | Cream, Disc o Glass |

Los campos numéricos (A4, CLOCK, IN TUNE WITHIN) se cambian arrastrando arriba o abajo (con Mayúsculas, en pasos finos), con la rueda del ratón, con las flechas del teclado, o con doble clic para escribir el valor.

A4 y CLOCK son parámetros del plugin: se guardan con cada proyecto y el host puede automatizarlos. Todo lo demás son preferencias de la persona: valen para todas las ventanas de diapason abiertas y se recuerdan entre sesiones. Se guardan en `%APPDATA%\diapason\diapason.settings` en Windows, `~/Library/Application Support/diapason/` en macOS y `~/.config/diapason/` en Linux.

![El panel SETTINGS](img/settings.png)

## Temas

| Dark | Light |
|---|---|
| ![Tema Dark](img/dark.png) | ![Tema Light](img/light.png) |

Lit imita un aparato físico: pintura arrugada, pilotos de cristal, teclas que se hunden y visores de cristal ahumado. Su esfera puede ser crema impresa (Cream), del color de la luz del disco (Disc) o de cristal ahumado (Glass).

![Esferas Cream, Disc en ámbar, verde y azul, y Glass](img/faces.png)

## Teclado y lector de pantalla

- Todos los controles se alcanzan con Tab, en el mismo orden en que se leen.
- El foco solo se marca al moverse con el teclado; un clic no lo deja marcado.
- Cada control tiene nombre para el lector de pantalla, y los conmutadores dicen si están encendidos.
- Las lecturas son texto accesible:
  - **Tuning**: la nota y su estado, por ejemplo «B1 flat 3.0 cents», «A4 in tune» o «A4 uncertain».
  - **Status**: «No samples dropped» o el total de muestras perdidas.
  - **Partials** y **Measurement**, con el contenido de sus paneles cuando están abiertos.

## Consejos

- Si una grabación o un instrumento sale a menudo con el rombo hueco, la medida es más incierta que la tolerancia: sube IN TUNE WITHIN o mejora la señal: con menos ruido, la incertidumbre baja.
- Si la referencia de la sala no es 440 Hz, cambia A4: un tono a 442 Hz con A4 = 440 sale a +7,9 cents.
- Una nota muy grave tarda algo más en asentarse; una muy aguda tiene menos parciales.
