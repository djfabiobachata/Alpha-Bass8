#include "AlphaLookAndFeel.h"

namespace ab8
{
using namespace theme;

AlphaLookAndFeel::AlphaLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, col::header);
    setColour (juce::PopupMenu::textColourId, col::cream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::red);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::ComboBox::textColourId, col::lcdText);
    setColour (juce::ComboBox::backgroundColourId, col::lcd);
    setColour (juce::Label::textColourId, col::cream);
    setColour (juce::TextButton::textColourOffId, col::cream);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::Slider::textBoxTextColourId, col::lcdText);
    setColour (juce::Slider::textBoxBackgroundColourId, col::lcd);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TooltipWindow::backgroundColourId, col::header);
    setColour (juce::TooltipWindow::textColourId, col::cream);
    setColour (juce::BubbleComponent::backgroundColourId, col::lcd);
    setColour (juce::AlertWindow::backgroundColourId, col::header);
    setColour (juce::AlertWindow::textColourId, col::cream);
    setColour (juce::TextEditor::backgroundColourId, col::lcd);
    setColour (juce::TextEditor::textColourId, col::lcdText);
    setColour (juce::TextEditor::outlineColourId, col::redDim);
    setColour (juce::TextEditor::focusedOutlineColourId, col::red);
    setColour (juce::ResizableWindow::backgroundColourId, col::bg);
    setDefaultSansSerifTypeface (Fonts::get().label);
}

//==============================================================================
// Knob: the ridged silver body is rendered once per pixel size; only the pointer and arc are drawn per paint.
const juce::Image& AlphaLookAndFeel::knobBody (int d)
{
    auto it = knobCache.find (d);
    if (it != knobCache.end()) return it->second;

    juce::Image img (juce::Image::ARGB, d, d, true);
    juce::Graphics g (img);
    const float D = (float) d, c = D * 0.5f;
    const float outer = D * 0.5f - D * 0.09f;   // leave room for the value arc

    // drop shadow
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (c - outer + D * 0.025f, c - outer + D * 0.05f, outer * 2.0f, outer * 2.0f);

    // ridged skirt
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe9e9e9), c, c - outer, juce::Colour (0xff6c6c70), c, c + outer, false));
    g.fillEllipse (c - outer, c - outer, outer * 2.0f, outer * 2.0f);
    const int ridges = 28;
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    for (int i = 0; i < ridges; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / (float) ridges;
        const float r1 = outer * 0.80f, r2 = outer * 0.99f;
        g.drawLine (c + r1 * std::sin (a), c - r1 * std::cos (a), c + r2 * std::sin (a), c - r2 * std::cos (a), juce::jmax (0.8f, D * 0.018f));
    }
    g.setColour (juce::Colour (0xff1a1a1a));
    g.drawEllipse (c - outer, c - outer, outer * 2.0f, outer * 2.0f, juce::jmax (1.0f, D * 0.02f));

    // cap
    const float cap = outer * 0.74f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff4f4f2), c - cap * 0.5f, c - cap,
                                             juce::Colour (0xff9c9ca2), c + cap * 0.4f, c + cap, false));
    g.fillEllipse (c - cap, c - cap, cap * 2.0f, cap * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.drawEllipse (c - cap + 1, c - cap + 1, cap * 2.0f - 2, cap * 2.0f - 2, juce::jmax (0.7f, D * 0.012f));
    g.setColour (juce::Colour (0xff3a3a3e));
    g.drawEllipse (c - cap, c - cap, cap * 2.0f, cap * 2.0f, juce::jmax (0.7f, D * 0.012f));

    return knobCache.emplace (d, std::move (img)).first->second;
}

void AlphaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    const float size = (float) juce::jmin (w, h);
    const auto area = juce::Rectangle<float> (size, size).withCentre ({ x + w * 0.5f, y + h * 0.5f });
    const int px = juce::roundToInt (size * physicalScale (g));
    g.drawImage (knobBody (juce::jmax (8, px)), area, juce::RectanglePlacement::stretchToFit);

    const float c = size * 0.5f, cx = area.getCentreX(), cy = area.getCentreY();
    const float arcR = c - size * 0.045f;
    const float angle = start + pos * (end - start);
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;

    juce::Path track;
    track.addCentredArc (cx, cy, arcR, arcR, 0.0f, start, end, true);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.strokePath (track, juce::PathStrokeType (size * 0.05f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    const float from = bipolar ? (start + end) * 0.5f : start;
    val.addCentredArc (cx, cy, arcR, arcR, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
    g.setColour (s.isEnabled() ? col::red : col::redDim);
    g.strokePath (val, juce::PathStrokeType (size * 0.05f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // pointer
    const float r1 = c * 0.18f, r2 = c * 0.66f;
    const float sx = std::sin (angle), cy2 = -std::cos (angle);
    g.setColour (juce::Colour (0xff141414));
    g.drawLine (cx + sx * r1, cy + cy2 * r1, cx + sx * r2, cy + cy2 * r2, juce::jmax (1.5f, size * 0.06f));
    g.setColour (col::red);
    g.drawLine (cx + sx * r1 * 1.6f, cy + cy2 * r1 * 1.6f, cx + sx * r2, cy + cy2 * r2, juce::jmax (1.0f, size * 0.03f));
}

void AlphaLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float, float, float,
                                         juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (style != juce::Slider::LinearBar && style != juce::Slider::LinearBarVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, 0, 0, 0, style, s);
        return;
    }
    // LCD value box (drag up/down to change)
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    g.setColour (col::lcd);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);
    g.setColour (col::lcdText);
    g.setFont (mono ((float) h * 0.62f));
    g.drawText (s.getTextFromValue (s.getValue()), r, juce::Justification::centred, false);
}

juce::Label* AlphaLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (mono (13.0f));
    l->setColour (juce::Label::textColourId, col::lcdText);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    return l;
}

//==============================================================================
void AlphaLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h);
    g.setColour (juce::Colour (0xff050101));
    g.fillRoundedRectangle (r, 3.0f);
    g.setGradientFill (juce::ColourGradient (col::lcd.brighter (0.08f), 0, 0, col::lcd, 0, (float) h, false));
    g.fillRoundedRectangle (r.reduced (1.5f), 2.5f);
    g.setColour (box.hasKeyboardFocus (false) || box.isMouseOver (true) ? col::redDim : juce::Colour (0xff2b2b30));
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);

    // arrow
    const float as = juce::jmin (7.0f, h * 0.3f);
    juce::Path tri;
    tri.addTriangle ((float) w - as * 2.0f, h * 0.5f - as * 0.35f, (float) w - as, h * 0.5f - as * 0.35f, (float) w - as * 1.5f, h * 0.5f + as * 0.45f);
    g.setColour (box.isEnabled() ? col::red : col::redDim);
    g.fillPath (tri);
}

juce::Font AlphaLookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    return mono (juce::jlimit (11.0f, 22.0f, (float) box.getHeight() * 0.58f));
}

void AlphaLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (6, 1, box.getWidth() - 6 - juce::jmin (18, box.getHeight()), box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
}

//==============================================================================
void AlphaLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    const bool primary = b.getProperties().getWithDefault ("primary", false);

    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (r.translated (0, 1.5f), 4.0f);

    juce::Colour top = primary ? col::red : juce::Colour (0xff3a3a40);
    juce::Colour bot = primary ? col::red.darker (0.55f) : juce::Colour (0xff1e1e22);
    if (on && ! primary) { top = juce::Colour (0xff5a1218); bot = juce::Colour (0xff320a0d); }
    if (over) { top = top.brighter (0.12f); bot = bot.brighter (0.08f); }
    if (down) std::swap (top, bot);
    g.setGradientFill (juce::ColourGradient (top, 0, r.getY(), bot, 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawLine (r.getX() + 4, r.getY() + 1.0f, r.getRight() - 4, r.getY() + 1.0f, 1.0f);
    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    if (b.getClickingTogglesState() || (bool) b.getProperties().getWithDefault ("led", false))
    {
        // LED
        const float d = juce::jmin (7.0f, r.getHeight() * 0.3f);
        auto led = juce::Rectangle<float> (d, d).withCentre ({ r.getX() + 4.0f + d, r.getCentreY() });
        if (on)
        {
            g.setColour (col::redBright.withAlpha (0.35f));
            g.fillEllipse (led.expanded (2.5f));
        }
        g.setColour (on ? col::redBright : juce::Colour (0xff3a0f12));
        g.fillEllipse (led);
        g.setColour (juce::Colours::black);
        g.drawEllipse (led, 0.8f);
    }
}

juce::Font AlphaLookAndFeel::getTextButtonFont (juce::TextButton& b, int h)
{
    const bool primary = b.getProperties().getWithDefault ("primary", false);
    return primary ? display (juce::jmin (20.0f, h * 0.58f)) : label (juce::jmin (13.0f, h * 0.5f));
}

void AlphaLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    auto r = b.getLocalBounds();
    if (b.getClickingTogglesState() || (bool) b.getProperties().getWithDefault ("led", false)) r.removeFromLeft (juce::jmin (16, r.getHeight() / 2 + 6));
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (b.isEnabled() ? (b.getToggleState() ? juce::Colours::white : col::cream) : col::creamDim.withAlpha (0.4f));
    g.drawFittedText (b.getButtonText(), r.reduced (3, 0), juce::Justification::centred, 1, 0.8f);
}

//==============================================================================
void AlphaLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (col::header);
    g.setColour (col::redDim);
    g.drawRect (0, 0, w, h, 1);
}

juce::Font AlphaLookAndFeel::getPopupMenuFont() { return label (15.0f); }

void AlphaLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name)
{
    g.setFont (display (15.0f));
    g.setColour (col::red);
    g.drawFittedText (name.toUpperCase(), area.reduced (10, 0), juce::Justification::bottomLeft, 1);
}

void AlphaLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                                          bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                                          const juce::String& shortcut, const juce::Drawable* icon, const juce::Colour* textColour)
{
    if (isSeparator)
    {
        g.setColour (col::redDim.withAlpha (0.6f));
        g.fillRect (area.reduced (8, area.getHeight() / 2).withHeight (1));
        return;
    }
    LookAndFeel_V4::drawPopupMenuItem (g, area, false, isActive, isHighlighted, isTicked, hasSubMenu, text, shortcut, icon, textColour);
}

//==============================================================================
void AlphaLookAndFeel::drawBubble (juce::Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>& body)
{
    g.setColour (col::lcd);
    g.fillRoundedRectangle (body, 3.0f);
    g.setColour (col::redDim);
    g.drawRoundedRectangle (body.reduced (0.5f), 3.0f, 1.0f);
}

juce::Font AlphaLookAndFeel::getSliderPopupFont (juce::Slider&) { return mono (14.0f); }
int AlphaLookAndFeel::getSliderPopupPlacement (juce::Slider&) { return juce::BubbleComponent::above; }

void AlphaLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    g.fillAll (col::header);
    g.setColour (col::redDim);
    g.drawRect (0, 0, w, h, 1);
    g.setColour (col::cream);
    g.setFont (label (13.0f));
    g.drawFittedText (text, juce::Rectangle<int> (w, h).reduced (6, 3), juce::Justification::centredLeft, 4);
}

juce::Rectangle<int> AlphaLookAndFeel::getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos, juce::Rectangle<int> parentArea)
{
    const auto f = label (13.0f);
    const int w = juce::jmin (320, juce::roundToInt (juce::GlyphArrangement::getStringWidth (f, tipText)) + 16);
    const int lines = juce::jmax (1, juce::roundToInt (juce::GlyphArrangement::getStringWidth (f, tipText) / 300.0f + 0.5f));
    const int h = 8 + lines * 16;
    return juce::Rectangle<int> (screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 24,
                                 screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 6) : screenPos.y + 6, w, h)
               .constrainedWithin (parentArea);
}
} // namespace ab8
