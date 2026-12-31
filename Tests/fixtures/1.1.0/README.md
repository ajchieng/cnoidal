# Files saved by Soliton 1.1.0

The `state` test (`CnoidalTool state`) loads these and checks that every setting in them comes back
as it was saved, and that each sound plays. They were written by the 1.1.0 release's own code
(commit `391081a`, built with a small extra command in a scratch copy), not made by hand:

| File | What it is |
|---|---|
| `Acid Arp.state` | a session with the factory preset Acid Arp loaded, the window at 85 % and the third page open |
| `Glass Steps.state` | a session with Glass Steps, which plays factory samples |
| `Dream Sequence, edited.state` | Dream Sequence after edits: four settings moved (voice mode among them), a macro renamed, author and notes set (quotes, accents, two lines), a route added from LFO 2 through the mod wheel, LFO 3 drawn, two effects swapped, and an imported wavetable on oscillator B |
| `Edited Dream.solpreset` | the same sound saved as a user preset |
| `Arp - Acid Arp.solpreset` | the factory preset file as 1.1.0 shipped it |
| `Kick 808.state`, `Solina.state` | sessions with two factory presets that have since been renamed (Kick Boom, Seventies Ensemble): they must load with the name they were saved under |

When a release is made, add a folder like this one for it.
