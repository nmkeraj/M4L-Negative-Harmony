# Negative Harmony

![Negative Harmony device with Root set to C](docs/device-duo.png)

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

**`Negative Harmony.amxd`** has both layouts in one device: the **Chrom / 5ths**
button at the top left flips the circle between them. The button shows the layout a click
switches *to*: *Chrom* while you see the circle of fifths (the default), *5ths* while you see
the chromatic circle. The choice is saved with your Live set.

![Negative Harmony](docs/device-duo.png)

If you only want one layout, there are two single-layout versions:

| `Negative Harmony Chromatic.amxd` | `Negative Harmony 5ths.amxd` |
|---|---|
| ![Chromatic circle](docs/device.png) | ![Circle of fifths](docs/device-co5.png) |
| Notes in chromatic order: C, C#, D, … | Notes as a circle of fifths: C, G, D, A, E, B, F#, C#, G#, D#, A#, F |

All three do exactly the same thing to your MIDI and have the same controls; only the
circle is laid out differently. In the circle of fifths, the mirror axis runs between
the root and its fifth (C and G for root C), so each note's negative-harmony partner
is its reflection across that line.

## Installation

1. Download `Negative Harmony.amxd` (both layouts, switchable), or one of the single-layout
   versions: `Negative Harmony Chromatic.amxd` or `Negative Harmony 5ths.amxd` (circle of fifths).
2. Drag it onto a MIDI track in Ableton Live, before the instrument.
3. Requires Live with Max for Live. It was last saved with Max 9.1.

## VST3 for other DAWs (Windows)

There is also a VST3 version of `Negative Harmony` for DAWs other than Live, such as
Reaper, Bitwig, Cubase, Studio One or FL Studio. It does the same thing and has the same
controls: Root, Mode, MIDI, Translate to, In/Out, Chrom / 5ths, ♭ / # and Info. Its window is
drawn like a classic circle of fifths: the notes of the key are white wedges with their chords
(for example I, ii, iii, IV, V, vi, vii° in Major and i, ii, ♭III, IV, v, vi°, ♭VII in Dorian) inside, and a
coloured band shows which chords are major, minor or diminished. The window can be resized
from its bottom-right corner.

![Negative Harmony VST3](docs/vst3.png)

1. Download `Negative-Harmony-VST3-Windows.zip` from the **Negative Harmony VST3 (Windows)**
   release on GitHub (Releases, on the right of the repository page) and unzip it.
2. Copy the `Negative Harmony.vst3` folder to `C:\Program Files\Common Files\VST3`.
3. Rescan plugins in your DAW.

The plugin is an instrument that makes no sound: it takes MIDI in and sends the mirrored
MIDI out. Use it where your DAW lets one plugin's MIDI output play another instrument:

- **Reaper**: put it in the track's FX chain before the instrument.
- **Bitwig**: put it before the instrument on the same track.
- **Cubase / Studio One / FL Studio**: put it on its own instrument track, then set the
  instrument's track (or channel) to take its MIDI input from Negative Harmony.

In Ableton Live, use the `.amxd` devices instead.

The source code is in `vst3/` (C++ with [JUCE](https://juce.com)). GitHub builds and tests it
on Windows on every change (`.github/workflows/vst3.yml`). The note logic is checked against
the Max for Live device for every note, Root and mode (`vst3/tests`).

## Controls

| Control | What it does |
|---|---|
| **Root** | The key of the mirror. Pick it from the menu, or **double-click** a note on the circle. The root note's letter turns orange. |
| **Mode** (menu, bottom left) | The mode of the key that starts on the Root: *Lydian*, *Major / Ionian* (the default), *Mixolydian*, *Dorian*, *N. Minor / Aeolian* (natural minor), *Phrygian* or *Locrian*. Notes outside it are faded on the circle, so A Major / Ionian fades C, D#, F, G and A#, and A N. Minor / Aeolian fades the black keys. In the VST3 you can also right-click the circle or the Root box for the same menu. The mirror itself doesn't change: a key is always mirrored around its Root and fifth, so with Root A, A minor chords become A major in every mode. |
| **MIDI** (tick box) | Tick it, then play any note in any octave: that note becomes the Root, it is not played, and the box unticks itself. Releasing a note you were already holding doesn't count. |
| **Translate to** (menu) | Which octave the mirrored note is played in. *Nearest Note* (default) keeps it within a fifth of the note you played, so parts stay in their register. *Higher Note* always puts it above the note you played. *Mirror* is an exact reflection across the axis (placed near E4): C major C4–E4–G4 becomes C minor C4–E♭4–G4, and rising lines fall. |
| **♭ / #** (button, top) | Shows what a click switches *to*: *♭* while notes are named with sharps (the default), *#* while they use flats. Black-key notes appear as sharps (C#, D#, …) or flats (Db, Eb, …) everywhere: on the circle, in the Root box and in the In/Out windows. Names only; the sound doesn't change. |
| **In / Out** | The last note coming in and the note sent out. Each window is coloured like the key it shows: white for white keys, black for black keys. **Single-click** a note on the circle to preview it: In shows that note (octave 3) and Out shows what it becomes, without sending any MIDI. |
| **Info** (tick box, top right) | Tick it to see pop-up tips when you hover over the controls; untick it (the default) to hide them. Its own tip always stays. Live's Info View (the ? button in Live) is separate and keeps working either way. |

### The circle

The 12 notes sit around a circle with C at the top. In `Negative Harmony.amxd` they go
round the circle of fifths (C, G, D, A, …) by default, or in chromatic order (C, C#, D, …)
after a click on **Chrom**. `Negative Harmony 5ths.amxd` always shows the circle of fifths and
`Negative Harmony Chromatic.amxd` always shows chromatic order. The white line is the
mirror axis, and the curves connect each note to its mirror across it. Both turn when
you change the Root. Notes that aren't in the key (Root plus Mode) are faded.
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

- `Negative Harmony.amxd`: the device, with both layouts (circle of fifths by default,
  chromatic after a click on **Chrom**; the choice is saved with the Live set).
- `Negative Harmony 5ths.amxd`: the same device, always a circle of fifths.
- `Negative Harmony Chromatic.amxd`: the same device, always in chromatic order.
- `docs/`: the preview pictures of the devices and of the VST3.
- `vst3/`: the VST3 version's source code and tests; `.github/workflows/vst3.yml` builds it for Windows.
- `tools/rotate_circle.py`: turns the note circle by a given angle by editing the
  `.amxd` file directly. It moves the buttons and lights and turns every frame of
  the line image, so they stay aligned. Example:

  ```sh
  python3 tools/rotate_circle.py "Negative Harmony Chromatic.amxd" out.amxd 30
  ```

  The angle is in degrees, clockwise. Requires Python 3 with Pillow.
- `tools/simulate.py`: runs note events through the patch's wiring and prints what
  comes out, so you can check the logic without opening Max. It takes one or more
  devices, for example `python3 tools/simulate.py *.amxd` to check all three.

## Further reading

- <https://www.quora.com/What-is-negative-harmony-in-music>
- <https://i.imgur.com/tMNyfze.jpg>
- <https://imgur.com/a/HGxfD>
