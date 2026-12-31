// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - the plug-in window.
#pragma once

#include "AskPage.h"
#include "Header.h"
#include "Pages.h"
#include "WavetableEditor.h"

namespace cnoidal
{

class CnoidalEditor : public juce::AudioProcessorEditor
{
public:
    explicit CnoidalEditor (CnoidalProcessor&);
    ~CnoidalEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // For the tools: show a page (0 voice, 1 effects, 2 routing, 3 ask where it is built in) or one of the overlays.
    void showTab (int index);
    void showBrowser (bool open);
    void showSaveDialog (bool open, const juce::String& category = {});
    void showWavetableEditor (int osc, bool startBlank);

    // Switches every open Cnoidal window to the night chart (or back), and remembers the choice.
    static void setNightChart (bool night);

private:
    class Content;
    void paletteChanged();                  // repaint everything in the palette that is current (nothing is rebuilt)

    CnoidalProcessor& proc;
    CnoidalLookAndFeel look;
    std::unique_ptr<Content> content;
    std::unique_ptr<juce::TooltipWindow> tooltips;
    bool built = false;                     // the constructor has finished: resized() may record the size
};

} // namespace cnoidal
