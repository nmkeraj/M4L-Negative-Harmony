// Negative harmony note logic, shared by the plugin and the tests.
// It does the same as the Max for Live device (checked against tests/oracle.txt).
#pragma once

namespace nh
{
enum Mode { Higher = 0, Nearest = 1, Mirror = 2 };

inline int mod12 (int x) { return ((x % 12) + 12) % 12; }

// The mirrored note for MIDI note n (0..127), with root 0..11 (0 = C) and a Mode.
// Pitch class: out = 2*root + 7 - n (mod 12), so in C the axis lies between Eb and E.
inline int mapNote (int n, int root, int mode)
{
    // Shift for each note, indexed by (n - root - 6) mod 12, keeping the result
    // within a fifth of the note played.
    static const int nearest[12] = { 7, 5, 3, 1, -1, -3, -5, -7, 3, 1, -1, -3 };
    int out;

    if (mode == Mirror)
        out = 127 + 2 * root - (root > 5 ? 24 : 0) - n;   // exact reflection around E4
    else
    {
        int shift = nearest[mod12 (n - root - 6)];
        if (mode == Higher)
            shift = mod12 (shift);                         // always at or above the note played
        out = n + shift;
    }

    while (out > 127) out -= 12;
    while (out < 0)   out += 12;
    return out;
}

// Is the note `interval` semitones above the root part of the major (or natural minor) scale?
inline bool inKey (int interval, bool minor)
{
    const int mask = minor ? 0x5AD : 0xAB5;   // minor: 0 2 3 5 7 8 10, major: 0 2 4 5 7 9 11
    return (mask >> mod12 (interval)) & 1;
}

// The chord built on that scale note: 0 major, 1 minor, 2 diminished, -1 not in the key.
inline int chordType (int interval, bool minor)
{
    switch (mod12 (interval))
    {
        case 0:  return minor ? 1 : 0;
        case 2:  return minor ? 2 : 1;
        case 3:  return minor ? 0 : -1;
        case 4:  return minor ? -1 : 1;
        case 5:  return minor ? 1 : 0;
        case 7:  return minor ? 1 : 0;
        case 8:  return minor ? 0 : -1;
        case 9:  return minor ? -1 : 1;
        case 10: return minor ? 0 : -1;
        case 11: return minor ? -1 : 2;
        default: return -1;
    }
}

// Roman numeral of that chord (UTF-8), or nullptr.
inline const char* numeral (int interval, bool minor)
{
    static const char* maj[12] = { "I", nullptr, "ii", nullptr, "iii", "IV", nullptr, "V", nullptr, "vi", nullptr, "vii\xc2\xb0" };
    static const char* min[12] = { "i", nullptr, "ii\xc2\xb0", "III", nullptr, "iv", nullptr, "v", "VI", nullptr, "VII", nullptr };
    return (minor ? min : maj)[mod12 (interval)];
}

// Where a pitch class sits on the circle: 0 is the top, counted clockwise in 30 degree steps.
inline int slotOf (int pc, bool fifths) { return fifths ? mod12 (7 * pc) : mod12 (pc); }

// The mirror axis on the circle, as a slot number (always half-way between two slots).
inline double axisSlot (int root, bool fifths)
{
    const int c = fifths ? mod12 (2 * root + 1) : mod12 (2 * root + 7);
    return c / 2.0;
}

inline bool isBlackKey (int pc)
{
    pc = mod12 (pc);
    return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
}

inline const char* noteName (int pc, bool flats)
{
    static const char* sharp[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* flat[12]  = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
    return (flats ? flat : sharp)[mod12 (pc)];
}

// Octave number as Ableton Live shows it: note 60 is C3.
inline int liveOctave (int n) { return n / 12 - 2; }
} // namespace nh
