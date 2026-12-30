# Preset tags

Every factory sound in a pack carries at least two tags from this list. The browser's search
matches them, and ASK uses them to pick the factory sounds a request starts from.

The list lives in code in `Tools/PresetTags.h`. `CnoidalTool bank` (the `presets-code` test)
fails when this page and the code disagree, so change both together.

- **genre:** `techno`, `house`, `trance`, `dnb`, `dubstep`, `hip-hop`, `lo-fi`, `synthwave`, `ambient`, `cinematic`, `pop`, `experimental`, `electro`, `downtempo`, `chiptune`
- **character:** `warm`, `bright`, `dark`, `wide`, `gritty`, `clean`, `evolving`, `plucky`, `airy`, `metallic`, `soft`, `punchy`, `glassy`, `hollow`, `lush`, `deep`, `thin`, `dirty`, `detuned`, `analog`, `digital`, `vintage`, `organic`, `noisy`, `glitchy`, `smooth`, `aggressive`, `dreamy`, `eerie`, `percussive`, `rhythmic`, `sub`, `short`, `long`
- **expression:** `velocity`, `mod-wheel`, `aftertouch`, `mpe`
- **engine:** `wavetable`, `sample`, `granular`, `fm`, `warp`, `parallel-filter`, `sequencer`, `arp`, `unison`, `cnoidal`

## What a tag promises

Genre and character tags are a matter of ear, and nothing checks them. Expression and engine tags
are facts, and the bank refuses a sound whose tag is not true of it:

| Tag | The sound has to |
| --- | --- |
| `velocity` | have a route from Velocity |
| `mod-wheel` | have a route from the mod wheel |
| `aftertouch` | have a route from aftertouch |
| `mpe` | switch MPE on |
| `wavetable`, `sample`, `granular` | play an oscillator of that kind |
| `fm` | frequency-modulate an oscillator (a set amount or a route) |
| `warp` | warp an oscillator (a mode, and an amount or a route) |
| `parallel-filter` | run both filters, side by side |
| `sequencer` | have a route from S1 or S2 |
| `arp` | switch the arpeggiator on |
| `unison` | play an oscillator with more than one voice |
| `cnoidal` | play a table from the Cnoidal group |

A route counts whether the source drives the destination itself or scales another route (`via`).
