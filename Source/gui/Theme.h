// Colours, fonts, cached-image helper and vector artwork (dachshund logo).
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "AlphaAssets.h"

namespace ab8::theme
{
namespace col
{
    inline const juce::Colour bg        { 0xff0a0a0c };
    inline const juce::Colour header    { 0xff1b1b1f };
    inline const juce::Colour panel     { 0xff4b0d12 };
    inline const juce::Colour panelDark { 0xff35080c };
    inline const juce::Colour panelHead { 0xff7d141b };
    inline const juce::Colour border    { 0xff150405 };
    inline const juce::Colour red       { 0xffe3262e };
    inline const juce::Colour redBright { 0xffff4040 };
    inline const juce::Colour redDim    { 0xff8a1a1f };
    inline const juce::Colour cream     { 0xffefe6da };
    inline const juce::Colour creamDim  { 0xffb8ada0 };
    inline const juce::Colour lcd       { 0xff110304 };
    inline const juce::Colour lcdText   { 0xffff3a35 };
    inline const juce::Colour metal     { 0xff2a2a2f };
    inline const juce::Colour rollBg    { 0xff0e0e11 };
}

struct Fonts
{
    juce::Typeface::Ptr display, label, mono;
    static Fonts& get()
    {
        static Fonts f;
        return f;
    }
    Fonts()
    {
        display = juce::Typeface::createSystemTypefaceFor (AlphaAssets::AntonRegular_ttf, (size_t) AlphaAssets::AntonRegular_ttfSize);
        label   = juce::Typeface::createSystemTypefaceFor (AlphaAssets::FiraSansSemiBold_ttf, (size_t) AlphaAssets::FiraSansSemiBold_ttfSize);
        mono    = juce::Typeface::createSystemTypefaceFor (AlphaAssets::AnonymousProBold_ttf, (size_t) AlphaAssets::AnonymousProBold_ttfSize);
    }
};

inline juce::Font display (float h) { return juce::Font (juce::FontOptions (Fonts::get().display).withHeight (h)); }
inline juce::Font label (float h)   { return juce::Font (juce::FontOptions (Fonts::get().label).withHeight (h)); }
inline juce::Font mono (float h)    { return juce::Font (juce::FontOptions (Fonts::get().mono).withHeight (h)); }

inline float physicalScale (juce::Graphics& g)
{
    return juce::jmax (0.25f, g.getInternalContext().getPhysicalPixelScaleFactor());
}

//==============================================================================
/** Renders a static layer once (per size / pixel scale) and blits it afterwards. */
struct ImageCache
{
    juce::Image image;
    float scale = 0.0f;

    bool needsRender (juce::Graphics& g, juce::Rectangle<int> bounds)
    {
        const float s = physicalScale (g);
        const int w = juce::roundToInt ((float) bounds.getWidth() * s), h = juce::roundToInt ((float) bounds.getHeight() * s);
        if (image.isValid() && std::abs (s - scale) < 0.001f && image.getWidth() == w && image.getHeight() == h)
            return false;
        scale = s;
        image = juce::Image (juce::Image::ARGB, juce::jmax (1, w), juce::jmax (1, h), true);
        return true;
    }

    std::unique_ptr<juce::Graphics> beginRender()
    {
        auto g = std::make_unique<juce::Graphics> (image);
        g->addTransform (juce::AffineTransform::scale (scale));
        return g;
    }

    void draw (juce::Graphics& g, juce::Rectangle<int> bounds) const
    {
        g.drawImage (image, bounds.toFloat(), juce::RectanglePlacement::stretchToFit);
    }

    void invalidate() { image = {}; }
};

//==============================================================================
/** A small dachshund (sausage dog) in profile, facing right, inside a 100 x 50 box. */
inline juce::Path dachshundBody()
{
    juce::Path p;
    p.addRoundedRectangle (20.0f, 17.0f, 58.0f, 19.0f, 9.5f);                 // long sausage body
    p.addRoundedRectangle (24.0f, 30.0f, 7.0f, 14.0f, 3.0f);                  // back legs
    p.addRoundedRectangle (33.0f, 31.0f, 6.0f, 13.0f, 3.0f);
    p.addRoundedRectangle (63.0f, 31.0f, 6.0f, 13.0f, 3.0f);                  // front legs
    p.addRoundedRectangle (71.0f, 30.0f, 7.0f, 14.0f, 3.0f);

    juce::Path neck;                                                          // neck rising to the head
    neck.startNewSubPath (66.0f, 20.0f);
    neck.quadraticTo (72.0f, 9.0f, 80.0f, 8.0f);
    neck.lineTo (86.0f, 16.0f);
    neck.quadraticTo (80.0f, 24.0f, 76.0f, 30.0f);
    neck.closeSubPath();
    p.addPath (neck);

    p.addEllipse (75.0f, 4.0f, 17.0f, 15.0f);                                 // head
    p.addRoundedRectangle (86.0f, 9.5f, 13.0f, 8.0f, 4.0f);                   // long snout

    juce::Path tail;                                                          // little tail up
    tail.startNewSubPath (22.0f, 21.0f);
    tail.quadraticTo (13.0f, 17.0f, 9.0f, 7.0f);
    tail.quadraticTo (15.0f, 14.0f, 24.0f, 17.5f);
    tail.closeSubPath();
    p.addPath (tail);
    return p;
}

inline juce::Path dachshundEar()
{
    juce::Path ear;
    ear.addEllipse (-4.0f, -8.5f, 8.0f, 17.0f);
    ear.applyTransform (juce::AffineTransform::rotation (0.35f).translated (79.5f, 15.0f));
    return ear;
}

inline void drawDachshund (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour fill, juce::Colour outline)
{
    const auto t = juce::RectanglePlacement (juce::RectanglePlacement::centred)
                       .getTransformToFit ({ 0.0f, 0.0f, 100.0f, 50.0f }, area);
    auto body = dachshundBody();
    body.applyTransform (t);
    auto ear = dachshundEar();
    ear.applyTransform (t);
    const float sc = area.getWidth() / 100.0f;

    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillPath (body, juce::AffineTransform::translation (1.5f * sc, 2.0f * sc));
    // outline first (thick stroke), then the fill on top: the overlapping shapes read as one silhouette
    g.setColour (outline);
    g.strokePath (body, juce::PathStrokeType (2.6f * sc, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setGradientFill (juce::ColourGradient (fill.brighter (0.35f), area.getX(), area.getY(),
                                             fill.darker (0.35f), area.getX(), area.getBottom(), false));
    g.fillPath (body);

    g.setColour (fill.darker (0.6f));
    g.fillPath (ear);
    g.setColour (outline);
    g.strokePath (ear, juce::PathStrokeType (1.0f * sc));

    // eye, nose, collar
    auto pt = [&t] (float x, float y) { return juce::Point<float> (x, y).transformedBy (t); };
    const auto eye = pt (87.0f, 9.5f), nose = pt (98.5f, 12.0f);
    g.setColour (outline);
    g.fillEllipse (eye.x - 1.6f * sc, eye.y - 1.6f * sc, 3.2f * sc, 3.2f * sc);
    g.setColour (juce::Colours::black);
    g.fillEllipse (nose.x - 2.0f * sc, nose.y - 2.0f * sc, 4.0f * sc, 4.0f * sc);
    juce::Path collar;
    collar.startNewSubPath (pt (70.5f, 15.0f));
    collar.lineTo (pt (78.0f, 25.0f));
    g.setColour (outline);
    g.strokePath (collar, juce::PathStrokeType (2.4f * sc, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const auto tag = pt (75.5f, 26.0f);
    g.setColour (juce::Colour (0xffd8b24a));
    g.fillEllipse (tag.x - 1.8f * sc, tag.y - 1.8f * sc, 3.6f * sc, 3.6f * sc);
}
} // namespace ab8::theme
