#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// The plugin window. It is drawn like the Max for Live device: everything is laid out in the
// device's own 244 x 169 coordinates and scaled up to the window size.
class NegativeHarmonyEditor : public juce::AudioProcessorEditor,
                              public juce::TooltipClient,
                              private juce::Timer
{
public:
    explicit NegativeHarmonyEditor (NegativeHarmonyProcessor&);
    ~NegativeHarmonyEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMove (const juce::MouseEvent&) override;

    juce::String getTooltip() override;

    static constexpr float baseW = 244.0f, baseH = 169.0f;

private:
    enum class Part { none, layout, noteNames, root, keyMode, midi, translate, in, out, info, circle };

    void timerCallback() override;
    juce::Point<float> toBase (juce::Point<float> p) const;
    Part partAt (juce::Point<float> base, int* pitchClass = nullptr) const;
    juce::Point<float> notePos (int pc) const;
    void drawBox (juce::Graphics&, juce::Rectangle<float>, juce::Colour bg, juce::Colour text, const juce::String&, float fontSize, bool bold = false);
    void drawNoteBox (juce::Graphics&, juce::Rectangle<float>, int note);
    void showTranslateMenu();
    void showModeMenu (juce::Rectangle<float> baseArea);
    void updateTooltips();

    NegativeHarmonyProcessor& proc;
    std::unique_ptr<juce::TooltipWindow> tooltips;
    juce::ComponentBoundsConstrainer constrainer;

    uint32_t lastCounter = 0;
    int lastStateHash = -1;
    Part hoverPart = Part::none;
    int hoverPc = -1;

    // Root box dragging
    bool draggingRoot = false;
    int dragStartRoot = 0;
    float dragStartY = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NegativeHarmonyEditor)
};
