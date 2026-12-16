#include "PluginEditor.h"
#include "NegHarmony.h"

namespace
{
using juce::Colour;
using R = juce::Rectangle<float>;
using juce::MathConstants;

// Colours: a light, paper-like look with a ring of key wedges
const Colour background  (0xffffffff);
const Colour ink         (0xff000000);
const Colour inKey       (0xffffffff);   // wedge of a note in the Root's major scale
const Colour outOfKey    (0xffdcdcdc);   // other wedges
const Colour buttonBlue  (0xffd4e6f6);
const Colour ticked      (0xffffdc9a);
const Colour blackKey    (0xff1a1a1a);
const Colour rootOrange  (0xffe05c00);
const Colour heldIn      (0xffffb866);   // note coming in (orange)
const Colour heldOut     (0xff8ccaff);   // note going out (blue)
const Colour majorBand   (0xffefb4b0);
const Colour minorBand   (0xffb0cff0);
const Colour dimBand     (0xffb4efca);
const Colour partnerLine (0xff6a6a6a);
const Colour axisColour  (0xffe05c00);

// Layout, in the device's own coordinates (244 x 169)
const R layoutBtn    { 5.0f, 4.0f, 32.0f, 15.0f };
const R noteNamesBtn { 41.0f, 4.0f, 32.0f, 15.0f };
const R rootBox      { 40.5f, 25.0f, 32.5f, 15.0f };
const R modeBox      { 7.9f, 146.0f, 95.0f, 15.0f };
const R midiBox      { 40.5f, 44.0f, 15.0f, 15.0f };
const R translateBox { 7.9f, 80.5f, 65.4f, 15.0f };
const R inBox        { 37.0f, 104.0f, 36.0f, 15.0f };
const R outBox       { 37.0f, 124.0f, 36.0f, 15.0f };
const R infoBox      { 226.0f, 3.0f, 15.0f, 15.0f };

// The circle: a coloured band (chord types), the note wedges, the chord numerals, and the centre
const juce::Point<float> centre { 158.0f, 84.5f };
const float bandOuter = 80.0f, bandInner = 74.0f;
const float noteInner = 46.0f;
const float numeralInner = 32.0f;

const char* translateNames[] = { "Higher Note", "Nearest Note", "Mirror" };

juce::Font font (float size, bool bold)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}

// "C#" -> "C♯", "Bb" -> "B♭"
juce::String pretty (const char* name)
{
    juce::String s (name);
    if (s.length() == 2)
        s = s.substring (0, 1) + juce::String (juce::CharPointer_UTF8 (s[1] == '#' ? "\xe2\x99\xaf" : "\xe2\x99\xad"));
    return s;
}

float slotAngle (float slot) { return MathConstants<float>::twoPi * slot / 12.0f; }

juce::Point<float> polar (float radius, float angle)
{
    return { centre.x + radius * std::sin (angle), centre.y - radius * std::cos (angle) };
}

// Text written along an arc, centred on the given angle.
void drawArcText (juce::Graphics& g, const juce::String& text, float radius, float angle, float size)
{
    const auto f = font (size, false);
    g.setFont (f);
    const float spacing = size * 1.05f;
    const float total = spacing * (float) (text.length() - 1);
    for (int i = 0; i < text.length(); ++i)
    {
        const float a = angle + ((float) i * spacing - total / 2.0f) / radius;
        const auto p = polar (radius, a);
        juce::Graphics::ScopedSaveState s (g);
        g.addTransform (juce::AffineTransform::rotation (a, p.x, p.y));
        g.drawText (juce::String::charToString (text[i]), R (p.x - size, p.y - size / 2, size * 2, size), juce::Justification::centred);
    }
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
    return polar ((bandInner + noteInner) / 2.0f, slotAngle ((float) nh::slotOf (pc, proc.isFifths())));
}

NegativeHarmonyEditor::Part NegativeHarmonyEditor::partAt (juce::Point<float> b, int* pc) const
{
    if (layoutBtn.contains (b))    return Part::layout;
    if (noteNamesBtn.contains (b)) return Part::noteNames;
    if (rootBox.contains (b))      return Part::root;
    if (modeBox.contains (b))      return Part::keyMode;
    if (midiBox.contains (b))      return Part::midi;
    if (translateBox.contains (b)) return Part::translate;
    if (inBox.contains (b))        return Part::in;
    if (outBox.contains (b))       return Part::out;
    if (infoBox.contains (b))      return Part::info;

    const float d = centre.getDistanceFrom (b);
    if (d <= bandOuter)
    {
        if (d >= numeralInner && d <= bandInner && pc != nullptr)
        {
            // Which wedge: angle clockwise from the top, in slots
            float a = std::atan2 (b.x - centre.x, centre.y - b.y);
            if (a < 0) a += MathConstants<float>::twoPi;
            const int slot = nh::mod12 (juce::roundToInt (a / MathConstants<float>::twoPi * 12.0f));
            for (int i = 0; i < 12; ++i)
                if (nh::slotOf (i, proc.isFifths()) == slot) *pc = i;
        }
        return Part::circle;
    }
    return Part::none;
}

juce::String NegativeHarmonyEditor::getTooltip()
{
    switch (hoverPart)
    {
        case Part::layout:    return "Click to switch the circle between chromatic order and the circle of fifths. The button shows what a click switches to.";
        case Part::noteNames: return "Click to switch note names between sharps and flats. The button shows what a click switches to.";
        case Part::root:      return "The key the music is mirrored in. Drag up or down, or double-click a note on the circle, or use MIDI to set it. Right-click for the Mode menu.";
        case Part::keyMode:   return "The mode of the key on the Root (Lydian to Locrian). It changes which notes and chords are shown as the key, not the mirror. Right-click the circle or the Root box for the same menu.";
        case Part::midi:      return "Tick then play any note. That note becomes the Root (it is not played) and the box unticks itself.";
        case Part::translate: return "Where the mirrored note lands. Higher Note: always above the played note. Nearest Note: within a fifth of it. Mirror: an exact reflection across the axis so rising lines fall.";
        case Part::in:        return "The note you played or clicked.";
        case Part::out:       return "The note that comes out for it.";
        case Part::info:      return "Show or hide these pop-up tips.";
        case Part::circle:    return "White wedges are the notes of the key (Root and Mode), with their chords inside. Orange: notes you play. Blue: notes that come out. The orange line is the mirror axis, and the lines in the middle join each note to its mirror partner. Click a note to preview it in In/Out. Double-click it to make it the Root. Right-click for the Mode menu.";
        case Part::none:      break;
    }
    return {};
}

void NegativeHarmonyEditor::drawBox (juce::Graphics& g, R r, Colour bg, Colour text, const juce::String& s, float fontSize, bool bold)
{
    g.setColour (bg);
    g.fillRect (r);
    g.setColour (ink);
    g.drawRect (r, 0.7f);
    g.setColour (text);
    g.setFont (font (fontSize, bold));
    g.drawFittedText (s, r.toNearestInt(), juce::Justification::centred, 1, 0.8f);
}

void NegativeHarmonyEditor::drawNoteBox (juce::Graphics& g, R r, int note)
{
    if (note < 0)
    {
        drawBox (g, r, inKey, ink, {}, 8.5f);
        return;
    }
    const bool black = nh::isBlackKey (note);
    const juce::String text = pretty (nh::noteName (note, proc.useFlats())) + juce::String (nh::liveOctave (note));
    drawBox (g, r, black ? blackKey : inKey, black ? Colour (0xffffffff) : ink, text, 8.5f, true);
}

void NegativeHarmonyEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / baseW, (float) getHeight() / baseH));

    const int root = proc.getRoot();
    const bool fifths = proc.isFifths(), flats = proc.useFlats();

    // Buttons at the top: each shows what a click switches to.
    drawBox (g, layoutBtn, buttonBlue, ink, fifths ? "Chrom" : "5ths", 8.5f, true);
    drawBox (g, noteNamesBtn, buttonBlue, ink, juce::String (juce::CharPointer_UTF8 (flats ? "\xe2\x99\xaf" : "\xe2\x99\xad")), 10.0f, true);

    // Labels
    g.setColour (ink);
    g.setFont (font (10.0f, true));
    g.drawText ("Root", R (5.0f, 24.0f, 34.0f, 17.0f), juce::Justification::centredLeft);
    g.drawText ("MIDI", R (5.0f, 43.0f, 34.0f, 17.0f), juce::Justification::centredLeft);
    g.drawText ("Translate to", R (5.0f, 63.0f, 70.0f, 17.0f), juce::Justification::centredLeft);
    g.drawText ("In", R (7.9f, 103.0f, 28.0f, 17.0f), juce::Justification::centredLeft);
    g.drawText ("Out", R (7.9f, 123.0f, 28.0f, 17.0f), juce::Justification::centredLeft);
    g.drawText ("Info", R (198.0f, 2.0f, 27.0f, 17.0f), juce::Justification::centredRight);

    // Root, MIDI, Translate to, Info
    const int keyMode = proc.getKeyMode();
    drawBox (g, rootBox, inKey, ink, pretty (nh::noteName (root, flats)), 9.0f, true);
    drawBox (g, modeBox, inKey, ink, juce::String (nh::modeName (keyMode)) + juce::String (juce::CharPointer_UTF8 ("  \xe2\x96\xbe")), 8.5f, true);
    drawBox (g, midiBox, proc.midiRootTicked() ? ticked : inKey, ink, {}, 8.0f);
    drawBox (g, translateBox, inKey, ink, juce::String (translateNames[proc.getMode()]) + juce::String (juce::CharPointer_UTF8 ("  \xe2\x96\xbe")), 8.5f, true);
    drawBox (g, infoBox, proc.infoOn() ? ticked : inKey, ink, {}, 8.0f);

    // In / Out
    drawNoteBox (g, inBox, proc.lastIn.load());
    drawNoteBox (g, outBox, proc.lastOut.load());

    const auto inMask = proc.heldInMask.load(), outMask = proc.heldOutMask.load();
    const float half = slotAngle (0.5f);

    // Band: which chords of the key are major, minor or diminished
    for (int pc = 0; pc < 12; ++pc)
    {
        const int type = nh::chordType (pc - root, keyMode);
        if (type < 0) continue;
        const float a = slotAngle ((float) nh::slotOf (pc, fifths));
        juce::Path wedge;
        wedge.addPieSegment (centre.x - bandOuter, centre.y - bandOuter, 2 * bandOuter, 2 * bandOuter, a - half, a + half, bandInner / bandOuter);
        g.setColour (type == 0 ? majorBand : type == 1 ? minorBand : dimBand);
        g.fillPath (wedge);
        g.setColour (ink);
        g.strokePath (wedge, juce::PathStrokeType (0.4f));
    }
    if (fifths)   // in fifths order each group sits together, so it gets a name
    {
        g.setColour (ink);
        const float r = (bandInner + bandOuter) / 2.0f, s = 4.2f;
        // Each label sits on the middle chord of its group (for the major key with the same notes: I, vi and vii)
        const int tonic = root + nh::relativeMajor (keyMode);
        drawArcText (g, "MAJOR", r, slotAngle ((float) nh::slotOf (tonic, true)), s);
        drawArcText (g, "MINOR", r, slotAngle ((float) nh::slotOf (tonic + 9, true)), s);
        drawArcText (g, "DIM", r, slotAngle ((float) nh::slotOf (tonic + 11, true)), s);
    }

    // Note wedges and numeral wedges
    for (int pc = 0; pc < 12; ++pc)
    {
        const float a = slotAngle ((float) nh::slotOf (pc, fifths));
        const std::string deg = nh::numeral (pc - root, keyMode);
        const bool member = ! deg.empty();
        Colour fill = member ? inKey : outOfKey;
        if ((outMask >> pc) & 1u) fill = heldOut;
        if ((inMask >> pc) & 1u)  fill = heldIn;

        juce::Path noteWedge, numeralWedge;
        noteWedge.addPieSegment (centre.x - bandInner, centre.y - bandInner, 2 * bandInner, 2 * bandInner, a - half, a + half, noteInner / bandInner);
        numeralWedge.addPieSegment (centre.x - noteInner, centre.y - noteInner, 2 * noteInner, 2 * noteInner, a - half, a + half, numeralInner / noteInner);
        g.setColour (fill);
        g.fillPath (noteWedge);
        g.setColour (member ? inKey : outOfKey);
        g.fillPath (numeralWedge);
        g.setColour (ink);
        g.strokePath (noteWedge, juce::PathStrokeType (0.45f));
        if (member)
            g.strokePath (numeralWedge, juce::PathStrokeType (0.3f));

        const auto np = polar ((bandInner + noteInner) / 2.0f, a);
        g.setColour (pc == root ? rootOrange : ink);
        g.setFont (font (13.0f, false));
        g.drawText (pretty (nh::noteName (pc, flats)), R (np.x - 15, np.y - 9, 30, 18), juce::Justification::centred);

        if (member)
        {
            const auto dp = polar ((noteInner + numeralInner) / 2.0f, a);
            g.setFont (font (deg.size() > 4 ? 6.5f : 7.5f, false));
            g.setColour (ink);
            g.drawFittedText (juce::String (juce::CharPointer_UTF8 (deg.c_str())), R (dp.x - 7, dp.y - 5, 14, 10).toNearestInt(), juce::Justification::centred, 1, 0.7f);
        }
    }
    // Outline around the numeral ring
    g.setColour (ink);
    g.drawEllipse (centre.x - noteInner, centre.y - noteInner, 2 * noteInner, 2 * noteInner, 0.9f);
    g.drawEllipse (centre.x - bandInner, centre.y - bandInner, 2 * bandInner, 2 * bandInner, 0.6f);

    // Centre: each note joined to its mirror partner
    g.setColour (background);
    g.fillEllipse (centre.x - numeralInner, centre.y - numeralInner, 2 * numeralInner, 2 * numeralInner);
    g.setColour (ink);
    g.drawEllipse (centre.x - numeralInner, centre.y - numeralInner, 2 * numeralInner, 2 * numeralInner, 0.9f);
    const float rim = numeralInner - 1.0f;
    for (int a = 0; a < 12; ++a)
    {
        const int b = nh::mod12 (2 * root + 7 - a);
        if (b <= a) continue;
        const auto pa = polar (rim, slotAngle ((float) nh::slotOf (a, fifths)));
        const auto pb = polar (rim, slotAngle ((float) nh::slotOf (b, fifths)));
        juce::Path path;
        path.startNewSubPath (pa);
        path.cubicTo (pa + (centre - pa) * 0.5f, pb + (centre - pb) * 0.5f, pb);
        const bool lit = (((inMask | outMask) >> a) & 1u) && (((inMask | outMask) >> b) & 1u);
        g.setColour (lit ? ink : partnerLine);
        g.strokePath (path, juce::PathStrokeType (lit ? 1.4f : 0.8f));
    }

    // Root pointer, just inside the numeral ring
    {
        const float a = slotAngle ((float) nh::slotOf (root, fifths));
        juce::Path tri;
        tri.addTriangle (polar (numeralInner - 0.5f, a), polar (numeralInner - 4.5f, a - 0.09f), polar (numeralInner - 4.5f, a + 0.09f));
        g.setColour (ink);
        g.fillPath (tri);
    }

    // Mirror axis, across the whole circle (it runs along two wedge borders)
    {
        const float a = slotAngle ((float) nh::axisSlot (root, fifths));
        g.setColour (axisColour);
        g.drawLine ({ polar (bandOuter, a), polar (bandOuter, a + MathConstants<float>::pi) }, 1.5f);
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
