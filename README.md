# diapason

[![License: AGPL v3](https://img.shields.io/badge/license-AGPLv3-blue.svg)](LICENSE)
[![JUCE](https://img.shields.io/badge/JUCE-9-8dc63f.svg)](https://juce.com)

A precision strobe tuner for any instrument, as an audio plugin and a standalone application.

**Download:** [releases](https://github.com/memoriainfinita/diapason/releases) · **Guide:** [how to use it](docs/guide/README.md) ([en español](docs/guide/README.es.md))

![diapason in the Lit theme with PARTIALS and MEASUREMENT open: a piano C3 in tune, its six partials rising above the harmonic series, and its inharmonicity](docs/diapason-demo.png)

## Measure

- The note, its deviation in cents, and each of its first six partials, each with its own strobe ring
- Every reading carries its uncertainty. A note is only called in tune when the deviation and its uncertainty both fit within the tolerance; otherwise the diamond stays hollow
- Inharmonic sounds (piano, stiff strings): the inharmonicity coefficient B, and the partials measured where they really are
- Vibrato: the centre pitch, the one the player tunes, with the vibrato's rate and depth
- A4 from 400 to 480 Hz, and a correction for the audio interface's clock error, in ppm

The plugin passes the audio through untouched.

## Formats

VST3, CLAP and LV2 plugins, and a standalone application.

- **Windows:** tested. VST3 and CLAP in REAPER, LV2 in Carla; checked with pluginval, clap-validator and Steinberg's VST3 validator. Releases carry the binaries as an installer and as a zip
- **macOS:** the plugins tried by hand on Apple Silicon: AU, VST3, CLAP and LV2 in REAPER, AU in GarageBand. The standalone application is still to be tried with a real input. No release yet: build from source, or take the test build below
- **Linux:** not tested by hand yet. Build from source

The [ci workflow](.github/workflows/ci.yml) builds and tests on all three, and runs the plugins through pluginval and clap-validator (and auval on macOS). Each run keeps the Windows zip and installer and a universal macOS zip (Apple Silicon and Intel, macOS 11 or later, signed ad hoc, not notarized) as artefacts, for testing; the [guide](docs/guide/README.md#macos) says how to install it.

## Languages

English and Spanish, for the panel and for what the screen reader says; by default, the system's language. Notes named with letters (C D E), solfège (Do Re Mi) or German (C D H). Each language is one file in [plugin/lang](plugin/lang): adding one is adding a file (see [plugin/Language.h](plugin/Language.h)).

## Look

Three themes: Dark, Light, and Lit, a physical device with wrinkle paint, glass lamps and keys that sink. Five disc lights and three dials for Lit. Reduce motion stops the rings and keeps their brightness.

![The Dark and Light themes](docs/diapason-themes.png)

## Accessibility

Every control is reachable with Tab and named for screen readers, and the tuning, the status and both panels are exposed as text. On Windows, tuning changes go out as UI Automation notifications, said by the screen reader in its own voice; NVDA says them while its focus is in the host, as it does for every application's notifications. Not yet tried with JAWS or Narrator. See the [guide](docs/guide/README.md#keyboard-and-screen-reader).

## Privacy

No network access, no telemetry, nothing collected. Preferences stay in a local file.

## Build

CMake 3.22 or later and a C++20 compiler. JUCE 9.0.6 and clap-juce-extensions are downloaded at configure time, pinned to exact commits.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release
```

The binaries land in `build/diapason_plugin_artefacts/Release/`. On Linux, install JUCE's dependencies first (the list is in [ci.yml](.github/workflows/ci.yml)). On Windows, [installer/package.ps1](installer/package.ps1) packs the build into the zip and the installer (Inno Setup 6, [installer/diapason.iss](installer/diapason.iss)).

## License

AGPL-3.0, required by JUCE. See `LICENSE`. Third-party components and fonts, with their licences: [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

## Credits

Developed by [@memoriainfinita](https://github.com/memoriainfinita) with the assistance of Claude (Anthropic).
