#include "Widgets.h"

namespace ab8
{
using namespace theme;

//==============================================================================
PianoRoll::PianoRoll (AlphaBass8Processor& p) : proc (p)
{
    setOpaque (true);
    setTooltip ("Double-click: add / delete a note.  Drag: move.  Drag the right edge: length.  "
                "Shift+click: toggle slide.  Right-click: delete.  Wheel: scroll pitch.  Click a chord to change it.");
    edit = proc.getPattern();
    fitToContent();
}

juce::Rectangle<float> PianoRoll::rollArea() const
{
    return getLocalBounds().toFloat().withTrimmedTop ((float) laneH).withTrimmedLeft ((float) keysW);
}

float PianoRoll::stepWidth() const { return rollArea().getWidth() / juce::jmax (1.0f, edit.lengthSteps()); }
float PianoRoll::rowHeight() const { return rollArea().getHeight() / (float) range; }
float PianoRoll::xForStep (float step) const { return rollArea().getX() + step * stepWidth(); }

juce::Rectangle<float> PianoRoll::noteRect (const BassNote& n) const
{
    const auto r = rollArea();
    const float rh = rowHeight();
    const int row = lowPitch + range - 1 - n.pitch;
    return { xForStep (n.start), r.getY() + (float) row * rh, juce::jmax (3.0f, n.length * stepWidth()), rh };
}

void PianoRoll::fitToContent()
{
    if (edit.numNotes == 0) { lowPitch = 26; range = 18; return; }
    const int lo = edit.lowestPitch(), hi = edit.highestPitch();
    range = juce::jlimit (15, 24, hi - lo + 4);
    const int mid = (lo + hi) / 2;
    lowPitch = juce::jlimit (0, 127 - range, mid - range / 2);
    if (hi >= lowPitch + range) lowPitch = hi - range + 1;
    if (lo < lowPitch) lowPitch = lo;
}

void PianoRoll::refresh (bool refit)
{
    if (dragIndex >= 0) return;   // the user is editing; their copy wins until mouse-up
    const int oldBars = edit.bars;
    edit = proc.getPattern();
    if (refit || oldBars != edit.bars)
    {
        const int lo = edit.lowestPitch(), hi = edit.highestPitch();
        if (edit.numNotes > 0 && (lo < lowPitch || hi >= lowPitch + range)) fitToContent();
    }
    cache.invalidate();
    repaint();
}

void PianoRoll::setListenSlot (int slot, bool isListening)
{
    if (slot == listenSlot && isListening == listening) return;
    listenSlot = slot; listening = isListening;
    cache.invalidate();
    repaint (0, 0, getWidth(), laneH);
}

void PianoRoll::setPlayStep (float step)
{
    const float x = step < 0.0f ? -1.0f : xForStep (step);
    if (std::abs (x - playX) < 0.5f) return;
    auto strip = [this] (float px) { return juce::Rectangle<int> ((int) px - 3, 0, 7, getHeight()); };
    if (playX >= 0) repaint (strip (playX));
    playX = x;
    if (playX >= 0) repaint (strip (playX));
}

void PianoRoll::paint (juce::Graphics& g)
{
    if (cache.needsRender (g, getLocalBounds()))
    {
        auto cg = cache.beginRender();
        renderCache (*cg);
    }
    cache.draw (g, getLocalBounds());

    if (playX >= 0)
    {
        g.setColour (col::cream.withAlpha (0.85f));
        g.fillRect (playX - 0.75f, 0.0f, 1.5f, (float) getHeight());
        g.setColour (col::red.withAlpha (0.25f));
        g.fillRect (playX - 3.0f, (float) laneH, 6.0f, (float) getHeight() - laneH);
    }
}

void PianoRoll::renderCache (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto r = rollArea();
    const float rh = rowHeight(), sw = stepWidth();
    const int steps = (int) edit.lengthSteps();

    g.fillAll (col::rollBg);

    // rows
    for (int i = 0; i < range; ++i)
    {
        const int pitch = lowPitch + range - 1 - i;
        const int pc = pitch % 12;
        const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
        const float y = r.getY() + (float) i * rh;
        g.setColour (black ? juce::Colour (0xff0b0b0d) : juce::Colour (0xff16161a));
        g.fillRect (r.getX(), y, r.getWidth(), rh);
        // keyboard
        g.setColour (black ? juce::Colour (0xff1c1c20) : juce::Colour (0xffd9d4cc));
        g.fillRect (0.0f, y, (float) keysW - 1.0f, rh - 0.5f);
        if (pc == 0)
        {
            g.setColour (juce::Colour (0xff2a0a0c));
            g.setFont (label (juce::jmin (11.0f, rh * 0.95f)));
            g.drawText (midiNoteName (pitch), juce::Rectangle<float> (2.0f, y, (float) keysW - 5.0f, rh), juce::Justification::centredRight, false);
            g.setColour (juce::Colour (0xff2c2c33));
            g.fillRect (r.getX(), y + rh - 1.0f, r.getWidth(), 1.0f);
        }
    }

    // vertical grid
    for (int s = 0; s <= steps; ++s)
    {
        const float x = r.getX() + (float) s * sw;
        if (s % 16 == 0)      g.setColour (juce::Colour (0xff5a1218));
        else if (s % 4 == 0)  g.setColour (juce::Colour (0xff2e2e35));
        else                  g.setColour (juce::Colour (0xff1d1d22));
        g.fillRect (x - (s % 16 == 0 ? 1.0f : 0.5f), r.getY(), s % 16 == 0 ? 2.0f : 1.0f, r.getHeight());
    }

    // chord lane
    const auto& chords = proc.getChords();
    g.setColour (juce::Colour (0xff1a0507));
    g.fillRect (b.withHeight ((float) laneH));
    g.setColour (col::creamDim);
    g.setFont (label (11.0f));
    g.drawText ("CHORDS", juce::Rectangle<float> (0, 0, (float) keysW, (float) laneH), juce::Justification::centred, false);
    for (int bar = 0; bar < edit.bars; ++bar)
    {
        auto cell = juce::Rectangle<float> (r.getX() + (float) bar * 16.0f * sw, 0.0f, 16.0f * sw, (float) laneH).reduced (2.0f, 3.0f);
        const bool sel = listening && bar == listenSlot;
        g.setColour (sel ? col::red.withAlpha (0.35f) : juce::Colour (0xff2a080b));
        g.fillRoundedRectangle (cell, 3.0f);
        g.setColour (sel ? col::redBright : col::redDim);
        g.drawRoundedRectangle (cell, 3.0f, sel ? 1.5f : 1.0f);
        g.setColour (col::cream);
        g.setFont (display (16.0f));
        g.drawText (chords[(size_t) (bar % 8)].name(), cell.withTrimmedLeft (6.0f), juce::Justification::centredLeft, false);
        g.setColour (col::creamDim.withAlpha (0.7f));
        g.setFont (label (10.0f));
        g.drawText ("BAR " + juce::String (bar + 1), cell.withTrimmedRight (6.0f), juce::Justification::centredRight, false);
    }

    // notes
    for (int i = 0; i < edit.numNotes; ++i)
    {
        const auto& n = edit.notes[(size_t) i];
        if (n.pitch < lowPitch || n.pitch >= lowPitch + range)
        {
            // off-screen marker
            const float x = xForStep (n.start);
            g.setColour (col::red.withAlpha (0.8f));
            g.fillRect (x, n.pitch < lowPitch ? r.getBottom() - 3.0f : r.getY(), juce::jmax (3.0f, n.length * sw), 3.0f);
            continue;
        }
        auto nr = noteRect (n).reduced (0.5f, 1.0f);
        const float v = (float) n.velocity / 127.0f;
        const auto base = col::red.interpolatedWith (juce::Colour (0xffff6a55), juce::jmax (0.0f, v - 0.6f));
        g.setGradientFill (juce::ColourGradient (base.brighter (0.25f), 0, nr.getY(), base.darker (0.3f).withMultipliedAlpha (0.6f + 0.4f * v), 0, nr.getBottom(), false));
        g.fillRoundedRectangle (nr, 2.5f);
        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.drawRoundedRectangle (nr, 2.5f, 1.0f);
        if (i == dragIndex)
        {
            g.setColour (col::cream);
            g.drawRoundedRectangle (nr.expanded (1.0f), 3.0f, 1.5f);
        }
        if (n.slide && i > 0)
        {
            const auto pr = noteRect (edit.notes[(size_t) i - 1]);
            g.setColour (col::cream.withAlpha (0.8f));
            g.drawLine (nr.getX() - 4.0f, pr.getCentreY(), nr.getX() + 4.0f, nr.getCentreY(), 1.6f);
            g.fillEllipse (nr.getX() + 1.0f, nr.getCentreY() - 2.0f, 4.0f, 4.0f);
        }
        if (nr.getWidth() > 24.0f && nr.getHeight() >= 9.0f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.setFont (label (juce::jmin (11.0f, nr.getHeight() - 1.0f)));
            g.drawText (midiNoteName (n.pitch), nr.withTrimmedLeft (n.slide ? 6.0f : 3.0f), juce::Justification::centredLeft, false);
        }
    }

    // frame
    g.setColour (juce::Colours::black);
    g.drawRect (b, 1.0f);
}

int PianoRoll::noteAt (juce::Point<float> pt, bool& edge) const
{
    for (int i = edit.numNotes; --i >= 0;)
    {
        const auto nr = noteRect (edit.notes[(size_t) i]);
        if (nr.expanded (0.0f, 0.5f).contains (pt))
        {
            edge = pt.x > nr.getRight() - juce::jmin (7.0f, nr.getWidth() * 0.35f);
            return i;
        }
    }
    edge = false;
    return -1;
}

void PianoRoll::showChordMenu (int slot)
{
    juce::PopupMenu m;
    m.addSectionHeader ("Bar " + juce::String (slot + 1) + " chord");
    const auto current = proc.getChords()[(size_t) slot];
    for (int root = 0; root < 12; ++root)
    {
        juce::PopupMenu sub;
        for (int q = 0; q < NumQualities; ++q)
        {
            const Chord c { root, q };
            sub.addItem (1000 + root * 16 + q, c.name() + "   (" + qualityName (q) + ")", true, c == current);
        }
        m.addSubMenu (noteNames()[root], sub, true, nullptr, current.root == root);
    }
    m.addSeparator();
    m.addItem (1, "Listen: put the next played chord here", true, listening && listenSlot == slot);

    juce::Component::SafePointer<PianoRoll> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [safe, slot] (int r)
    {
        if (safe == nullptr || r == 0) return;
        if (r == 1) { safe->proc.selectedSlot = slot; return; }
        r -= 1000;
        safe->proc.setChord (slot, { r / 16, r % 16 });
    });
}

void PianoRoll::mouseDown (const juce::MouseEvent& e)
{
    const auto pt = e.position;
    edit = proc.getPattern();

    if (pt.y < laneH)
    {
        if (pt.x >= keysW)
        {
            const int slot = juce::jlimit (0, edit.bars - 1, (int) ((pt.x - keysW) / (16.0f * stepWidth())));
            proc.selectedSlot = slot;
            showChordMenu (slot);
        }
        return;
    }
    if (pt.x < keysW) return;

    bool edge = false;
    const int idx = noteAt (pt, edge);
    if (idx < 0) return;

    if (e.mods.isPopupMenu())
    {
        edit.remove (idx);
        proc.commitPattern (edit, true);
        refresh (false);
        return;
    }
    if (e.mods.isShiftDown())
    {
        edit.notes[(size_t) idx].slide = ! edit.notes[(size_t) idx].slide;
        if (edit.notes[(size_t) idx].slide && idx > 0)
        {
            auto& prev = edit.notes[(size_t) idx - 1];
            prev.length = juce::jmax (prev.length, edit.notes[(size_t) idx].start - prev.start + 0.08f);
        }
        proc.commitPattern (edit, true);
        refresh (false);
        return;
    }
    dragIndex = idx;
    dragOrig = edit.notes[(size_t) idx];
    dragStart = pt;
    drag = edge ? Drag::resize : Drag::move;
    dragChanged = false;
    cache.invalidate();
    repaint();
}

void PianoRoll::mouseDrag (const juce::MouseEvent& e)
{
    if (dragIndex < 0 || drag == Drag::none) return;
    const float snap = e.mods.isAltDown() ? 0.25f : 1.0f;
    const float dxSteps = (e.position.x - dragStart.x) / stepWidth();
    auto& n = edit.notes[(size_t) dragIndex];
    const BassNote before = n;

    if (drag == Drag::move)
    {
        const int dp = -juce::roundToInt ((e.position.y - dragStart.y) / rowHeight());
        n.pitch = juce::jlimit (0, 127, dragOrig.pitch + dp);
        float st = std::round ((dragOrig.start + dxSteps) / snap) * snap;
        n.start = juce::jlimit (0.0f, edit.lengthSteps() - snap, st);
        n.length = juce::jmin (dragOrig.length, edit.lengthSteps() - n.start);
    }
    else
    {
        float len = std::round ((dragOrig.length + dxSteps) / snap) * snap;
        n.length = juce::jlimit (0.25f, edit.lengthSteps() - n.start, len);
    }

    if (n.pitch != before.pitch || n.start != before.start || n.length != before.length)
    {
        dragChanged = true;
        if (n.pitch < lowPitch) lowPitch = n.pitch;
        if (n.pitch >= lowPitch + range) lowPitch = n.pitch - range + 1;
        Pattern sorted = edit;
        sorted.sort();
        proc.commitPattern (sorted, false);   // live audition while dragging
        cache.invalidate();
        repaint();
    }
}

void PianoRoll::mouseUp (const juce::MouseEvent&)
{
    if (dragIndex >= 0 && dragChanged)
    {
        edit.sort();
        proc.commitPattern (edit, true);
    }
    dragIndex = -1;
    drag = Drag::none;
    refresh (false);
}

void PianoRoll::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto pt = e.position;
    if (pt.y < laneH || pt.x < keysW) return;
    edit = proc.getPattern();
    bool edge = false;
    const int idx = noteAt (pt, edge);
    if (idx >= 0) edit.remove (idx);
    else
    {
        BassNote n;
        n.start = juce::jlimit (0.0f, edit.lengthSteps() - 1.0f, std::floor ((pt.x - rollArea().getX()) / stepWidth()));
        n.pitch = juce::jlimit (0, 127, lowPitch + range - 1 - (int) ((pt.y - rollArea().getY()) / rowHeight()));
        n.length = 2.0f;
        for (int i = 0; i < edit.numNotes; ++i)   // don't run into the next note
        {
            const auto& o = edit.notes[(size_t) i];
            if (o.start > n.start) { n.length = juce::jmin (n.length, o.start - n.start); }
        }
        n.length = juce::jmax (0.5f, juce::jmin (n.length, edit.lengthSteps() - n.start));
        n.velocity = 100;
        edit.add (n);
    }
    edit.sort();
    proc.commitPattern (edit, true);
    refresh (false);
}

void PianoRoll::mouseMove (const juce::MouseEvent& e)
{
    bool edge = false;
    const int idx = (e.position.y >= laneH && e.position.x >= keysW) ? noteAt (e.position, edge) : -1;
    setMouseCursor (idx < 0 ? (e.position.y < laneH ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor)
                            : (edge ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::DraggingHandCursor));
}

void PianoRoll::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const int d = w.deltaY > 0 ? 1 : (w.deltaY < 0 ? -1 : 0);
    if (d == 0) return;
    lowPitch = juce::jlimit (0, 127 - range, lowPitch + d);
    cache.invalidate();
    repaint();
}

//==============================================================================
void Scope::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds();
    if (cache.needsRender (g, b))
    {
        auto cg = cache.beginRender();
        cg->fillAll (juce::Colour (0xff070708));
        auto r = b.toFloat();
        cg->setColour (juce::Colour (0xff3a0d10));
        for (int i = 1; i < 6; ++i) cg->fillRect (r.getWidth() * (float) i / 6.0f, 0.0f, 1.0f, r.getHeight());
        for (int i = 1; i < 4; ++i) cg->fillRect (0.0f, r.getHeight() * (float) i / 4.0f, r.getWidth(), 1.0f);
        cg->setColour (juce::Colour (0xff6a1a1f));
        cg->fillRect (0.0f, r.getCentreY(), r.getWidth(), 1.0f);
        cg->setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.07f), 0, 0, juce::Colours::transparentWhite, 0, r.getHeight() * 0.6f, false));
        cg->fillRect (r);
        cg->setColour (juce::Colours::black);
        cg->drawRect (r, 1.5f);
    }
    cache.draw (g, b);

    // copy the latest samples and trigger on a rising zero crossing for a stable picture
    const int w = proc.scopeWrite.load (std::memory_order_acquire);
    constexpr int N = AlphaBass8Processor::scopeSize;
    const int span = (int) snap.size();
    int start = (w - span - 1 + N) & (N - 1);
    for (int k = 0; k < 400; ++k)
    {
        const int i0 = (w - span - k - 2 + 2 * N) & (N - 1), i1 = (i0 + 1) & (N - 1);
        if (proc.scopeBuffer[(size_t) i0] <= 0.0f && proc.scopeBuffer[(size_t) i1] > 0.0f) { start = i1; break; }
    }
    float peak = 0.0f;
    for (int i = 0; i < span; ++i)
    {
        snap[(size_t) i] = proc.scopeBuffer[(size_t) ((start + i) & (N - 1))];
        peak = juce::jmax (peak, std::abs (snap[(size_t) i]));
    }
    if (peak < 1.0e-4f) return;

    const auto r = b.toFloat().reduced (2.0f);
    const float gain = 0.45f * r.getHeight() / juce::jmax (0.25f, peak);
    juce::Path path;
    for (int i = 0; i < span; i += 2)
    {
        const float x = r.getX() + r.getWidth() * (float) i / (float) (span - 1);
        const float y = r.getCentreY() - snap[(size_t) i] * gain;
        if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
    }
    g.setColour (col::red.withAlpha (0.35f));
    g.strokePath (path, juce::PathStrokeType (3.0f));
    g.setColour (juce::Colour (0xffff6b5e));
    g.strokePath (path, juce::PathStrokeType (1.2f));
}

//==============================================================================
void Meter::setLevel (float v)
{
    level = v;
    const float db = juce::Decibels::gainToDecibels (v, -60.0f);
    const int n = juce::jlimit (0, 12, (int) std::ceil ((db + 48.0f) / 4.0f));
    if (n != lit) { lit = n; repaint(); }
}

void Meter::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff070708));
    const auto r = getLocalBounds().toFloat().reduced (2.0f);
    const float segH = r.getHeight() / 12.0f;
    for (int i = 0; i < 12; ++i)
    {
        const auto seg = juce::Rectangle<float> (r.getX(), r.getBottom() - (float) (i + 1) * segH, r.getWidth(), segH).reduced (0.0f, 1.0f);
        const juce::Colour on = i >= 11 ? juce::Colour (0xffffe0a0) : (i >= 9 ? col::redBright : col::red);
        g.setColour (i < lit ? on : juce::Colour (0xff2a0a0c));
        g.fillRect (seg);
    }
}

//==============================================================================
void EnvDisplay::update()
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    const float na = v (pid::attack), nd = v (pid::decay), ns = v (pid::sustain), nr = v (pid::release);
    if (na == a && nd == d && ns == s && nr == r) return;
    a = na; d = nd; s = ns; r = nr;
    repaint();
}

void EnvDisplay::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.fillAll (juce::Colour (0xff070708));
    const auto r2 = b.reduced (4.0f, 5.0f);
    auto t = [] (float x) { return std::sqrt (juce::jmax (0.0f, x)); };   // perceptual time axis
    const float ta = t (a), td = t (d), tr = t (r), hold = 0.5f;
    const float total = ta + td + hold + tr;
    const float sx = r2.getWidth() / total;
    const float sl = s / 100.0f;
    juce::Path p;
    p.startNewSubPath (r2.getX(), r2.getBottom());
    p.lineTo (r2.getX() + ta * sx, r2.getY());
    p.quadraticTo (r2.getX() + (ta + td * 0.25f) * sx, r2.getBottom() - r2.getHeight() * sl, r2.getX() + (ta + td) * sx, r2.getBottom() - r2.getHeight() * sl);
    p.lineTo (r2.getX() + (ta + td + hold) * sx, r2.getBottom() - r2.getHeight() * sl);
    p.quadraticTo (r2.getX() + (ta + td + hold + tr * 0.2f) * sx, r2.getBottom(), r2.getRight(), r2.getBottom());
    juce::Path fill (p);
    fill.lineTo (r2.getX(), r2.getBottom());
    fill.closeSubPath();
    g.setColour (col::red.withAlpha (0.18f));
    g.fillPath (fill);
    g.setColour (juce::Colour (0xffff6b5e));
    g.strokePath (p, juce::PathStrokeType (1.6f));
    g.setColour (juce::Colours::black);
    g.drawRect (b, 1.5f);
}

//==============================================================================
MidiDragTile::MidiDragTile (AlphaBass8Processor& p) : proc (p)
{
    setTooltip ("Drag into your DAW (FL Studio piano roll / playlist, Ableton, Logic...) to drop the bassline as MIDI. Click to save a .mid file.");
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
}

void MidiDragTile::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const bool over = isMouseOver (true);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (r.translated (0, 1.5f), 4.0f);
    g.setGradientFill (juce::ColourGradient (over ? juce::Colour (0xff6a1820) : juce::Colour (0xff4a1015), 0, r.getY(),
                                             juce::Colour (0xff1c0507), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (over ? col::redBright : col::red);
    g.drawRoundedRectangle (r, 4.0f, 1.2f);

    // mini MIDI clip icon
    auto icon = r.removeFromLeft (r.getHeight()).reduced (6.0f);
    g.setColour (col::cream.withAlpha (0.25f));
    g.fillRoundedRectangle (icon, 2.0f);
    g.setColour (col::cream);
    const float u = icon.getWidth() / 6.0f;
    g.fillRect (icon.getX() + u * 0.5f, icon.getBottom() - u * 2.0f, u * 2.0f, u * 0.9f);
    g.fillRect (icon.getX() + u * 2.7f, icon.getY() + u * 2.4f, u * 1.4f, u * 0.9f);
    g.fillRect (icon.getX() + u * 4.2f, icon.getY() + u * 0.8f, u * 1.3f, u * 0.9f);

    g.setColour (col::cream);
    g.setFont (display (15.0f));
    g.drawText ("DRAG MIDI", r.withTrimmedRight (4.0f), juce::Justification::centred, false);
}

void MidiDragTile::mouseDown (const juce::MouseEvent&) { dragging = false; }

void MidiDragTile::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    const auto f = proc.exportMidiToTempFile();
    if (f.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

void MidiDragTile::mouseUp (const juce::MouseEvent& e)
{
    if (dragging || ! e.mouseWasClicked()) { dragging = false; return; }
    const auto suggested = proc.exportMidiToTempFile().getFileName();
    chooser = std::make_unique<juce::FileChooser> ("Save MIDI bassline",
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (suggested), "*.mid");
    juce::Component::SafePointer<MidiDragTile> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                          | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        auto f = fc.getResult();
        if (f == juce::File()) return;
        safe->proc.writeMidiFile (f.withFileExtension (".mid"));
    });
}

//==============================================================================
void LcdLabel::setText (const juce::String& t, bool alert)
{
    if (t == text && alert == alertState) return;
    text = t; alertState = alert;
    repaint();
}

void LcdLabel::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.fillAll (juce::Colour (0xff050101));
    g.setGradientFill (juce::ColourGradient (col::lcd.brighter (0.08f), 0, 0, col::lcd, 0, r.getHeight(), false));
    g.fillRect (r.reduced (1.5f));
    g.setColour (juce::Colour (0xff2b2b30));
    g.drawRect (r, 1.0f);
    g.setColour (alertState ? juce::Colour (0xffffc46a) : col::lcdText);
    g.setFont (mono (fontHeight));
    g.drawFittedText (text, getLocalBounds().reduced (7, 2), just, 2, 0.85f);
}
//==============================================================================
BpmBox::BpmBox (juce::RangedAudioParameter& p)
    : param (p), attachment (p, [this] (float v) { value = v; repaint(); })
{
    setOpaque (true);
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    setTooltip ("Tempo: drag up / down (Shift = fine), mouse wheel or arrows. Double-click to type an exact BPM.");
    editor.setJustification (juce::Justification::centred);
    editor.setInputRestrictions (7, "0123456789.,");
    editor.setSelectAllWhenFocused (true);
    editor.setFont (theme::mono (15.0f));
    editor.setColour (juce::TextEditor::backgroundColourId, theme::col::lcd);
    editor.setColour (juce::TextEditor::textColourId, juce::Colours::white);
    editor.setColour (juce::TextEditor::highlightColourId, theme::col::red.withAlpha (0.6f));
    editor.setColour (juce::CaretComponent::caretColourId, juce::Colours::white);
    editor.onReturnKey = [this] { commitEditor(); };
    editor.onFocusLost = [this] { commitEditor(); };
    editor.onEscapeKey = [this] { editor.setVisible (false); repaint(); };
    addChildComponent (editor);
    attachment.sendInitialUpdate();
}

juce::String BpmBox::format (double v)
{
    if (std::abs (v - std::round (v)) < 0.005) return juce::String (juce::roundToInt (v));
    auto t = juce::String (v, 2);
    while (t.endsWithChar ('0')) t = t.dropLastCharacters (1);
    return t;
}

void BpmBox::resized() { editor.setBounds (getLocalBounds().withTrimmedRight (18).reduced (2)); }

void BpmBox::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.fillAll (juce::Colour (0xff050101));
    g.setGradientFill (juce::ColourGradient (theme::col::lcd.brighter (0.08f), 0, 0, theme::col::lcd, 0, r.getHeight(), false));
    g.fillRect (r.reduced (1.5f));
    g.setColour (isMouseOver (true) ? theme::col::redDim : juce::Colour (0xff2b2b30));
    g.drawRect (r, 1.0f);
    if (! editor.isVisible())
    {
        g.setColour (theme::col::lcdText);
        g.setFont (theme::mono (15.0f));
        g.drawText (format (value) + " BPM", getLocalBounds().withTrimmedRight (18), juce::Justification::centred, false);
    }
    // arrows
    g.setColour (theme::col::red);
    for (int k = 0; k < 2; ++k)
    {
        const auto a = (k == 0 ? upArrow() : downArrow()).toFloat().reduced (5.0f, 3.0f);
        juce::Path tri;
        if (k == 0) tri.addTriangle (a.getX(), a.getBottom(), a.getRight(), a.getBottom(), a.getCentreX(), a.getY());
        else        tri.addTriangle (a.getX(), a.getY(), a.getRight(), a.getY(), a.getCentreX(), a.getBottom());
        g.fillPath (tri);
    }
}

void BpmBox::setBpm (double v, bool gesture)
{
    const auto range = param.getNormalisableRange();
    v = juce::jlimit ((double) range.start, (double) range.end, std::round (v * 100.0) / 100.0);
    value = v;
    if (gesture) attachment.setValueAsPartOfGesture ((float) v);
    else attachment.setValueAsCompleteGesture ((float) v);
    repaint();
}

void BpmBox::mouseDown (const juce::MouseEvent&)
{
    dragged = false;
    dragStartValue = value;
}

void BpmBox::mouseDrag (const juce::MouseEvent& e)
{
    const int dy = -e.getDistanceFromDragStartY();
    if (! dragged && std::abs (dy) < 3) return;
    if (! dragged) { dragged = true; attachment.beginGesture(); inGesture = true; }
    const double v = e.mods.isShiftDown() ? dragStartValue + dy * 0.1 * 0.25
                                          : std::round (dragStartValue + dy * 0.25);   // 4 px per BPM
    setBpm (e.mods.isShiftDown() ? std::round (v * 10.0) / 10.0 : v, true);
}

void BpmBox::mouseUp (const juce::MouseEvent& e)
{
    if (inGesture) { attachment.endGesture(); inGesture = false; return; }
    if (e.mouseWasClicked() && e.getNumberOfClicks() == 1)
    {
        const double stepSize = e.mods.isShiftDown() ? 0.1 : 1.0;
        if (upArrow().contains (e.getPosition()))   setBpm (value + stepSize, false);
        if (downArrow().contains (e.getPosition())) setBpm (value - stepSize, false);
    }
}

void BpmBox::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (upArrow().contains (e.getPosition()) || downArrow().contains (e.getPosition())) return;
    showEditor();
}

void BpmBox::showEditor()
{
    editor.setText (format (value), false);
    editor.setVisible (true);
    editor.grabKeyboardFocus();
    editor.selectAll();
    repaint();
}

void BpmBox::commitEditor()
{
    if (! editor.isVisible()) return;
    const double v = editor.getText().replaceCharacter (',', '.').getDoubleValue();
    editor.setVisible (false);
    if (v > 0.0) setBpm (v, false);
    repaint();
}

void BpmBox::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (std::abs (w.deltaY) < 1.0e-4f) return;
    const double stepSize = e.mods.isShiftDown() ? 0.1 : 1.0;
    setBpm (value + (w.deltaY > 0 ? stepSize : -stepSize), false);
}
} // namespace ab8
