# Third-party notices

diapason is licensed under the GNU Affero General Public License v3 (`LICENSE`). It is built with the following third-party software and fonts. Each keeps its own licence; the full texts are in the `licenses/` folder, here and in every download.

This software is based in part on the work of the Independent JPEG Group.

## Framework and plugin formats

| Component | Version | Licence | In diapason |
|---|---|---|---|
| JUCE | 9.0.6 | AGPL-3.0-only (or JUCE commercial) | All builds |
| clap-juce-extensions | commit 3837f4a | MIT | CLAP build |
| CLAP | submodule of clap-juce-extensions | MIT | CLAP build |
| clap-helpers | submodule of clap-juce-extensions | MIT | CLAP build |
| VST3 SDK | 3.8.0 (inside JUCE) | MIT | VST3 build |
| LV2 | 1.18.0 (inside JUCE) | ISC | LV2 build |
| lilv, serd, sord, sratom | 0.24.12, 0.30.10, 0.16.9, 0.6.8 (inside JUCE) | ISC | JUCE audio processors module |
| PreSonus plugin extensions | unversioned (inside JUCE) | Public domain (no licence file) | JUCE audio processors module |
| Audio Unit SDK | 1.1.0 (inside JUCE) | Apache-2.0 | AU build, macOS only |

## Libraries inside JUCE

Vendored in the JUCE modules that diapason links (core, graphics, audio formats):

| Component | Version | Licence |
|---|---|---|
| zlib | 1.3.2 | Zlib |
| HarfBuzz | 15.0.0 | MIT (modern variant) |
| SheenBidi | 2.9.0 | Apache-2.0 |
| LunaSVG | 3.5.0 | MIT |
| PlutoVG | 1.3.2 | MIT |
| libpng | 1.6.58 | libpng-2.0 |
| IJG libjpeg | 10.0 | IJG |
| libwebp | 1.6.0 | BSD-3-Clause |
| FLAC | 1.5.0 | BSD-3-Clause |
| libogg | 1.3.6 | BSD-3-Clause |
| libvorbis | 1.3.7 | BSD-3-Clause |
| Opus | 1.6.1 | BSD-3-Clause |
| opusfile | 0.12 | BSD-3-Clause |
| libopusenc | 0.3 | BSD-3-Clause |

Source: JUCE's own software bill of materials (`JUCE.spdx.json`, JUCE 9.0.6). Not included in diapason: Oboe (Android), the ASIO SDK (off by default), the AAX SDK, Box2D, CHOC, QuickJS and the OpenGL headers (modules diapason does not link).

## Fonts

Embedded in the plugin, under the SIL Open Font License 1.1:

| Font | Use |
|---|---|
| Barlow Semi Condensed (Medium, SemiBold) | Lettering |
| B612 Mono | Numbers |
