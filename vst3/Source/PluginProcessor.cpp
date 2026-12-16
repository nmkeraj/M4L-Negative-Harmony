#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "NegHarmony.h"

static juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { NegativeHarmonyProcessor::rootID, 1 }, "Root",
                    StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { NegativeHarmonyProcessor::translateID, 1 }, "Translate to",
                    StringArray { "Higher Note", "Nearest Note", "Mirror" }, 1));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { NegativeHarmonyProcessor::midiRootID, 1 }, "MIDI Root", false));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { NegativeHarmonyProcessor::layoutID, 1 }, "Circle layout",
                    StringArray { "5ths", "Chrom" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { NegativeHarmonyProcessor::noteNamesID, 1 }, "Note names",
                    StringArray { "Sharps", "Flats" }, 0));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { NegativeHarmonyProcessor::infoID, 1 }, "Info", false));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { NegativeHarmonyProcessor::keyModeID, 1 }, "Mode",
                    StringArray { "Lydian", "Major / Ionian", "Mixolydian", "Dorian", "N. Minor / Aeolian", "Phrygian", "Locrian" }, 1));
    return layout;
}

NegativeHarmonyProcessor::NegativeHarmonyProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "NegativeHarmony", createLayout())
{
    rootParam      = dynamic_cast<juce::AudioParameterChoice*> (params.getParameter (rootID));
    translateParam = dynamic_cast<juce::AudioParameterChoice*> (params.getParameter (translateID));
    midiRootParam  = dynamic_cast<juce::AudioParameterBool*>   (params.getParameter (midiRootID));
    resetNotes();
    startTimerHz (30);
}

NegativeHarmonyProcessor::~NegativeHarmonyProcessor() { stopTimer(); }

int  NegativeHarmonyProcessor::getRoot() const        { return rootParam->getIndex(); }
int  NegativeHarmonyProcessor::getMode() const        { return translateParam->getIndex(); }
bool NegativeHarmonyProcessor::isFifths() const       { return params.getRawParameterValue (layoutID)->load() < 0.5f; }
bool NegativeHarmonyProcessor::useFlats() const       { return params.getRawParameterValue (noteNamesID)->load() > 0.5f; }
bool NegativeHarmonyProcessor::infoOn() const         { return params.getRawParameterValue (infoID)->load() > 0.5f; }
int  NegativeHarmonyProcessor::getKeyMode() const     { return juce::roundToInt (params.getRawParameterValue (keyModeID)->load()); }
bool NegativeHarmonyProcessor::midiRootTicked() const { return midiRootParam->get(); }

void NegativeHarmonyProcessor::setParam (const char* id, float plainValue)
{
    if (auto* p = params.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
        p->endChangeGesture();
    }
}

void NegativeHarmonyProcessor::preview (int pc)
{
    const int n = 60 + nh::mod12 (pc);
    lastIn  = n;
    lastOut = nh::mapNote (n, getRoot(), getMode());
    ++displayCounter;
}

void NegativeHarmonyProcessor::flushPendingToParameters()
{
    int r = pendingRoot.load();
    if (r >= 0)
    {
        if (r != getRoot())
            setParam (rootID, (float) r);
        pendingRoot.compare_exchange_strong (r, -1);   // only clear it if no newer Root came in meanwhile
    }

    if (pendingUntick.exchange (false) && midiRootParam->get())
        setParam (midiRootID, 0.0f);
}

void NegativeHarmonyProcessor::resetNotes()
{
    for (auto& ch : sounding)
        ch.fill (notHeld);
    heldInMask = 0;
    heldOutMask = 0;
}

void NegativeHarmonyProcessor::prepareToPlay (double, int)
{
    resetNotes();
}

bool NegativeHarmonyProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono() || out.isDisabled();
}

void NegativeHarmonyProcessor::updateMasks()
{
    uint32_t in = 0, out = 0;
    for (auto& ch : sounding)
        for (int n = 0; n < 128; ++n)
            if (ch[(size_t) n] >= 0)
            {
                in  |= 1u << nh::mod12 (n);
                out |= 1u << nh::mod12 (ch[(size_t) n]);
            }
    if (in != heldInMask.load() || out != heldOutMask.load())
    {
        heldInMask = in;
        heldOutMask = out;
        ++displayCounter;
    }
}

void NegativeHarmonyProcessor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    audio.clear();   // this plugin makes no sound; it only sends MIDI

    // Root: follow the parameter whenever it changes (host automation, the window).
    // (While a Root set by MIDI is still waiting to reach the parameter, the parameter is out of date.)
    const int paramRoot = getRoot();
    if (pendingRoot.load() < 0 && paramRoot != lastSeenRootParam)
    {
        currentRoot = paramRoot;
        lastSeenRootParam = paramRoot;
    }

    const bool ticked = midiRootParam->get();
    if (! ticked)
        waitForUntick = false;
    bool armed = ticked && ! waitForUntick;

    const int mode = getMode();
    juce::MidiBuffer out;
    bool changed = false;

    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int pos = meta.samplePosition;

        if (msg.isNoteOn())
        {
            const int ch = msg.getChannel() - 1, n = msg.getNoteNumber();
            auto& slot = sounding[(size_t) ch][(size_t) n];

            if (armed)
            {
                // MIDI box ticked: this note sets the Root and is not played. Its note-off is swallowed too.
                currentRoot = nh::mod12 (n);
                lastSeenRootParam = currentRoot;   // the parameter will be set to this
                pendingRoot = currentRoot;
                pendingUntick = true;
                waitForUntick = true;
                armed = false;
                slot = swallowed;
                continue;
            }

            if (slot >= 0)   // the same key again without a note-off: end the old note first
                out.addEvent (juce::MidiMessage::noteOff (ch + 1, slot), pos);

            const int m = nh::mapNote (n, currentRoot, mode);
            slot = m;
            out.addEvent (juce::MidiMessage::noteOn (ch + 1, m, msg.getVelocity()), pos);
            lastIn = n;
            lastOut = m;
            changed = true;
        }
        else if (msg.isNoteOff())
        {
            const int ch = msg.getChannel() - 1, n = msg.getNoteNumber();
            auto& slot = sounding[(size_t) ch][(size_t) n];

            if (slot == swallowed) { slot = notHeld; continue; }

            // Release the note that was really sent, even if Root or Translate to changed meanwhile.
            const int m = slot >= 0 ? slot : nh::mapNote (n, currentRoot, mode);
            slot = notHeld;
            out.addEvent (juce::MidiMessage::noteOff (ch + 1, m, msg.getVelocity()), pos);
            changed = true;
        }
        else
        {
            if (msg.isAllNotesOff() || msg.isAllSoundOff())
            {
                sounding[(size_t) msg.getChannel() - 1].fill (notHeld);
                changed = true;
            }
            out.addEvent (msg, pos);   // everything else passes through unchanged
        }
    }

    midi.swapWith (out);
    if (changed)
    {
        updateMasks();
        ++displayCounter;
    }
}

juce::AudioProcessorEditor* NegativeHarmonyProcessor::createEditor()
{
    return new NegativeHarmonyEditor (*this);
}

void NegativeHarmonyProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = params.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void NegativeHarmonyProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (params.state.getType()))
            params.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NegativeHarmonyProcessor();
}
