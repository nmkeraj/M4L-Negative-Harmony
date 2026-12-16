// Negative harmony note logic, shared by the plugin and the tests.
// It does the same as the Max for Live device (checked against tests/oracle.txt).
#pragma once

#include <string>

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

// The seven modes, from brightest to darkest (the order of the Mode menu).
enum KeyMode { Lydian = 0, Major, Mixolydian, Dorian, Minor, Phrygian, Locrian };
inline const char* modeName (int m)
{
    static const char* n[7] = { "Lydian", "Major / Ionian", "Mixolydian", "Dorian", "N. Minor / Aeolian", "Phrygian", "Locrian" };
    return n[m < 0 || m > 6 ? 1 : m];
}

// How far above the Root the major key with the same notes starts (Dorian on D: C major, 10 semitones up).
inline int relativeMajor (int m)
{
    static const int off[7] = { 7, 0, 5, 10, 3, 8, 1 };
    return off[m < 0 || m > 6 ? 1 : m];
}

// Is the note `interval` semitones above the Root part of the mode's scale?
inline bool inKey (int interval, int m)
{
    return (0xAB5 >> mod12 (interval - relativeMajor (m))) & 1;   // major scale: 0 2 4 5 7 9 11
}

// The chord built on that scale note: 0 major, 1 minor, 2 diminished, -1 not in the key.
inline int chordType (int interval, int m)
{
    static const int t[12] = { 0, -1, 1, -1, 1, 0, -1, 0, -1, 1, -1, 2 };
    return t[mod12 (interval - relativeMajor (m))];
}

// Roman numeral of that chord counted from the Root, with a flat or sharp where the degree differs
// from the major scale (Dorian: i ii bIII IV v vi° bVII). UTF-8; empty if the note isn't in the key.
inline std::string numeral (int interval, int m)
{
    interval = mod12 (interval);
    if (! inKey (interval, m)) return {};
    static const int  ref[7]    = { 0, 2, 4, 5, 7, 9, 11 };
    static const char* upper[7] = { "I", "II", "III", "IV", "V", "VI", "VII" };
    static const char* lower[7] = { "i", "ii", "iii", "iv", "v", "vi", "vii" };
    int degree = 0;
    for (int i = 0; i < interval; ++i)
        if (inKey (i, m)) ++degree;
    const int type = chordType (interval, m);
    std::string s;
    if (interval - ref[degree] < 0) s += "\xe2\x99\xad";
    if (interval - ref[degree] > 0) s += "\xe2\x99\xaf";
    s += type == 0 ? upper[degree] : lower[degree];
    if (type == 2) s += "\xc2\xb0";
    return s;
}

// The same chord as a band label: upper-case numeral and its type (Dorian: I min, II min, bIII Maj, ...).
inline std::string degreeLabel (int interval, int m)
{
    std::string s = numeral (interval, m);
    if (s.empty()) return s;
    const auto deg = s.find ("\xc2\xb0");
    if (deg != std::string::npos) s.erase (deg);
    for (auto& ch : s)
        if (ch == 'i' || ch == 'v') ch = (char) (ch - 'a' + 'A');
    const int type = chordType (interval, m);
    return s + (type == 0 ? " Maj" : type == 1 ? " min" : " dim");
}

// The relative minor key of a major key on this note (C -> A, G -> E).
inline int relativeMinor (int pc) { return mod12 (pc + 9); }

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
