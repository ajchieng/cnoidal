# Third-party software

Cnoidal itself is free software under the GNU Affero General Public License, version 3 (see
[LICENSE](LICENSE)). It is built with the components below. JUCE and clap-juce-extensions are
not stored in this repository: `scripts/bootstrap.sh` fetches them, and CLAP itself arrives
with the latter. The IBM Plex font files are in `Assets/Fonts`.

| Component | Used for | Licence |
| --- | --- | --- |
| [JUCE](https://juce.com) 8.0.18-security | plug-in formats, windows, drawing, audio file reading | AGPLv3 or the commercial JUCE licence (`JUCE/LICENSE.md`); Cnoidal uses the AGPLv3 |
| [clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions) | the CLAP format | MIT |
| [CLAP](https://github.com/free-audio/clap) and clap-helpers | the CLAP format | MIT |
| [IBM Plex](https://github.com/IBM/plex) Sans Condensed and Mono | interface typefaces | SIL Open Font License 1.1 (`Assets/Fonts/IBM-Plex-LICENSE.txt`) |
| [LAION-CLAP](https://github.com/LAION-AI/CLAP), the checkpoint [laion/clap-htsat-unfused](https://huggingface.co/laion/clap-htsat-unfused) (not the CLAP plug-in format) | ASK's sound search: `Assets/Assist/clap-bank.bin` holds the model's text head and the factory sounds as its audio half heard them; its text half runs on a second llama-server and is not in this repository (`scripts/clap/README.md`) | Apache 2.0 (`LICENSES/Apache-2.0.txt`). The model was trained on LAION-Audio-630K and other datasets whose sources carry their own licences; the model's licence does not pass those on |

JUCE in turn bundles third-party code that ends up in the binary, each part under its own
licence:

| Component | Used for | Licence |
| --- | --- | --- |
| VST 3 SDK 3.8 (Steinberg) | the VST3 format | MIT |
| AudioUnitSDK (Apple) | the Audio Unit format | Apache 2.0 |
| libFLAC (Xiph.Org) | reading FLAC samples | BSD |
| libogg, libvorbis (Xiph.Org) | reading Ogg Vorbis samples | BSD |
| zlib | compression of saved sessions | zlib |
| libpng | image decoding | zlib / libpng |
| libjpeg (Independent JPEG Group) | image decoding | IJG |
| HarfBuzz | text layout | "Old MIT" |
| SheenBidi | text layout | Apache 2.0 |

`cmake/Licences.cmake` reads the licence texts from the copies of these libraries that are
actually compiled and collects them into `Cnoidal Licences.txt`, which is built into the
plug-in; `•••` > Licences in the plug-in's window opens it. If you change the JUCE version and a
text is no longer where it was, the configure step stops and says which (a Debug build only warns).

VST is a registered trademark of Steinberg Media Technologies GmbH. CLAP is a trademark of
Bitwig GmbH. Audio Units, Logic Pro, GarageBand and MainStage are trademarks of Apple Inc.
Other product names in the documentation belong to their owners
and are mentioned only to say which hosts the plug-in works with.

Everything that makes sound in Cnoidal (the engine, the wavetables, the built-in samples and
the factory presets) is original to this project. No third-party audio is included.
