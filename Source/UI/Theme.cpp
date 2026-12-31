// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Theme.h"

#include "CnoidalAssets.h"

#include <map>
#include <tuple>

namespace cnoidal
{

namespace
{
    struct Typefaces
    {
        Typefaces()
        {
            sans[0] = load (CnoidalAssets::IBMPlexSansCondensedRegular_ttf, CnoidalAssets::IBMPlexSansCondensedRegular_ttfSize);
            sans[1] = load (CnoidalAssets::IBMPlexSansCondensedMedium_ttf, CnoidalAssets::IBMPlexSansCondensedMedium_ttfSize);
            sans[2] = load (CnoidalAssets::IBMPlexSansCondensedSemiBold_ttf, CnoidalAssets::IBMPlexSansCondensedSemiBold_ttfSize);
            sans[3] = load (CnoidalAssets::IBMPlexSansCondensedBold_ttf, CnoidalAssets::IBMPlexSansCondensedBold_ttfSize);
            mono[0] = load (CnoidalAssets::IBMPlexMonoRegular_ttf, CnoidalAssets::IBMPlexMonoRegular_ttfSize);
            mono[1] = load (CnoidalAssets::IBMPlexMonoMedium_ttf, CnoidalAssets::IBMPlexMonoMedium_ttfSize);
            mono[2] = load (CnoidalAssets::IBMPlexMonoSemiBold_ttf, CnoidalAssets::IBMPlexMonoSemiBold_ttfSize);
            mono[3] = mono[2];
        }

        static juce::Typeface::Ptr load (const char* data, int size)
        {
            return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
        }

        juce::Typeface::Ptr sans[4], mono[4];

        // Fonts as uiFont and monoFont make them, and the widths of fixed texts in them, kept
        // for as long as the typefaces are: made or measured once, not each time something is
        // drawn (some of it is drawn thirty times a second).
        using FontKey = std::tuple<bool, int, float, float>;           // mono, weight, size, tracking
        std::map<FontKey, juce::Font> fonts;
        std::map<std::tuple<bool, int, float, float, juce::String>, float> widths;
        juce::SpinLock keptLock;
    };

    bool night = false;

    // Jacobi's elliptic function cn (u | m) by the arithmetic-geometric mean, and the quarter period K (m).
    double ellipticK (double m)
    {
        double a = 1.0, b = std::sqrt (1.0 - m);
        while (std::abs (a - b) > 1e-12)
        {
            const double an = 0.5 * (a + b);
            b = std::sqrt (a * b);
            a = an;
        }
        return juce::MathConstants<double>::pi / (2.0 * a);
    }

    double jacobiCn (double u, double m)
    {
        if (m < 1e-12)
            return std::cos (u);
        double a[40], c[40];
        a[0] = 1.0;
        double b = std::sqrt (1.0 - m);
        c[0] = std::sqrt (m);
        int n = 0;
        while (std::abs (c[n]) > 1e-12 && n < 38)
        {
            a[n + 1] = 0.5 * (a[n] + b);
            c[n + 1] = 0.5 * (a[n] - b);
            b = std::sqrt (a[n] * b);
            ++n;
        }
        double phi = std::ldexp (a[n] * u, n);
        for (int i = n; i > 0; --i)
            phi = 0.5 * (phi + std::asin (juce::jlimit (-1.0, 1.0, c[i] / a[i] * std::sin (phi))));
        return std::cos (phi);
    }

    juce::Path strokeOf (const juce::Path& p, float thickness)
    {
        juce::Path out;
        juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (out, p);
        return out;
    }
}

struct CnoidalLookAndFeel::Fonts
{
    juce::SharedResourcePointer<Typefaces> faces;
};

namespace
{
    // Sizes are given as on the web (the em size, CSS font-size), and so is the letter spacing
    // (a fraction of the em). JUCE's own height is the ascent plus the descent, about 1.3 em.
    std::atomic<int> madeFonts { 0 }, measuredTexts { 0 };

    juce::Font sizedFont (const juce::Typeface::Ptr& face, float size, float tracking)
    {
        ++madeFonts;
        juce::Font f (juce::FontOptions (face).withPointHeight (size));
        if (! juce::exactlyEqual (tracking, 0.0f))
            f = f.withExtraKerningFactor (tracking * size / juce::jmax (1.0f, f.getHeight()));
        return f;
    }
}

namespace
{
    juce::Font keptFont (Typefaces& faces, bool mono, Weight weight, float size, float tracking)
    {
        const Typefaces::FontKey key { mono, (int) weight, size, tracking };
        const juce::SpinLock::ScopedLockType sl (faces.keptLock);
        auto it = faces.fonts.find (key);
        if (it == faces.fonts.end())
            it = faces.fonts.emplace (key, sizedFont ((mono ? faces.mono : faces.sans)[(int) weight], size, tracking)).first;
        return it->second;
    }
}

juce::Font uiFont (float size, Weight weight, float tracking)
{
    const juce::SharedResourcePointer<Typefaces> faces;
    return keptFont (*faces, false, weight, size, tracking);
}

juce::Font monoFont (float size, Weight weight, float tracking)
{
    const juce::SharedResourcePointer<Typefaces> faces;
    return keptFont (*faces, true, weight, size, tracking);
}

float fixedTextWidth (bool mono, float height, Weight weight, float tracking, const juce::String& text)
{
    const juce::SharedResourcePointer<Typefaces> faces;
    const auto key = std::make_tuple (mono, (int) weight, height, tracking, text);
    {
        const juce::SpinLock::ScopedLockType sl (faces->keptLock);
        if (const auto it = faces->widths.find (key); it != faces->widths.end())
            return it->second;
    }
    ++measuredTexts;
    const float w = juce::GlyphArrangement::getStringWidth (keptFont (*faces, mono, weight, height, tracking), text);
    const juce::SpinLock::ScopedLockType sl (faces->keptLock);
    faces->widths[key] = w;
    return w;
}

int fontsMade() noexcept            { return madeFonts.load(); }
int fixedTextsMeasured() noexcept   { return measuredTexts.load(); }

// ---------------------------------------------------------------------------------------------
void applyPalette (bool nightChart)
{
    night = nightChart;
    using namespace col;
    paper    = juce::Colour (night ? 0xff0f1820 : 0xfff1ece1);
    ink      = juce::Colour (night ? 0xffe8e2d4 : 0xff18283a);
    slate    = juce::Colour (night ? 0xff8e99a6 : 0xff5a6573);
    buoy     = juce::Colour (night ? 0xffff6b3d : 0xffd9481c);
    buoyText = juce::Colour (night ? 0xffff8a63 : 0xffa8370f);

    bg = panel = cap = paper;
    panelEdge = rule (0.24f);
    display   = rule (0.035f);
    control   = rule (0.16f);
    controlHi = rule (0.32f);
    grid      = rule (0.10f);
    text      = ink;
    textDim   = slate;
    textFaint = paper.interpolatedWith (slate, 0.62f);
    accent    = buoy;
    warn = learn = buoyText;
    good      = ink;
    menu      = night ? rule (0.05f) : paper.brighter (0.04f).interpolatedWith (juce::Colours::white, 0.35f);
}

bool isNightPalette() noexcept
{
    return night;
}

void colourTextBox (juce::TextEditor& box, juce::Colour outline, juce::Colour focusedOutline)
{
    box.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
    box.setColour (juce::TextEditor::outlineColourId, outline);
    box.setColour (juce::TextEditor::focusedOutlineColourId, focusedOutline);
    box.applyColourToAllText (col::ink);                // (and sets the colour for what is typed next)
    box.setTextToShowWhenEmpty (box.getTextToShowWhenEmpty(), col::slate);
}

// On the chart every modulation source is the one signal colour; codes, not colours, tell them apart.
juce::Colour modColour (int s)
{
    return s > cno::ModSrc::None ? col::buoy : col::slate;
}

juce::String modCode (int s)
{
    static const char* const codes[cno::ModSrc::Count] = {
        "-", "E1", "E2", "E3", "E4", "L1", "L2", "L3", "L4", "M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8",
        "Vel", "Key", "Whl", "AT", "Bnd", "Rnd", "Sld", "S1", "S2" };
    return codes[juce::jlimit (0, cno::ModSrc::Count - 1, s)];
}

juce::String modShortName (int s)
{
    static const char* const names[cno::ModSrc::Count] = {
        "-", "ENV 1", "ENV 2", "ENV 3", "ENV 4", "LFO 1", "LFO 2", "LFO 3", "LFO 4",
        "MACRO 1", "MACRO 2", "MACRO 3", "MACRO 4", "MACRO 5", "MACRO 6", "MACRO 7", "MACRO 8",
        "VELOCITY", "KEY TRACK", "MOD WHEEL", "AFTERTOUCH", "PITCH BEND", "RANDOM", "SLIDE", "SEQ 1", "SEQ 2" };
    return names[juce::jlimit (0, cno::ModSrc::Count - 1, s)];
}

void drawText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, juce::Colour colour,
               float height, Weight weight, juce::Justification just, float tracking)
{
    if (text.isEmpty() || area.getWidth() < 2.0f)
        return;
    g.setColour (colour);
    g.setFont (uiFont (height, weight, tracking));
    g.drawText (text, area, just, true);
}

void drawFitted (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, juce::Colour colour,
                 float height, Weight weight, juce::Justification just)
{
    if (text.isEmpty() || area.getWidth() < 2.0f)
        return;
    g.setColour (colour);
    g.setFont (uiFont (height, weight));
    g.drawFittedText (text, area.getSmallestIntegerContainer(), just, 1, 0.7f);
}

void drawLabel (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, juce::Colour colour,
                juce::Justification just, float height)
{
    if (text.isEmpty() || area.getWidth() < 2.0f)
        return;
    g.setColour (colour);
    g.setFont (uiFont (height, Weight::Medium, 0.09f));
    g.drawText (text.toUpperCase(), area, just, true);
}

void drawValue (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, juce::Colour colour,
                juce::Justification just, float height, Weight weight)
{
    if (text.isEmpty() || area.getWidth() < 2.0f)
        return;
    g.setColour (colour);
    g.setFont (monoFont (height, weight));
    g.drawFittedText (text, area.getSmallestIntegerContainer(), just, 1, 0.75f);
}

void drawHeading (juce::Graphics& g, const juce::String& number, const juce::String& title, juce::Rectangle<float> area, float titleHeight)
{
    float x = area.getX();
    if (number.isNotEmpty())
    {
        const auto f = monoFont (10.0f, Weight::Medium);
        g.setColour (col::slate);
        g.setFont (f);
        const float w = juce::GlyphArrangement::getStringWidth (f, number);
        g.drawText (number, juce::Rectangle<float> (x, area.getY(), w + 2.0f, area.getHeight()), juce::Justification::centredLeft, false);
        x += w + 10.0f;
    }
    g.setColour (col::ink);
    g.setFont (uiFont (titleHeight, Weight::SemiBold, 0.14f));
    g.drawText (title.toUpperCase(), juce::Rectangle<float> (x, area.getY(), area.getRight() - x, area.getHeight()), juce::Justification::centredLeft, true);
}

// ---------------------------------------------------------------------------------------------
namespace icon
{
    void chevron (juce::Graphics& g, juce::Rectangle<float> a, int direction, juce::Colour c, float thickness)
    {
        const auto r = a.withSizeKeepingCentre (juce::jmin (a.getWidth(), a.getHeight()), juce::jmin (a.getWidth(), a.getHeight()));
        const float cx = r.getCentreX(), cy = r.getCentreY(), s = r.getWidth() * 0.5f;
        juce::Path p;
        switch (direction)
        {
            case 0:  p.startNewSubPath (cx + s * 0.3f, cy - s * 0.6f); p.lineTo (cx - s * 0.3f, cy); p.lineTo (cx + s * 0.3f, cy + s * 0.6f); break;
            case 1:  p.startNewSubPath (cx - s * 0.3f, cy - s * 0.6f); p.lineTo (cx + s * 0.3f, cy); p.lineTo (cx - s * 0.3f, cy + s * 0.6f); break;
            case 2:  p.startNewSubPath (cx - s * 0.6f, cy + s * 0.3f); p.lineTo (cx, cy - s * 0.3f); p.lineTo (cx + s * 0.6f, cy + s * 0.3f); break;
            default: p.startNewSubPath (cx - s * 0.6f, cy - s * 0.3f); p.lineTo (cx, cy + s * 0.3f); p.lineTo (cx + s * 0.6f, cy - s * 0.3f); break;
        }
        g.setColour (c);
        g.fillPath (strokeOf (p, thickness));
    }

    void power (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
    {
        const float s = juce::jmin (a.getWidth(), a.getHeight());
        const float cx = a.getCentreX(), cy = a.getCentreY(), r = s * 0.36f;
        juce::Path p;
        p.addCentredArc (cx, cy + s * 0.04f, r, r, 0.0f, 0.62f, juce::MathConstants<float>::twoPi - 0.62f, true);
        p.startNewSubPath (cx, cy - s * 0.42f);
        p.lineTo (cx, cy - s * 0.02f);
        g.setColour (c);
        g.fillPath (strokeOf (p, juce::jmax (1.4f, s * 0.11f)));
    }

    void grip (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
    {
        g.setColour (c);
        const float d = 2.0f, sx = 5.0f, sy = 5.0f;
        const float x0 = a.getCentreX() - sx * 0.5f - d * 0.5f, y0 = a.getCentreY() - sy - d * 0.5f;
        for (int row = 0; row < 3; ++row)
            for (int column = 0; column < 2; ++column)
                g.fillEllipse (x0 + (float) column * sx, y0 + (float) row * sy, d, d);
    }

    void cross (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c, float thickness)
    {
        const float s = juce::jmin (a.getWidth(), a.getHeight()) * 0.28f;
        const float cx = a.getCentreX(), cy = a.getCentreY();
        juce::Path p;
        p.startNewSubPath (cx - s, cy - s); p.lineTo (cx + s, cy + s);
        p.startNewSubPath (cx + s, cy - s); p.lineTo (cx - s, cy + s);
        g.setColour (c);
        g.fillPath (strokeOf (p, thickness));
    }

    void plus (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c, float thickness)
    {
        const float s = juce::jmin (a.getWidth(), a.getHeight()) * 0.32f;
        const float cx = a.getCentreX(), cy = a.getCentreY();
        juce::Path p;
        p.startNewSubPath (cx - s, cy); p.lineTo (cx + s, cy);
        p.startNewSubPath (cx, cy - s); p.lineTo (cx, cy + s);
        g.setColour (c);
        g.fillPath (strokeOf (p, thickness));
    }

    // A hooked arrow: back along the top, round and down; mirrored for redo.
    void undo (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c, bool redo)
    {
        const float s = juce::jmin (a.getWidth(), a.getHeight() * 16.0f / 14.0f);
        const auto r = a.withSizeKeepingCentre (s, s * 14.0f / 16.0f);
        const float u = s / 16.0f;
        const auto pt = [&] (float x, float y) { return juce::Point<float> (r.getX() + x * u, r.getY() + y * u); };

        juce::Path p;
        p.startNewSubPath (pt (5.0f, 2.0f)); p.lineTo (pt (1.0f, 6.0f)); p.lineTo (pt (5.0f, 10.0f));
        p.startNewSubPath (pt (1.0f, 6.0f)); p.lineTo (pt (10.0f, 6.0f));
        p.addCentredArc (r.getX() + 10.0f * u, r.getY() + 9.5f * u, 3.5f * u, 3.5f * u, 0.0f, 0.0f, juce::MathConstants<float>::pi, false);
        p.lineTo (pt (7.0f, 13.0f));
        if (redo)
            p.applyTransform (juce::AffineTransform::scale (-1.0f, 1.0f, r.getCentreX(), r.getCentreY()));
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (juce::jmax (1.2f, 1.4f * u), juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
    }

    void dots (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
    {
        g.setColour (c);
        const float d = 3.0f;
        for (int i = -1; i <= 1; ++i)
            g.fillEllipse (a.getCentreX() + (float) i * 6.0f - d * 0.5f, a.getCentreY() - d * 0.5f, d, d);
    }

    // The mark: a train of three cnoidal crests, cn^2 (u | m) near the solitary limit: sharp crests, flat troughs.
    void logo (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c, float thickness)
    {
        constexpr double m = 0.995;
        const double k = ellipticK (m);
        const int steps = juce::jmax (90, juce::roundToInt (a.getWidth() * 3.0f));
        const float pad = thickness;
        juce::Path p;
        for (int i = 0; i <= steps; ++i)
        {
            const double t = (double) i / (double) steps;
            const double cn = jacobiCn (2.0 * k * 3.0 * t + k, m);         // starts in a trough
            const float px = a.getX() + (float) t * a.getWidth();
            const float py = a.getBottom() - pad - (float) (cn * cn) * (a.getHeight() - 2.0f * pad);
            if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
        }
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

// ---------------------------------------------------------------------------------------------
juce::Component* uiRoot (juce::Component* c)
{
    for (auto* p = c; p != nullptr; p = p->getParentComponent())
        if (p->getComponentID() == "cnoidalRoot")
            return p;
    return c != nullptr ? c->getTopLevelComponent() : nullptr;
}

juce::PopupMenu::Options menuOptions (juce::Component* target)
{
    auto options = juce::PopupMenu::Options().withTargetComponent (target).withMaximumNumColumns (3);
    if (auto* root = uiRoot (target))
        options = options.withParentComponent (root);
    return options;
}

// =============================================================================================
CnoidalLookAndFeel::CnoidalLookAndFeel()
    : fonts (std::make_unique<Fonts>())
{
    setDefaultSansSerifTypeface (fonts->faces->sans[0]);
    applyColours();
}

void CnoidalLookAndFeel::applyColours()
{
    setColour (juce::PopupMenu::backgroundColourId, col::menu);
    setColour (juce::PopupMenu::textColourId, col::ink);
    setColour (juce::PopupMenu::headerTextColourId, col::slate);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::ink);
    setColour (juce::PopupMenu::highlightedTextColourId, col::paper);

    setColour (juce::TextEditor::backgroundColourId, col::menu);
    setColour (juce::TextEditor::textColourId, col::ink);
    setColour (juce::TextEditor::highlightColourId, col::buoy.withAlpha (0.25f));
    setColour (juce::TextEditor::highlightedTextColourId, col::ink);
    setColour (juce::TextEditor::outlineColourId, col::rule (0.4f));
    setColour (juce::TextEditor::focusedOutlineColourId, col::ink);
    setColour (juce::CaretComponent::caretColourId, col::buoy);

    setColour (juce::ScrollBar::thumbColourId, col::rule (0.3f));
    setColour (juce::ScrollBar::trackColourId, juce::Colours::transparentBlack);
    setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, col::ink);
    setColour (juce::TooltipWindow::backgroundColourId, col::ink);
    setColour (juce::TooltipWindow::textColourId, col::paper);
    setColour (juce::TooltipWindow::outlineColourId, col::ink);

    // the on-screen keyboard (KeyboardStrip draws its own keys; these are for anything else)
    setColour (juce::MidiKeyboardComponent::whiteNoteColourId, col::paper);
    setColour (juce::MidiKeyboardComponent::blackNoteColourId, col::ink);
    setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, col::rule (0.33f));
    setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, col::buoy.withAlpha (0.22f));
    setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, col::buoy);
    setColour (juce::MidiKeyboardComponent::textLabelColourId, col::slate);
    setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
    setColour (juce::MidiKeyboardComponent::upDownButtonBackgroundColourId, col::paper);
    setColour (juce::MidiKeyboardComponent::upDownButtonArrowColourId, col::slate);
}

CnoidalLookAndFeel::~CnoidalLookAndFeel() = default;

juce::Typeface::Ptr CnoidalLookAndFeel::getTypefaceForFont (const juce::Font& f)
{
    if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName())
        return fonts->faces->sans[f.isBold() ? 2 : 0];
    return juce::LookAndFeel_V4::getTypefaceForFont (f);
}

juce::Font CnoidalLookAndFeel::getPopupMenuFont()
{
    return uiFont (13.0f);
}

void CnoidalLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (col::menu);
    g.setColour (col::ink);
    g.drawRect (0, 0, width, height, 1);
}

void CnoidalLookAndFeel::getIdealPopupMenuItemSize (const juce::String& text, bool isSeparator, int, int& idealWidth, int& idealHeight)
{
    if (isSeparator)
    {
        idealWidth = 50;
        idealHeight = 9;
        return;
    }
    idealHeight = 22;
    idealWidth = juce::roundToInt (juce::GlyphArrangement::getStringWidth (getPopupMenuFont(), text)) + 52;
}

void CnoidalLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                                            bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                                            const juce::String& shortcutKeyText, const juce::Drawable*, const juce::Colour* textColour)
{
    if (isSeparator)
    {
        g.setColour (col::controlHi.withAlpha (0.6f));
        g.fillRect (area.reduced (8, 0).withSizeKeepingCentre (area.getWidth() - 16, 1));
        return;
    }

    const auto r = area.toFloat().reduced (1.0f, 0.0f);
    const bool lit = isHighlighted && isActive;
    if (lit)
    {
        g.setColour (col::ink);
        g.fillRect (r);
    }

    if (isTicked)
    {
        g.setColour (col::buoy);
        g.fillRect (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ r.getX() + 10.0f, r.getCentreY() }));
    }

    const juce::Colour c = lit ? col::paper : (textColour != nullptr ? *textColour : (isActive ? col::ink : col::textFaint));
    drawText (g, text, r.withTrimmedLeft (21.0f).withTrimmedRight (18.0f), c, 13.5f, Weight::Regular, juce::Justification::centredLeft);

    if (shortcutKeyText.isNotEmpty())
        drawValue (g, shortcutKeyText, r.withTrimmedRight (8.0f), lit ? col::paper : col::slate, juce::Justification::centredRight, 11.0f);

    if (hasSubMenu)
        icon::chevron (g, juce::Rectangle<float> (r.getRight() - 16.0f, r.getCentreY() - 5.0f, 10.0f, 10.0f), 1, lit ? col::paper : col::slate, 1.3f);
}

void CnoidalLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& sectionName)
{
    ::cnoidal::drawLabel (g, sectionName, area.toFloat().withTrimmedLeft (12.0f), col::slate);
}

juce::Rectangle<int> CnoidalLookAndFeel::getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos, juce::Rectangle<int> parentArea)
{
    const int w = juce::roundToInt (juce::GlyphArrangement::getStringWidth (uiFont (12.5f), tipText)) + 20;
    const int h = 24;
    return juce::Rectangle<int> (screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 16,
                                 screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 8) : screenPos.y + 18, w, h)
               .constrainedWithin (parentArea);
}

void CnoidalLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height)
{
    g.fillAll (col::ink);
    drawText (g, text, juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height), col::paper, 12.5f);
}

void CnoidalLookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int width, int height, bool isVertical,
                                        int thumbStart, int thumbSize, bool isMouseOver, bool isMouseDown)
{
    if (thumbSize <= 0)
        return;
    const auto r = isVertical ? juce::Rectangle<float> ((float) x + 3.0f, (float) thumbStart, (float) width - 6.0f, (float) thumbSize)
                              : juce::Rectangle<float> ((float) thumbStart, (float) y + 3.0f, (float) thumbSize, (float) height - 6.0f);
    g.setColour (isMouseDown ? col::ink : (isMouseOver ? col::rule (0.5f) : col::rule (0.3f)));
    g.fillRect (isVertical ? r.withSizeKeepingCentre (2.0f, r.getHeight()) : r.withSizeKeepingCentre (r.getWidth(), 2.0f));
}

void CnoidalLookAndFeel::drawCornerResizer (juce::Graphics& g, int width, int height, bool isMouseOver, bool isMouseDragging)
{
    // three dots along the diagonal
    g.setColour (isMouseOver || isMouseDragging ? col::textDim : col::textFaint.withAlpha (0.7f));
    const float w = (float) width, h = (float) height;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j <= i; ++j)
            g.fillEllipse (w - 4.5f - (float) j * 4.0f, h - 4.5f - (float) (i - j) * 4.0f, 1.8f, 1.8f);
}

void CnoidalLookAndFeel::fillTextEditorBackground (juce::Graphics& g, int width, int height, juce::TextEditor& e)
{
    g.setColour (e.findColour (juce::TextEditor::backgroundColourId));
    g.fillRect (0, 0, width, height);
}

void CnoidalLookAndFeel::drawTextEditorOutline (juce::Graphics& g, int width, int height, juce::TextEditor& e)
{
    const bool focused = e.hasKeyboardFocus (true) && ! e.isReadOnly();
    g.setColour (e.findColour (focused ? juce::TextEditor::focusedOutlineColourId : juce::TextEditor::outlineColourId));
    g.drawRect (0, 0, width, height, 1);
}

} // namespace cnoidal
