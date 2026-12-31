// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - colours, fonts, icons and the look of the standard JUCE widgets.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "Engine/Modulation.h"

namespace cnoidal
{

// The editor is laid out at this size and scaled as a whole.
constexpr int kEditorWidth = 1280, kEditorHeight = 832;

// The Tide chart palette: paper, ink, slate and one buoy orange. applyPalette() switches all of
// these between the light chart and the Night chart; widgets read them when they paint.
namespace col
{
    inline juce::Colour paper     { 0xfff1ece1 };
    inline juce::Colour ink       { 0xff18283a };
    inline juce::Colour slate     { 0xff5a6573 };
    inline juce::Colour buoy      { 0xffd9481c };     // the one signal colour: modulation, the value cap, what is on
    inline juce::Colour buoyText  { 0xffa8370f };     // orange that is dark enough for small text

    // Older names, kept so every part of the editor follows the palette.
    inline juce::Colour bg        { 0xfff1ece1 };
    inline juce::Colour panel     { 0xfff1ece1 };
    inline juce::Colour panelEdge { 0xffc6c6c3 };
    inline juce::Colour display   { 0xffebe6dc };     // inside scopes, curves and editors
    inline juce::Colour control   { 0xffd2d0cb };     // tracks and boxes
    inline juce::Colour controlHi { 0xffb0b2b2 };
    inline juce::Colour cap       { 0xfff1ece1 };
    inline juce::Colour grid      { 0xffdedad2 };
    inline juce::Colour text      { 0xff18283a };
    inline juce::Colour textDim   { 0xff5a6573 };
    inline juce::Colour textFaint { 0xff8d939a };
    inline juce::Colour accent    { 0xffd9481c };
    inline juce::Colour warn      { 0xffa8370f };
    inline juce::Colour good      { 0xff18283a };
    inline juce::Colour learn     { 0xffa8370f };     // a control that is waiting for a MIDI controller
    inline juce::Colour menu      { 0xfff7f4ec };

    // ink laid over paper at a given strength, as a solid colour (for hairlines and rules)
    inline juce::Colour rule (float strength)    { return paper.interpolatedWith (ink, strength); }
}

void applyPalette (bool night);         // the open editors then repaint in it (CnoidalEditor::setNightChart)
bool isNightPalette() noexcept;

// A text box's own colours in the current palette, with what is already typed in it and the hint
// it shows when empty: for when the box is made, and again from lookAndFeelChanged() when the
// palette changes (a colour set on the box itself does not follow the palette by itself).
void colourTextBox (juce::TextEditor& box, juce::Colour outline, juce::Colour focusedOutline);

enum class Weight { Regular, Medium, SemiBold, Bold };

juce::Font uiFont (float height, Weight weight = Weight::Regular, float tracking = 0.0f);      // IBM Plex Sans Condensed
juce::Font monoFont (float height, Weight weight = Weight::Medium, float tracking = 0.0f);     // IBM Plex Mono (Bold is SemiBold)

// The width of text that does not change (a label, a modulation code) in one of those fonts.
float fixedTextWidth (bool mono, float height, Weight, float tracking, const juce::String& text);

// For the tests: how many fonts have been made, and how many fixed texts measured, so far.
int fontsMade() noexcept;
int fixedTextsMeasured() noexcept;

juce::Colour modColour (int modSource);             // the colour that identifies a modulation source
juce::String modShortName (int modSource);          // "ENV 1", "LFO 2", "VELOCITY" ...
juce::String modCode (int modSource);               // the chart code: "E1", "L2", "M3", "Vel", "Key", "Whl" ...

// Text helper: one line, fitted to the box.
void drawText (juce::Graphics&, const juce::String& text, juce::Rectangle<float> area, juce::Colour colour,
               float height, Weight weight = Weight::Regular, juce::Justification just = juce::Justification::centred,
               float tracking = 0.0f);

// The same, but squeezed horizontally rather than cut short when it does not fit (for values).
void drawFitted (juce::Graphics&, const juce::String& text, juce::Rectangle<float> area, juce::Colour colour,
                 float height, Weight weight = Weight::Regular, juce::Justification just = juce::Justification::centred);

// The chart's text styles.
// A label: small capitals in the condensed face, letter-spaced (CUTOFF, POSITION).
void drawLabel (juce::Graphics&, const juce::String& text, juce::Rectangle<float> area, juce::Colour colour,
                juce::Justification just = juce::Justification::centredLeft, float height = 10.0f);
// A value in the mono face, squeezed rather than cut short when it does not fit (820 Hz, -4.1 dB).
void drawValue (juce::Graphics&, const juce::String& text, juce::Rectangle<float> area, juce::Colour colour,
                juce::Justification just = juce::Justification::centredRight, float height = 11.0f, Weight weight = Weight::Medium);
// A section heading: "01" in mono slate, then the title in letter-spaced capitals.
void drawHeading (juce::Graphics&, const juce::String& number, const juce::String& title, juce::Rectangle<float> area,
                  float titleHeight = 11.0f);

// Small icons, drawn to fill `area`.
namespace icon
{
    void chevron (juce::Graphics&, juce::Rectangle<float> area, int direction, juce::Colour, float thickness = 1.5f);  // 0 left, 1 right, 2 up, 3 down
    void power (juce::Graphics&, juce::Rectangle<float> area, juce::Colour);
    void grip (juce::Graphics&, juce::Rectangle<float> area, juce::Colour);
    void cross (juce::Graphics&, juce::Rectangle<float> area, juce::Colour, float thickness = 1.5f);
    void dots (juce::Graphics&, juce::Rectangle<float> area, juce::Colour);
    void plus (juce::Graphics&, juce::Rectangle<float> area, juce::Colour, float thickness = 1.5f);
    void undo (juce::Graphics&, juce::Rectangle<float> area, juce::Colour, bool redo = false);
    void logo (juce::Graphics&, juce::Rectangle<float> area, juce::Colour, float thickness = 1.6f);   // a train of three cnoidal crests
}

// Parent for pop-up menus and overlays: the editor's scaled content component.
juce::Component* uiRoot (juce::Component* anyChild);
juce::PopupMenu::Options menuOptions (juce::Component* target);

class CnoidalLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CnoidalLookAndFeel();
    ~CnoidalLookAndFeel() override;
    void paletteChanged()                { applyColours(); }

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;

    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                            bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                            const juce::String& shortcutKeyText, const juce::Drawable* icon, const juce::Colour* textColour) override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>& area, const juce::String& sectionName) override;
    void getIdealPopupMenuItemSize (const juce::String& text, bool isSeparator, int standardMenuItemHeight,
                                    int& idealWidth, int& idealHeight) override;
    int getPopupMenuBorderSize() override { return 5; }

    juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos, juce::Rectangle<int> parentArea) override;
    void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;

    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int width, int height, bool isScrollbarVertical,
                        int thumbStartPosition, int thumbSize, bool isMouseOver, bool isMouseDown) override;
    int getDefaultScrollbarWidth() override { return 10; }

    void drawCornerResizer (juce::Graphics&, int width, int height, bool isMouseOver, bool isMouseDragging) override;

    void fillTextEditorBackground (juce::Graphics&, int width, int height, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int width, int height, juce::TextEditor&) override;

private:
    struct Fonts;
    std::unique_ptr<Fonts> fonts;       // keeps the embedded typefaces loaded while an editor is open
    void applyColours();
};

} // namespace cnoidal
