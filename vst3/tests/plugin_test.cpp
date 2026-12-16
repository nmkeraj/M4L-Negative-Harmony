// Runs MIDI through the real plugin processor and checks what comes out.
// With an argument it also saves pictures of the window: nh_plugin_test out-folder
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/NegHarmony.h"
#include <cstdio>
#include <string>
#include <vector>

namespace
{
int failures = 0;

void check (bool ok, const char* what)
{
    std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (! ok) ++failures;
}

struct Ev { bool on; int ch, note, vel; };

std::vector<Ev> run (NegativeHarmonyProcessor& p, std::initializer_list<juce::MidiMessage> in)
{
    juce::AudioBuffer<float> audio (2, 64);
    juce::MidiBuffer midi;
    int pos = 0;
    for (auto& m : in) midi.addEvent (m, pos++);
    p.processBlock (audio, midi);
    std::vector<Ev> out;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOnOrOff())
            out.push_back ({ m.isNoteOn(), m.getChannel(), m.getNoteNumber(), m.getVelocity() });
    }
    return out;
}

juce::MidiMessage on (int n, int ch = 1)  { return juce::MidiMessage::noteOn (ch, n, (juce::uint8) 100); }
juce::MidiMessage off (int n, int ch = 1) { return juce::MidiMessage::noteOff (ch, n); }
bool is (const std::vector<Ev>& v, bool isOn, int note, int ch = 1) { return v.size() == 1 && v[0].on == isOn && v[0].note == note && v[0].ch == ch; }
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    NegativeHarmonyProcessor p;
    p.prepareToPlay (44100.0, 64);

    // Defaults
    check (p.getRoot() == 0 && p.getMode() == nh::Nearest && p.isFifths() && ! p.useFlats() && ! p.infoOn() && ! p.midiRootTicked(),
           "defaults: Root C, Nearest Note, 5ths, sharps, Info off, MIDI off");

    // Every note in every mode and root, through the processor
    int bad = 0;
    for (int mode = 0; mode < 3; ++mode)
        for (int root = 0; root < 12; ++root)
        {
            p.setParam (NegativeHarmonyProcessor::translateID, (float) mode);
            p.setParam (NegativeHarmonyProcessor::rootID, (float) root);
            for (int n = 0; n < 128; ++n)
            {
                const auto a = run (p, { on (n) });
                const auto b = run (p, { off (n) });
                const int m = nh::mapNote (n, root, mode);
                if (! is (a, true, m) || ! is (b, false, m)) ++bad;
            }
        }
    check (bad == 0, "every note in every mode and root comes out mirrored, and its note-off matches");

    p.setParam (NegativeHarmonyProcessor::translateID, 1.0f);
    p.setParam (NegativeHarmonyProcessor::rootID, 0.0f);

    // Root changes while a note is held: the note-off still ends the note that was sent
    {
        const auto a = run (p, { on (64) });
        p.setParam (NegativeHarmonyProcessor::rootID, 2.0f);
        const auto b = run (p, { off (64) });
        check (is (a, true, 63) && is (b, false, 63), "hold E4, change Root to D, release: the same D#4 is released");
        p.setParam (NegativeHarmonyProcessor::rootID, 0.0f);
    }

    // Velocity and channel are kept
    {
        juce::AudioBuffer<float> audio (2, 64);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (5, 60, (juce::uint8) 37), 0);
        p.processBlock (audio, midi);
        bool ok = false;
        for (const auto meta : midi) { auto m = meta.getMessage(); ok = m.getChannel() == 5 && m.getVelocity() == 37 && m.getNoteNumber() == 55; }
        run (p, { off (60, 5) });
        check (ok, "channel and velocity are kept");
    }

    // MIDI box: next note sets the Root, is not played, and the box unticks
    {
        p.setParam (NegativeHarmonyProcessor::midiRootID, 1.0f);
        const auto a = run (p, { on (67) });
        const auto b = run (p, { off (67) });
        p.flushPendingToParameters();
        check (a.empty() && b.empty(), "MIDI ticked: G4 is swallowed, note-on and note-off");
        check (p.getRoot() == 7 && ! p.midiRootTicked(), "MIDI ticked: Root becomes G and the box unticks");
        const auto c = run (p, { on (67) });
        run (p, { off (67) });
        check (is (c, true, 62), "the next G4 is mirrored in G (to D4)");
        p.setParam (NegativeHarmonyProcessor::rootID, 0.0f);
    }

    // A second note in the same block after the Root note is mirrored in the new Root
    {
        p.setParam (NegativeHarmonyProcessor::midiRootID, 1.0f);
        const auto a = run (p, { on (62), on (62 + 12) });
        run (p, { off (62), off (74) });
        p.flushPendingToParameters();
        check (is (a, true, nh::mapNote (74, 2, nh::Nearest)), "MIDI ticked: D sets Root, the next note in the same block uses D");
        p.setParam (NegativeHarmonyProcessor::rootID, 0.0f);
    }

    // Releasing a note held before ticking doesn't count
    {
        const auto a = run (p, { on (60) });
        p.setParam (NegativeHarmonyProcessor::midiRootID, 1.0f);
        const auto b = run (p, { off (60) });
        check (is (a, true, 55) && is (b, false, 55) && p.midiRootTicked() && p.getRoot() == 0,
               "holding C4, tick, release C4: released normally, box stays ticked");
        run (p, { on (30) });
        run (p, { off (30) });
        p.flushPendingToParameters();
        check (p.getRoot() == 6 && ! p.midiRootTicked(), "then F#1 sets Root to F#");
        p.setParam (NegativeHarmonyProcessor::rootID, 0.0f);
    }

    // Other MIDI passes through
    {
        juce::AudioBuffer<float> audio (2, 64);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, 99), 0);
        midi.addEvent (juce::MidiMessage::pitchWheel (1, 9000), 1);
        p.processBlock (audio, midi);
        int cc = 0, pb = 0;
        for (const auto meta : midi) { auto m = meta.getMessage(); cc += m.isController(); pb += m.isPitchWheel(); }
        check (cc == 1 && pb == 1, "controllers and pitch bend pass through");
    }

    // Lights follow held notes
    {
        run (p, { on (64) });
        const bool lit = p.heldInMask.load() == (1u << 4) && p.heldOutMask.load() == (1u << 3);
        run (p, { off (64) });
        const bool clear = p.heldInMask.load() == 0 && p.heldOutMask.load() == 0;
        run (p, { off (50) });   // a stray note-off
        check (lit && clear && p.heldInMask.load() == 0, "lights: E held lights E blue and D# orange; release clears; stray note-off lights nothing");
    }

    // Preview from a click: no MIDI, In/Out show the note in octave 3 and its partner
    {
        p.preview (9);
        check (p.lastIn.load() == 69 && p.lastOut.load() == nh::mapNote (69, 0, nh::Nearest), "click A: In A3, Out its partner");
    }

    // Settings are saved and restored
    {
        p.setParam (NegativeHarmonyProcessor::rootID, 9.0f);
        p.setParam (NegativeHarmonyProcessor::translateID, 2.0f);
        p.setParam (NegativeHarmonyProcessor::layoutID, 1.0f);
        p.setParam (NegativeHarmonyProcessor::noteNamesID, 1.0f);
        p.setParam (NegativeHarmonyProcessor::infoID, 1.0f);
        juce::MemoryBlock state;
        p.getStateInformation (state);
        NegativeHarmonyProcessor q;
        q.setStateInformation (state.getData(), (int) state.getSize());
        check (q.getRoot() == 9 && q.getMode() == 2 && ! q.isFifths() && q.useFlats() && q.infoOn(), "settings are saved with the project");
    }

    // Key mode: shown scale, chords and saved state; the notes that come out don't change
    {
        check (! nh::inKey (1, false) && nh::inKey (3, true) && ! nh::inKey (4, true) && nh::inKey (4, false), "scale: minor has the minor third, major the major third");
        check (std::string (nh::numeral (0, true)) == "i" && std::string (nh::numeral (3, true)) == "III" && nh::numeral (4, true) == nullptr
               && nh::chordType (2, true) == 2 && nh::chordType (11, false) == 2, "minor numerals: i, III, ii\xc2\xb0 diminished");
        int inMaj = 0, inMin = 0;
        for (int i = 0; i < 12; ++i) { inMaj += nh::inKey (i, false); inMin += nh::inKey (i, true); }
        check (inMaj == 7 && inMin == 7, "seven notes in each scale");
        NegativeHarmonyProcessor k;
        k.prepareToPlay (44100.0, 64);
        check (! k.isMinor(), "key mode defaults to major");
        k.setParam (NegativeHarmonyProcessor::rootID, 9.0f);
        const auto a = run (k, { on (60) }); run (k, { off (60) });
        k.setParam (NegativeHarmonyProcessor::keyModeID, 1.0f);
        const auto b = run (k, { on (60) }); run (k, { off (60) });
        juce::MemoryBlock st; k.getStateInformation (st);
        NegativeHarmonyProcessor q; q.setStateInformation (st.getData(), (int) st.getSize());
        check (k.isMinor() && a.size() == 1 && b.size() == 1 && a[0].note == b[0].note && q.isMinor(), "A min: same output note as A Maj, and minor is saved");
    }

    // Pictures of the window
    if (argc > 1)
    {
        const juce::File dir (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
        dir.createDirectory();
        auto shot = [&] (const char* name, int root, bool chrom, bool flats, int heldNote, int scale, bool minor = false)
        {
            NegativeHarmonyProcessor s;
            s.prepareToPlay (44100.0, 64);
            s.setParam (NegativeHarmonyProcessor::rootID, (float) root);
            s.setParam (NegativeHarmonyProcessor::layoutID, chrom ? 1.0f : 0.0f);
            s.setParam (NegativeHarmonyProcessor::noteNamesID, flats ? 1.0f : 0.0f);
            s.setParam (NegativeHarmonyProcessor::keyModeID, minor ? 1.0f : 0.0f);
            if (heldNote >= 0) run (s, { on (heldNote) });
            std::unique_ptr<juce::AudioProcessorEditor> ed (s.createEditor());
            ed->setSize ((int) NegativeHarmonyEditor::baseW * scale, (int) NegativeHarmonyEditor::baseH * scale);
            auto img = ed->createComponentSnapshot (ed->getLocalBounds());
            juce::FileOutputStream os (dir.getChildFile (name));
            os.setPosition (0); os.truncate();
            juce::PNGImageFormat().writeImageToStream (img, os);
            std::printf ("saved %s\n", dir.getChildFile (name).getFullPathName().toRawUTF8());
        };
        shot ("vst3-5ths.png", 0, false, false, 57, 4);
        shot ("vst3-chrom.png", 9, true, true, 64, 4);
        shot ("vst3-amaj.png", 9, false, false, 64, 4, false);
        shot ("vst3-amin.png", 9, false, false, 64, 4, true);
    }

    std::printf ("%s\n", failures == 0 ? "all plugin checks passed" : "SOME PLUGIN CHECKS FAILED");
    return failures == 0 ? 0 : 1;
}
