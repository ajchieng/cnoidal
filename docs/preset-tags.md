# Preset tags

Every factory sound in a pack carries at least two tags from this list, and Core sounds carry
them too. The browser's search matches them, and ASK uses them to pick the factory sounds a
request starts from. The bank checks every tag a factory sound carries, in a pack or not: it is
on this list, and an expression or engine tag is true of the sound.

The list lives in code in `Tools/PresetTags.h`. `CnoidalTool bank` (the `presets-code` test)
fails when this page and the code disagree, so change both together.

- **genre:** `techno`, `house`, `trance`, `dnb`, `dubstep`, `hip-hop`, `lo-fi`, `synthwave`, `ambient`, `cinematic`, `pop`, `experimental`, `electro`, `downtempo`, `chiptune`, `r&b`, `trap`, `drill`
- **character:** `warm`, `bright`, `dark`, `wide`, `gritty`, `clean`, `evolving`, `plucky`, `airy`, `metallic`, `soft`, `punchy`, `glassy`, `hollow`, `lush`, `deep`, `thin`, `dirty`, `detuned`, `analog`, `digital`, `vintage`, `organic`, `noisy`, `glitchy`, `smooth`, `aggressive`, `dreamy`, `eerie`, `percussive`, `rhythmic`, `sub`, `short`, `long`, `dry`
- **expression:** `velocity`, `mod-wheel`, `aftertouch`, `mpe`
- **engine:** `wavetable`, `sample`, `granular`, `fm`, `warp`, `parallel-filter`, `sequencer`, `arp`, `unison`, `cnoidal`, `glide`, `mono`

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
| `glide` | glide 60 ms or more into a note (shorter glides only smooth the join) |
| `mono` | play in the Mono or Legato voice mode |

A route counts whether the source drives the destination itself or scales another route (`via`).

Two of the unchecked tags have a working meaning. `dry` is a sound with little or no space at rest:
reverb and delay each off or at a mix of 10% or less (a macro may still add some). A genre is given
when the notes name it as a use ("for trap and drill melodies"). Smaller scenes such as pluggnb,
rage, jerk or phonk stay in the notes and are not tags: they date fast.
