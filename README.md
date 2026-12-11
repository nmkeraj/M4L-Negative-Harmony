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

## Installation

1. Download `Negative Harmony Mod.amxd`.
2. Drag it onto a MIDI track in Ableton Live, before the instrument.
3. Requires Live with Max for Live. It was last saved with Max 9.1.

## Controls

| Control | What it does |
|---|---|
| **Root** | The key of the mirror. Pick it from the menu, or click any note on the circle. The root note's letter turns orange. |
| **Root from MIDI** | A switch; it lights up when on. When **on**, playing one of the lowest 12 MIDI notes (C-2 to B-2) sets the Root, so you can change key from a clip or keyboard. Those notes are used only to set the Root and are not played. When off, every note is mirrored. It does not turn the effect on or off; that's the device's own power button. |
| **Translate to: Higher Note / Nearest Note** | Where the mirrored note lands. *Nearest Note* keeps it within about a fifth of the original. *Higher Note* always puts it at or above the original. |
| **In / Out** | Shows the last incoming note and the note sent out. |

### The circle

The 12 notes are laid out in chromatic order, with C at the top. The white line is the
mirror axis, and the curves connect each note to its mirror across it. Both turn when
you change the Root.
A blue light shows the note coming in, and the orange light shows the note going out.

## How it works

`midiin → midiparse →` the note minus (Root + 6) is looked up in a `coll` table. The
table gives two shifts for each note: one for *Nearest*, one for *Higher*. The chosen
shift is added to the note, and the result is folded by an octave if it would fall
outside 0–127. The device remembers which note each key sent, so a note-off always
stops the note that was actually played, even if you change the Root while holding
notes. The result goes `→ midiformat → midiout`. Velocity and all non-note MIDI
pass through unchanged.

## Repository

- `Negative Harmony Mod.amxd`: the device.
- `tools/rotate_circle.py`: turns the note circle by a given angle by editing the
  `.amxd` file directly. It moves the buttons and lights and turns every frame of
  the line image, so they stay aligned. Example:

  ```sh
  python3 tools/rotate_circle.py "Negative Harmony Mod.amxd" out.amxd 30
  ```

  The angle is in degrees, clockwise. Requires Python 3 with Pillow.
- `tools/simulate.py`: runs note events through the patch's wiring and prints what
  comes out, so you can check the logic without opening Max.

## Further reading

- <https://www.quora.com/What-is-negative-harmony-in-music>
- <https://i.imgur.com/tMNyfze.jpg>
- <https://imgur.com/a/HGxfD>
