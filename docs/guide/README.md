# diapason guide

[Versión en español](README.es.md)

diapason is a free and open-source precision strobe tuner for any instrument, as an audio plugin and as a standalone application. It measures the note being played and each of its first six partials.

The plugin does not touch the audio: it passes it through unchanged.

![Lit theme with PARTIALS and MEASUREMENT open: a piano C3, with its inharmonicity](img/panels.png)

## Installation

For Windows 10 or later (64-bit), from the [releases](https://github.com/memoriainfinita/diapason/releases):

- **Installer** (`-setup.exe`): choose the formats, and whether the plugins go to the standard folders below or to folders of your own. If you choose your own, add them in your audio software's plugin settings. Uninstall it from Windows settings, like any program. diapason is not signed, so Windows SmartScreen may warn the first time: *More info*, then *Run anyway*.
- **Zip**: copy each format to its folder yourself.

| Format | File | Standard folder |
|---|---|---|
| VST3 | `diapason.vst3` (folder) | `C:\Program Files\Common Files\VST3\` |
| CLAP | `diapason.clap` | `C:\Program Files\Common Files\CLAP\` |
| LV2 | `diapason.lv2` (folder) | `C:\Program Files\Common Files\LV2\` |
| Standalone application | `diapason.exe` | Anywhere |

Then ask your audio software to rescan its plugins. diapason appears as an analyzer, among the effects. One format is enough: the one your software uses.

### macOS

There is no macOS release yet: the plugins have been tried on Apple Silicon, the standalone application is still to be tried with a real input. Each run of the [ci workflow](https://github.com/memoriainfinita/diapason/actions/workflows/ci.yml) keeps a build for testing, for Apple Silicon and Intel, macOS 11 or later: open the latest successful run and download `diapason-macos` from its artifacts (it takes a GitHub account). The download holds another zip: unzip that one too.

| Format | File | Folder |
|---|---|---|
| Audio Unit | `diapason.component` | `~/Library/Audio/Plug-Ins/Components/` |
| VST3 | `diapason.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| CLAP | `diapason.clap` | `~/Library/Audio/Plug-Ins/CLAP/` |
| LV2 | `diapason.lv2` | `~/Library/Audio/Plug-Ins/LV2/` |
| Standalone application | `diapason.app` | `/Applications/` |

The build is not notarized, so macOS blocks what comes from the download. Lift the quarantine in Terminal, in the unzipped `diapason` folder, before copying:

```bash
xattr -dr com.apple.quarantine .
```

The standalone application takes its audio from the input chosen in its audio settings window. It only listens: it has no output, so it cannot feed back, and its input is never muted.

## The window

- **The arc**, in the centre: the note, the needle, the strobe rings and the in-tune diamond.
- **DROP**, top left.
- **Three keys**, top right: PARTIALS, MEASUREMENT and SETTINGS. Each opens its panel below the arc; the window grows or shrinks to make room for it.

## The arc

### The note

Inside the arc, in large type, the note name with its octave (A4, C#3; La3, Do#2 in solfège); below it, the deviation in cents (`-3.0 c`). With no signal, a dash and "No note". The note is held for half a second after it stops sounding.

![An F#4 0.9 cents sharp, within the tolerance: the rings almost still and the diamond lit](img/arc.png)

### The needle and the scale

The outer scale runs from −50 to +50 cents and is not linear: the centre is spread out so that small deviations are easy to read. Ticks at 0, 1, 2, 5, 10, 20 and 50 cents on each side; numbers at 0, 5, 10 and 50.

### The rings

Six rings, one per partial: ring 1 (the fundamental) is the innermost and ring 6 the outermost. Their numbers are below the arc, on the right.

- Each ring turns at the speed of its partial's deviation and stops when it is in tune. If the note is flat it turns to the left; if sharp, to the right.
- The brightness of each ring tells how far that partial can be trusted: with noise or a weak partial, the ring dims.
- In an inharmonic sound (a piano, a stiff string) the upper partials lie above n times the fundamental, so their rings turn even when the note is in tune. That is physics, not an error.

### Below the arc

On the left, the reference (`A4 = 440.0 Hz`). In the centre, the arrows and the diamond:

| What you see | What it means |
|---|---|
| Diamond lit | In tune: the deviation and its uncertainty (2σ) both fit within the tolerance |
| Hollow diamond, no arrows | Within the tolerance, but too uncertain to call it in tune |
| One arrow | Outside the tolerance: to the left, flat; to the right, sharp |
| Two arrows | More than 10 cents out |

The diamond starts to glow when the deviation comes within three times the tolerance, and only lights fully when the note is in tune.

![An F#2 17.5 cents sharp: two arrows to the right, and the rings turning](img/sharp.png)

## DROP

Lights up if the analysis cannot keep up and loses audio, and stays lit for two seconds. With any normal signal it should never light. While the host renders offline, faster than real time, diapason does not listen: it shows no note, and the audio passes through as always. In the Dark and Light themes it is a red dot.

## PARTIALS

One row per partial, 1 to 6: its deviation in cents from n times the tempered note, with its uncertainty (±), and its level in dB.

## MEASUREMENT

| Cell | What it is |
|---|---|
| FREQUENCY | Frequency of the first partial, in Hz, with its uncertainty |
| INHARMONICITY | Inharmonicity coefficient B, if the sound has one |
| AGE | How many milliseconds ago the reading was taken |
| PERIODICITY | How closely the signal resembles a periodic sound |
| VIBRATO | Rate (Hz) and depth (cents) of the vibrato, while there is one |
| DRIFT | Speed at which the pitch is moving (cents per second), while it moves |

VIBRATO and DRIFT only show a value once detected for three frames in a row, and hold it for three quarters of a second.

With vibrato, the note measured is the centre pitch, which is the one the player tunes.

![MEASUREMENT with vibrato: 4.5 Hz and 13 cents; the note shown is the centre pitch](img/measurement.png)

## SETTINGS

| Setting | What it does | Values |
|---|---|---|
| A4 | Reference pitch | 400 to 480 Hz; 440 by default |
| CLOCK | Measured error of the audio interface's clock, in ppm. Every reading is corrected by it | −1000 to +1000; 0 by default |
| IN TUNE WITHIN | Deviation, in cents, accepted as in tune | 0.1 to 10; 1.0 by default |
| STROBE SPEED | Turning speed of the rings | 100, 200 or 400 % |
| REDUCE MOTION | The rings stop turning; their brightness still tells how far each partial can be trusted | On or off |
| THEME | Appearance | Dark, Light or Lit |
| DISC LIGHT | Colour of the disc light, in Dark and Lit | Warm white, Amber, Green, Ice blue, Red |
| METER | Dial of the arc, Lit only | Cream, Disc or Glass |
| NOTE NAMES | How notes are named: letters (C D E), solfège (Do Re Mi) or German (C D H, with B for A♯ and sharps as Cis, Dis) | By default, as the language names them; pressing the chosen key again goes back to that |
| LANGUAGE | Language of the panel and of what the screen reader says | System (the system's language, if diapason has it; English if not), English or Español |

In solfège, octaves are numbered as in Spain, France and Italy: the A at 440 Hz is La3, the one letters call A4. The reference's legend follows the naming (A4, La3).

Numbers use the language's decimal separator; a field takes either a point or a comma when a value is typed. What is not a number leaves the value as it was.

The numeric fields (A4, CLOCK, IN TUNE WITHIN) are changed by dragging up or down (with Shift, in fine steps), with the mouse wheel, with the arrow keys, or by double-clicking to type the value.

A4 and CLOCK are plugin parameters: they are saved with each project and the host can automate them. Everything else is a personal preference: it applies to every open diapason window, in another program too, and is remembered between sessions. They are kept in `preferences.settings`, in `%APPDATA%\diapason\` on Windows, `~/Library/Application Support/diapason/` on macOS and `~/.config/diapason/` on Linux; version 0.1 kept them in `diapason.settings` in the same folder, and the first run of a later version takes them from there.

![The SETTINGS panel](img/settings.png)

## Themes

| Dark | Light |
|---|---|
| ![Dark theme](img/dark.png) | ![Light theme](img/light.png) |

Lit imitates a physical device: wrinkle paint, glass indicator lamps, keys that sink when pressed and smoked-glass displays. Its dial can be printed cream (Cream), the colour of the disc light (Disc) or smoked glass (Glass).

![Cream, Disc in amber, green and blue, and Glass dials](img/faces.png)

## Keyboard and screen reader

- Every control can be reached with Tab, in the same order in which it is read.
- Focus is only shown when moving with the keyboard; a click does not leave it shown.
- Every control has a name for the screen reader, and toggles report whether they are on.
- The readouts are accessible text, in the panel's language:
  - **Tuning**: the note and its state, for example "B 1, flat 3.0 cents", "A 4 in tune" or "A 4 uncertain". Sharps are said as a word: "F sharp 4".
  - **Status**: "No samples dropped" or the total of samples dropped.
  - **Partials** and **Measurement**, with the contents of their panels when open.
- On Windows, each change of the tuning is announced as it happens, in the screen reader's own voice. NVDA says these announcements while its focus is in the audio software that hosts diapason (or in the standalone application), as it does for any application: with the focus in another program, it keeps quiet.

## Tips

- If a recording or an instrument often shows the hollow diamond, the measurement is more uncertain than the tolerance: raise IN TUNE WITHIN or improve the signal; with less noise, the uncertainty drops.
- If the room's reference is not 440 Hz, change A4: a tone at 442 Hz with A4 = 440 reads +7.9 cents.
- A very low note takes a little longer to settle; a very high one has fewer partials.
