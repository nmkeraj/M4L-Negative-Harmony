#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

class NegativeHarmonyProcessor : public juce::AudioProcessor,
                                 private juce::Timer
{
public:
    NegativeHarmonyProcessor();
    ~NegativeHarmonyProcessor() override;

    // Parameter IDs
    static constexpr const char* rootID      = "root";
    static constexpr const char* translateID = "translate";
    static constexpr const char* midiRootID  = "midiRoot";
    static constexpr const char* layoutID    = "layout";     // 0 = 5ths, 1 = Chrom
    static constexpr const char* noteNamesID = "noteNames";  // 0 = sharps, 1 = flats
    static constexpr const char* infoID      = "info";
    static constexpr const char* keyModeID   = "keyMode";    // nh::KeyMode, 1 = Major

    juce::AudioProcessorValueTreeState params;

    int  getRoot() const;
    int  getMode() const;
    bool isFifths() const;
    bool useFlats() const;
    bool infoOn() const;
    int  getKeyMode() const;
    bool midiRootTicked() const;
    void setParam (const char* id, float plainValue);

    // What the window shows. Written by the audio thread, read by the window.
    std::atomic<int>      lastIn { -1 }, lastOut { -1 };
    std::atomic<uint32_t> heldInMask { 0 }, heldOutMask { 0 };   // one bit per pitch class
    std::atomic<uint32_t> displayCounter { 0 };                  // changes whenever the above change

    // A single click on the circle: show the note (in octave 3) and its partner in In/Out. No MIDI.
    void preview (int pitchClass);

    // Applies Root and MIDI changes that came from incoming notes to the parameters.
    // Called by a timer on the message thread; public so the tests can call it directly.
    void flushPendingToParameters();

    // juce::AudioProcessor
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Negative Harmony Device"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

private:
    void timerCallback() override { flushPendingToParameters(); }
    void resetNotes();
    void updateMasks();

    juce::AudioParameterChoice* rootParam      = nullptr;
    juce::AudioParameterChoice* translateParam = nullptr;
    juce::AudioParameterBool*   midiRootParam  = nullptr;

    // Audio thread state
    static constexpr int swallowed = -2, notHeld = -1;
    std::array<std::array<int, 128>, 16> sounding {};   // for each channel and input note: the note sent out
    int  currentRoot = 0, lastSeenRootParam = -1;
    bool waitForUntick = false;   // the MIDI box was used; ignore it until the parameter is really off

    std::atomic<int>  pendingRoot { -1 };
    std::atomic<bool> pendingUntick { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NegativeHarmonyProcessor)
};
