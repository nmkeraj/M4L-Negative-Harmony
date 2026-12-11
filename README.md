# Negative Harmony Mod

![Negative Harmony Mod device with Root set to C](docs/device.png)

*Preview of the device with Root set to C, drawn from the device file.*

A Max for Live MIDI effect for Ableton Live that turns every incoming note into its
**negative harmony** mirror, live, as you play.

Negative harmony is a theory based on the work of Ernst Levy, recently made popular
by Jacob Collier. It reflects each note across an axis that sits between the minor
third and the major third of the chosen key. In C, the axis lies between E♭ and E,
so:

| In  | C | C# | D | D# | E  | F | F# | G | G# | A  | A# | B  |
|-----|---|----|---|----|----|---|----|---|----|----|----|----|
| Out | G | F# | F | E  | D# | D | C# | C | B  | A# | A  | G# |

Major chords become minor chords, V7 becomes iv-type sounds, and so on, while the
voice leading stays smooth.

## Three versions

| `Negative Harmony Mod.amxd` | `Negative Harmony Mod Co5.amxd` |
|---|---|
| ![Chromatic circle](docs/device.png) | ![Circle of fifths](docs/device-co5.png) |
| Notes in chromatic order: C, C#, D, … | Notes as a circle of fifths: C, G, D, A, E, B, F#, C#, G#, D#, A#, F |

**`Negative Harmony Mod Duo.amxd`** has both layouts in one device: the **Co5 | Chrom**
switch at the top flips the circle between them (Co5 is the default, and the choice
is saved with your Live set).

![Duo device](docs/device-duo.png)

All three do exactly the same thing to your MIDI and have the same controls; only the
circle is laid out differently. In the circle of fifths, the mirror axis runs between
the root and its fifth (C and G for root C), so each note's negative-harmony partner
is its reflection across that line.

## Installation

1. Download `Negative Harmony Mod Duo.amxd` (both layouts, switchable), or one of the single-layout
   versions: `Negative Harmony Mod.amxd` (chromatic) or `Negative Harmony Mod Co5.amxd` (circle of fifths).
2. Drag it onto a MIDI track in Ableton Live, before the instrument.
3. Requires Live with Max for Live. It was last saved with Max 9.1.

## Controls

| Control | What it does |
|---|---|
| **Root** | The key of the mirror. Pick it from the menu, or **double-click** a note on the circle. The root note's letter turns orange. |
| **MIDI** (tick box) | Tick it, then play any note in any octave: that note becomes the Root, it is not played, and the box unticks itself. Releasing a note you were already holding doesn't count. |
| **Translate to** (menu) | Which octave the mirrored note is played in. *Nearest Note* (default) keeps it within a fifth of the note you played, so parts stay in their register. *Higher Note* always puts it above the note you played. *Mirror* is an exact reflection across the axis (placed near E4): C major C4–E4–G4 becomes C minor C4–E♭4–G4, and rising lines fall. |
| **# / ♭** | Shows black-key notes as sharps (C#, D#, …) or flats (Db, Eb, …) everywhere: on the circle, in the Root box and in the In/Out windows. Names only; the sound doesn't change. |
| **In / Out** | The last note coming in and the note sent out. Each window is coloured like the key it shows: white for white keys, black for black keys. **Single-click** a note on the circle to preview it: In shows that note (octave 3) and Out shows what it becomes, without sending any MIDI. |

### The circle

The 12 notes sit around a circle with C at the top. In `Negative Harmony Mod.amxd`
they go in chromatic order (C, C#, D, …); in `Negative Harmony Mod Co5.amxd` they go
round the circle of fifths (C, G, D, A, …). `Negative Harmony Mod Duo.amxd` can show
either: use the **Co5 | Chrom** switch at the top (Co5 by default; the choice is saved
with your Live set). The white line is the mirror axis, and the curves connect each
note to its mirror across it. Both turn when you change the Root.
A blue light shows the note coming in, and the orange light shows the note going out.

## How it works

`midiin → midiparse →` the note minus (Root + 6) is looked up in a `coll` table. The
table gives two shifts for each note: one for *Nearest*, one for *Higher*. The chosen
shift is added to the note (in *Mirror* mode the note is instead reflected across the
axis directly), and the result is folded by an octave if it would fall
outside 0–127. The device remembers which note each key sent, so a note-off always
stops the note that was actually played, even if you change the Root while holding
notes. The result goes `→ midiformat → midiout`. Velocity and all non-note MIDI
pass through unchanged.

## Repository

- `Negative Harmony Mod.amxd`: the device, with the notes in chromatic order.
- `Negative Harmony Mod Co5.amxd`: the same device, with the notes laid out as a
  circle of fifths.
- `Negative Harmony Mod Duo.amxd`: both layouts in one device, switched with
  **Co5 | Chrom** (Co5 by default, saved with the Live set).
- `docs/`: the preview images of the three devices.
- `tools/rotate_circle.py`: turns the note circle by a given angle by editing the
  `.amxd` file directly. It moves the buttons and lights and turns every frame of
  the line image, so they stay aligned. Example:

  ```sh
  python3 tools/rotate_circle.py "Negative Harmony Mod.amxd" out.amxd 30
  ```

  The angle is in degrees, clockwise. Requires Python 3 with Pillow.
- `tools/simulate.py`: runs note events through the patch's wiring and prints what
  comes out, so you can check the logic without opening Max. It takes one or more
  devices, for example `python3 tools/simulate.py *.amxd` to check all three.

## Further reading

- <https://www.quora.com/What-is-negative-harmony-in-music>
- <https://i.imgur.com/tMNyfze.jpg>
- <https://imgur.com/a/HGxfD>
