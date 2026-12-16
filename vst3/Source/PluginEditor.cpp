#include "PluginEditor.h"
#include "NegHarmony.h"

namespace
{
using juce::Colour;
using R = juce::Rectangle<float>;

// Colours
const Colour background  (0xff3e3e3e);
const Colour labelText   (0xffebebeb);
const Colour whiteKey    (0xffe5e5e5);
const Colour blackKey    (0xff161616);
const Colour darkText    (0xff1f1f1f);
const Colour lightText   (0xffffffff);
const Colour rootOrange  (0xffe05c00);
const Colour boxDark     (0xff282828);
const Colour boxBorder   (0xff191919);
const Colour lightBlue   (0xff2fb4ff);
const Colour lightOrange (0xffff9628);
const Colour curveColour (0xff121212);
const Colour axisColour  (0xffe0e0e0);

// Layout, in the device's own coordinates (244 x 169)
const R layoutBtn    { 5.0f, 4.0f, 32.0f, 15.0f };
const R noteNamesBtn { 41.0f, 4.0f, 32.0f, 15.0f };
const R rootBox      { 40.5f, 25.0f, 32.5f, 15.0f };
const R modeBox      { 7.9f, 146.0f, 65.4f, 15.0f };
const R midiBox      { 40.5f, 44.0f, 15.0f, 15.0f };
const R translateBox { 7.9f, 80.5f, 65.4f, 15.0f };
const R inBox        { 37.0f, 104.0f, 36.0f, 15.0f };
const R outBox       { 37.0f, 124.0f, 36.0f, 15.0f };
const R infoBox      { 226.0f, 3.0f, 15.0f, 15.0f };
const juce::Point<float> circleCentre { 158.0f, 85.4f };
const float circleRadius = 58.0f, noteRadius = 12.5f;

const char* translateNames[] = { "Higher Note", "Nearest Note", "Mirror" };

juce::Font font (float size, bool bold)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}
} // namespace

NegativeHarmonyEditor::NegativeHarmonyEditor (NegativeHarmonyProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    constrainer.setFixedAspectRatio (baseW / baseH);
    constrainer.setSizeLimits ((int) baseW, (int) baseH, (int) baseW * 4, (int) baseH * 4);
    setConstrainer (&constrainer);
    setResizable (true, true);
    setSize ((int) baseW * 2, (int) baseH * 2);
    updateTooltips();
    startTimerHz (30);
}

NegativeHarmonyEditor::~NegativeHarmonyEditor()
{
    stopTimer();
}

void NegativeHarmonyEditor::resized() {}

void NegativeHarmonyEditor::timerCallback()
{
    const auto counter = proc.displayCounter.load();
    const int hash = proc.getRoot() | proc.getMode() << 4 | (int) proc.isFifths() << 6 | (int) proc.useFlats() << 7
                   | (int) proc.midiRootTicked() << 8 | (int) proc.infoOn() << 9 | proc.getKeyMode() << 10;
    if (counter != lastCounter || hash != lastStateHash)
    {
        lastCounter = counter;
        lastStateHash = hash;
        updateTooltips();
        repaint();
    }
}

void NegativeHarmonyEditor::updateTooltips()
{
    if (proc.infoOn() && tooltips == nullptr)
        tooltips = std::make_unique<juce::TooltipWindow> (this, 600);
    else if (! proc.infoOn())
        tooltips.reset();
}

juce::Point<float> NegativeHarmonyEditor::toBase (juce::Point<float> p) const
{
    return { p.x * baseW / (float) getWidth(), p.y * baseH / (float) getHeight() };
}

juce::Point<float> NegativeHarmonyEditor::notePos (int pc) const
{
    const auto angle = juce::MathConstants<float>::twoPi * (float) nh::slotOf (pc, proc.isFifths()) / 12.0f;
    return { circleCentre.x + circleRadius * std::sin (angle), circleCentre.y - circleRadius * std::cos (angle) };
}

NegativeHarmonyEditor::Part NegativeHarmonyEditor::partAt (juce::Point<float> b, int* pc) const
{
    for (int i = 0; i < 12; ++i)
        if (notePos (i).getDistanceFrom (b) <= noteRadius)
        {
            if (pc != nullptr) *pc = i;
            return Part::circle;
        }
    if (layoutBtn.contains (b))    return Part::layout;
    if (noteNamesBtn.contains (b)) return Part::noteNames;
    if (rootBox.contains (b))      return Part::root;
    if (modeBox.contains (b))      return Part::keyMode;
    if (midiBox.contains (b))      return Part::midi;
    if (translateBox.contains (b)) return Part::translate;
    if (inBox.contains (b))        return Part::in;
    if (outBox.contains (b))       return Part::out;
    if (infoBox.contains (b))      return Part::info;
    if (circleCentre.getDistanceFrom (b) <= circleRadius + noteRadius) return Part::circle;
    return Part::none;
}

juce::String NegativeHarmonyEditor::getTooltip()
{
    switch (hoverPart)
    {
        case Part::layout:    return "Click to switch the circle between chromatic order and the circle of fifths. The button shows what a click switches to.";
        case Part::noteNames: return "Click to switch note names between sharps and flats. The button shows what a click switches to.";
        case Part::root:      return "The key the music is mirrored in. Drag up or down, or double-click a note on the circle, or use MIDI to set it. Right-click for the Mode menu.";
        case Part::keyMode:   return "The mode of the key on the Root (Lydian to Locrian). Notes outside it are faded; the mirror stays the same. Right-click the circle or the Root box for the same menu.";
        case Part::midi:      return "Tick then play any note. That note becomes the Root (it is not played) and the box unticks itself.";
        case Part::translate: return "Where the mirrored note lands. Higher Note: always above the played note. Nearest Note: within a fifth of it. Mirror: an exact reflection across the axis so rising lines fall.";
        case Part::in:        return "The note you played or clicked.";
        case Part::out:       return "The note that comes out for it.";
        case Part::info:      return "Show or hide these pop-up tips.";
        case Part::circle:    return "Blue lights show the notes you play and orange lights the notes that come out. Click a note to preview it in In/Out. Double-click it to make it the Root. Right-click for the Mode menu. Notes outside the key are faded.";
        case Part::none:      break;
    }
    return {};
}

void NegativeHarmonyEditor::drawBox (juce::Graphics& g, R r, Colour bg, Colour text, const juce::String& s, float fontSize, bool bold)
{
    g.setColour (bg);
    g.fillRect (r);
    g.setColour (boxBorder);
    g.drawRect (r, 0.6f);
    g.setColour (text);
    g.setFont (font (fontSize, bold));
    g.drawFittedText (s, r.toNearestInt(), juce::Justification::centred, 1, 0.8f);
}

void NegativeHarmonyEditor::drawNoteBox (juce::Graphics& g, R r, int note)
{
    if (note < 0)
    {
        drawBox (g, r, whiteKey, darkText, {}, 8.5f);
        return;
    }
    const bool black = nh::isBlackKey (note);
    const juce::String text = juce::String (nh::noteName (note, proc.useFlats())) + juce::String (nh::liveOctave (note));
    drawBox (g, r, black ? blackKey : whiteKey, black ? lightText : darkText, text, 8.5f);
}

void NegativeHarmonyEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / baseW, (float) getHeight() / baseH));

    const int root = proc.getRoot();
    const bool fifths = proc.isFifths(), flats = proc.useFlats();

    // Buttons at the top: each shows what a click switches to.
    drawBox (g, layoutBtn, whiteKey, darkText, fifths ? "Chrom" : "5ths", 8.5f);
    drawBox (g, noteNamesBtn, whiteKey, darkText, flats ? "#" : juce::String (juce::CharPointer_UTF8 ("\xe2\x99\xad")), 10.0f);

    // Labels
    g.setColour (labelText);
    g.setFont (font (10.0f, true));
    g.drawText ("Root", R (5.0f, 24.0f, 34.0f, 17.0f), juce::Justification::centredLeft);
    g.drawText ("MIDI", R (5.0f, 43.0f, 34.0f, 17.0f), juce::Justification::centredLeft);
    g.drawText ("Translate to", R (5.0f, 63.0f, 70.0f, 17.0f), juce::Justification::centredLeft);
    g.drawText ("In", R (7.9f, 103.0f, 28.0f, 17.0f), juce::Justification::centredLeft);
    g.drawText ("Out", R (7.9f, 123.0f, 28.0f, 17.0f), juce::Justification::centredLeft);
    g.drawText ("Info", R (198.0f, 2.0f, 27.0f, 17.0f), juce::Justification::centredRight);

    // Root, MIDI, Translate to
    const int keyMode = proc.getKeyMode();
    drawBox (g, rootBox, boxDark, labelText, nh::noteName (root, flats), 8.5f);
    drawBox (g, modeBox, boxDark, labelText, juce::String (nh::modeName (keyMode)) + juce::String (juce::CharPointer_UTF8 ("  \xe2\x96\xbe")), 8.5f);
    g.setColour (proc.midiRootTicked() ? lightOrange : boxDark);
    g.fillRect (midiBox);
    g.setColour (boxBorder);
    g.drawRect (midiBox, 0.6f);
    drawBox (g, translateBox, boxDark, labelText, juce::String (translateNames[proc.getMode()]) + juce::String (juce::CharPointer_UTF8 ("  \xe2\x96\xbe")), 8.5f);
    g.setColour (proc.infoOn() ? lightOrange : boxDark);
    g.fillRect (infoBox);
    g.setColour (boxBorder);
    g.drawRect (infoBox, 0.6f);

    // In / Out
    drawNoteBox (g, inBox, proc.lastIn.load());
    drawNoteBox (g, outBox, proc.lastOut.load());

    // Curves: each note to its mirror partner
    g.setColour (curveColour);
    for (int a = 0; a < 12; ++a)
    {
        const int b = nh::mod12 (2 * root + 7 - a);
        if (b <= a) continue;
        const auto pa = notePos (a), pb = notePos (b);
        juce::Path path;
        path.startNewSubPath (pa);
        path.cubicTo (pa + (circleCentre - pa) * 0.55f, pb + (circleCentre - pb) * 0.55f, pb);
        g.strokePath (path, juce::PathStrokeType (1.6f));
    }

    // Mirror axis
    {
        const float angle = juce::MathConstants<float>::twoPi * (float) nh::axisSlot (root, fifths) / 12.0f;
        const juce::Point<float> d { std::sin (angle), -std::cos (angle) };
        const float len = circleRadius + 4.0f;
        g.setColour (axisColour);
        g.drawLine ({ circleCentre - d * len, circleCentre + d * len }, 1.6f);
    }

    // Lights: blue for notes coming in, orange for notes going out
    const auto inMask = proc.heldInMask.load(), outMask = proc.heldOutMask.load();
    for (int pc = 0; pc < 12; ++pc)
        for (int k = 0; k < 2; ++k)
        {
            const bool on = ((k == 0 ? inMask : outMask) >> pc) & 1u;
            if (! on) continue;
            const Colour c = k == 0 ? lightBlue : lightOrange;
            const auto p = notePos (pc);
            const float r = noteRadius + 7.0f;
            juce::ColourGradient glow (c.withAlpha (0.95f), p.x, p.y, c.withAlpha (0.0f), p.x + r, p.y, true);
            glow.addColour (noteRadius / r, c.withAlpha (0.8f));
            g.setGradientFill (glow);
            g.fillEllipse (p.x - r, p.y - r, 2 * r, 2 * r);
        }

    // Notes
    for (int pc = 0; pc < 12; ++pc)
    {
        const auto p = notePos (pc);
        const bool black = nh::isBlackKey (pc);
        g.setColour (black ? blackKey : whiteKey);
        g.fillEllipse (p.x - noteRadius, p.y - noteRadius, 2 * noteRadius, 2 * noteRadius);
        const auto letter = black ? lightText : darkText;
        g.setColour (pc == root ? rootOrange : nh::inKey (pc - root, keyMode) ? letter : letter.withAlpha (0.3f));   // fade notes outside the key
        g.setFont (font (black ? 10.5f : 12.0f, true));
        g.drawText (nh::noteName (pc, flats), R (p.x - noteRadius, p.y - noteRadius, 2 * noteRadius, 2 * noteRadius), juce::Justification::centred);
    }
}

void NegativeHarmonyEditor::showTranslateMenu()
{
    juce::PopupMenu menu;
    for (int i = 0; i < 3; ++i)
        menu.addItem (i + 1, translateNames[i], true, proc.getMode() == i);

    const auto scale = (float) getWidth() / baseW;
    const auto area = localAreaToGlobal (translateBox.transformedBy (juce::AffineTransform::scale (scale)).toNearestInt());
    juce::Component::SafePointer<NegativeHarmonyEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (area),
                        [safe] (int result)
                        {
                            if (safe != nullptr && result > 0)
                                safe->proc.setParam (NegativeHarmonyProcessor::translateID, (float) (result - 1));
                        });
}

void NegativeHarmonyEditor::showModeMenu (juce::Rectangle<float> base)
{
    juce::PopupMenu menu;
    menu.addSectionHeader ("Mode");
    for (int i = 0; i < 7; ++i)
        menu.addItem (i + 1, nh::modeName (i), true, proc.getKeyMode() == i);

    const auto scale = (float) getWidth() / baseW;
    const auto area = localAreaToGlobal (base.transformedBy (juce::AffineTransform::scale (scale)).toNearestInt());
    juce::Component::SafePointer<NegativeHarmonyEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (area),
                        [safe] (int result)
                        {
                            if (safe != nullptr && result > 0)
                                safe->proc.setParam (NegativeHarmonyProcessor::keyModeID, (float) (result - 1));
                        });
}

void NegativeHarmonyEditor::mouseDown (const juce::MouseEvent& e)
{
    int pc = -1;
    const auto part = partAt (toBase (e.position), &pc);
    if (e.mods.isPopupMenu() && (part == Part::circle || part == Part::root || part == Part::keyMode))
    {
        // Right-click (or Ctrl-click) on the circle or the Root box: the Mode menu, at the mouse
        const auto b = toBase (e.position);
        showModeMenu ({ b.x, b.y, 1.0f, 1.0f });
        return;
    }
    switch (part)
    {
        case Part::layout:    proc.setParam (NegativeHarmonyProcessor::layoutID,    proc.isFifths() ? 1.0f : 0.0f); break;
        case Part::noteNames: proc.setParam (NegativeHarmonyProcessor::noteNamesID, proc.useFlats() ? 0.0f : 1.0f); break;
        case Part::keyMode:   showModeMenu (modeBox); break;
        case Part::midi:      proc.setParam (NegativeHarmonyProcessor::midiRootID,  proc.midiRootTicked() ? 0.0f : 1.0f); break;
        case Part::info:      proc.setParam (NegativeHarmonyProcessor::infoID,      proc.infoOn() ? 0.0f : 1.0f); break;
        case Part::translate: showTranslateMenu(); break;
        case Part::root:
            draggingRoot = true;
            dragStartRoot = proc.getRoot();
            dragStartY = e.position.y;
            if (auto* p = proc.params.getParameter (NegativeHarmonyProcessor::rootID)) p->beginChangeGesture();
            break;
        case Part::circle:
            if (pc >= 0) proc.preview (pc);
            break;
        case Part::in: case Part::out: case Part::none: break;
    }
    timerCallback();
}

void NegativeHarmonyEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (! draggingRoot) return;
    const float pixelsPerStep = 6.0f * (float) getHeight() / baseH;
    const int steps = juce::roundToInt ((dragStartY - e.position.y) / pixelsPerStep);
    const int r = juce::jlimit (0, 11, dragStartRoot + steps);
    if (r != proc.getRoot())
        if (auto* p = proc.params.getParameter (NegativeHarmonyProcessor::rootID))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) r));
}

void NegativeHarmonyEditor::mouseUp (const juce::MouseEvent&)
{
    if (draggingRoot)
        if (auto* p = proc.params.getParameter (NegativeHarmonyProcessor::rootID)) p->endChangeGesture();
    draggingRoot = false;
}

void NegativeHarmonyEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    int pc = -1;
    if (partAt (toBase (e.position), &pc) == Part::circle && pc >= 0)
        proc.setParam (NegativeHarmonyProcessor::rootID, (float) pc);
}

void NegativeHarmonyEditor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (partAt (toBase (e.position)) != Part::root || std::abs (w.deltaY) < 1.0e-6f) return;
    const int r = juce::jlimit (0, 11, proc.getRoot() + (w.deltaY > 0 ? 1 : -1));
    proc.setParam (NegativeHarmonyProcessor::rootID, (float) r);
}

void NegativeHarmonyEditor::mouseMove (const juce::MouseEvent& e)
{
    hoverPart = partAt (toBase (e.position), &hoverPc);
}
