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
        check (lit && clear && p.heldInMask.load() == 0, "lights: E held lights E orange and D# blue; release clears; stray note-off lights nothing");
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

    // Mode: shown scale, chords and saved state; the notes that come out don't change
    {
        auto scale = [] (int m) { std::string r; for (int i = 0; i < 12; ++i) if (nh::inKey (i, m)) r += nh::noteName (i, false), r += ' '; return r; };
        auto nums  = [] (int m) { std::string r; for (int i = 0; i < 12; ++i) if (nh::inKey (i, m)) r += nh::numeral (i, m), r += ' '; return r; };
        check (scale (nh::Major) == "C D E F G A B " && scale (nh::Minor) == "C D D# F G G# A# " && scale (nh::Dorian) == "C D D# F G A A# "
               && scale (nh::Lydian) == "C D E F# G A B " && scale (nh::Mixolydian) == "C D E F G A A# " && scale (nh::Phrygian) == "C C# D# F G G# A# "
               && scale (nh::Locrian) == "C C# D# F F# G# A# ", "scales of all 7 modes on C");
        check (nums (nh::Major) == "I ii iii IV V vi vii\xc2\xb0 " && nums (nh::Dorian) == "i ii \xe2\x99\xadIII IV v vi\xc2\xb0 \xe2\x99\xadVII "
               && nums (nh::Lydian) == "I II iii \xe2\x99\xafiv\xc2\xb0 V vi vii ", "chord numerals: Major, Dorian, Lydian");
        auto labels = [] (int m) { std::string r; for (int i = 0; i < 12; ++i) if (nh::inKey (i, m)) r += nh::degreeLabel (i, m), r += ','; return r; };
        check (labels (nh::Major) == "I Maj,II min,III min,IV Maj,V Maj,VI min,VII dim," && labels (nh::Dorian) == "I min,II min,\xe2\x99\xadIII Maj,IV Maj,V min,VI dim,\xe2\x99\xadVII Maj,"
               && nh::degreeLabel (1, nh::Major).empty() && nh::relativeMinor (0) == 9 && nh::relativeMinor (7) == 4, "band labels (I Maj, II min, ...) and relative minors");
        NegativeHarmonyProcessor k;
        k.prepareToPlay (44100.0, 64);
        check (k.getKeyMode() == nh::Major, "mode defaults to Major");
        k.setParam (NegativeHarmonyProcessor::rootID, 9.0f);
        const auto a = run (k, { on (60) }); run (k, { off (60) });
        k.setParam (NegativeHarmonyProcessor::keyModeID, (float) nh::Phrygian);
        const auto b = run (k, { on (60) }); run (k, { off (60) });
        juce::MemoryBlock st; k.getStateInformation (st);
        NegativeHarmonyProcessor q; q.setStateInformation (st.getData(), (int) st.getSize());
        check (a.size() == 1 && b.size() == 1 && a[0].note == b[0].note && q.getKeyMode() == nh::Phrygian, "A Phrygian plays like A Major, and the mode is saved");
    }

    // Mouse: a single click on a note previews it, a double-click makes it the Root (both layouts, any window size)
    {
        NegativeHarmonyProcessor m;
        m.prepareToPlay (44100.0, 64);
        std::unique_ptr<juce::AudioProcessorEditor> ed (m.createEditor());
        auto src = juce::Desktop::getInstance().getMainMouseSource();
        int bad = 0, tried = 0;
        for (int scale = 1; scale <= 3; ++scale)
            for (int layout = 0; layout < 2; ++layout)
            {
                m.setParam (NegativeHarmonyProcessor::layoutID, (float) layout);
                ed->setSize ((int) NegativeHarmonyEditor::baseW * scale, (int) NegativeHarmonyEditor::baseH * scale);
                for (int pc = 0; pc < 12; ++pc)
                {
                    const int start = (pc + 5) % 12;
                    m.setParam (NegativeHarmonyProcessor::rootID, (float) start);
                    const float a = juce::MathConstants<float>::twoPi * (float) nh::slotOf (pc, layout == 0) / 12.0f;
                    const juce::Point<float> pos { (158.0f + 60.0f * std::sin (a)) * (float) scale, (84.5f - 60.0f * std::cos (a)) * (float) scale };
                    const auto now = juce::Time::getCurrentTime();
                    juce::MouseEvent click1 (src, pos, {}, 1.0f, 0, 0, 0, 0, ed.get(), ed.get(), now, pos, now, 1, false);
                    juce::MouseEvent click2 (src, pos, {}, 1.0f, 0, 0, 0, 0, ed.get(), ed.get(), now, pos, now, 2, false);
                    ed->mouseDown (click1); ed->mouseUp (click1);
                    const bool previewed = m.lastIn.load() == 60 + pc && m.getRoot() == start;
                    ed->mouseDown (click2); ed->mouseDoubleClick (click2); ed->mouseUp (click2);
                    m.flushPendingToParameters();
                    ++tried;
                    if (! previewed || m.getRoot() != pc) ++bad;
                }
            }
        std::printf ("      (%d double-clicks tried)\n", tried);
        check (bad == 0, "mouse: click previews the note, double-click sets the Root, on all 12 notes, both layouts, sizes 1x-3x");
        m.setParam (NegativeHarmonyProcessor::layoutID, 0.0f);
        m.setParam (NegativeHarmonyProcessor::rootID, 0.0f);
    }

    // Pictures of the window
    if (argc > 1)
    {
        const juce::File dir (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
        dir.createDirectory();
        auto shot = [&] (const char* name, int root, bool chrom, bool flats, int heldNote, int scale, int keyMode = 1)
        {
            NegativeHarmonyProcessor s;
            s.prepareToPlay (44100.0, 64);
            s.setParam (NegativeHarmonyProcessor::rootID, (float) root);
            s.setParam (NegativeHarmonyProcessor::layoutID, chrom ? 1.0f : 0.0f);
            s.setParam (NegativeHarmonyProcessor::noteNamesID, flats ? 1.0f : 0.0f);
            s.setParam (NegativeHarmonyProcessor::keyModeID, (float) keyMode);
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
        shot ("vst3-amaj.png", 9, false, false, 64, 4, nh::Major);
        shot ("vst3-amin.png", 9, false, false, 64, 4, nh::Minor);
        shot ("vst3-ddor.png", 2, false, false, -1, 4, nh::Dorian);
    }

    std::printf ("%s\n", failures == 0 ? "all plugin checks passed" : "SOME PLUGIN CHECKS FAILED");
    return failures == 0 ? 0 : 1;
}
