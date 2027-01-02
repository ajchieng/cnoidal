// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - the ASK page: text to sound.
//
// Type a description and a language model running on this computer writes the sound into the
// synth; type again to change it. A new sound begins as the factory sound that best matches the
// words, which plays at once while the model works on it; the next three matches wait under the
// conversation (3 MORE), each a click away. 01 Conversation, 02 Changes (what the last reply changed),
// 03 Sound (what is loaded, and how the last reply measured), 04 Model (the program that holds
// the model: its state, START and STOP).
//
// The page only shows what the processor's assist::Session has to show. The conversation itself
// lives there, so it goes on while the window is closed.
#pragma once

#include "Plugin/PluginProcessor.h"

#if CNOIDAL_ASSIST

#include "Assist/Session.h"
#include "Widgets.h"

#include <array>

namespace cnoidal
{

class AskPage : public juce::Component, private UiContext::Listener
{
public:
    explicit AskPage (UiContext&);
    ~AskPage() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

    // the columns: 01 Conversation, 02 Changes, then 03 Sound over 04 Model
    static constexpr int kTalkX = 24, kTalkW = 572, kChangesX = 644, kChangesW = 292, kSoundX = 984, kSoundW = 272;
    static constexpr int kModelTop = 424;       // where 04 Model begins

private:
    class Conversation;
    class ChangeList;

    void patchChanged() override;
    void tick() override;
    void layOut();                              // the conversation's height, and the 3 MORE row under it when there is one
    void refresh();                             // take a new copy of what the session has to show
    void send();
    void updateButtons();
    void paintSound (juce::Graphics&);
    void paintModel (juce::Graphics&);

    UiContext& ctx;
    assist::Session& session;
    assist::Session::View view;
    int seen = -1, ticks = 0, repliesSeen = 0, historySeen = -1;
    size_t logSeen = 0;                         // entries in the conversation when it was last laid out
    bool watching = false;

    std::unique_ptr<Conversation> conversation;
    std::unique_ptr<ChangeList> changeList;
    juce::Viewport talkView, changesView;
    juce::TextEditor input;
    Segmented mode { { "New", "Change" } };
    FlatButton sendButton { "SEND" }, cancelButton { "CANCEL" }, undoButton { "UNDO" }, saveButton { "SAVE AS..." };
    FlatButton startButton { "START" }, stopButton { "STOP" }, useButton { "USE IT" };
    FlatButton loadHeldButton { "LOAD IT" }, keepMineButton { "KEEP MINE" };       // for a sound that arrived after the synth's own had changed

    // 3 MORE: the new sound's other candidates, the best match first
    static constexpr int kMore = assist::SoundDesigner::kCandidates - 1;
    std::array<FlatButton, kMore> moreButtons;
    juce::StringArray moreNames;                // what each shows, the first ones used
    bool moreShown = false;

    std::vector<float> wave;
    juce::String waveFor;
};

} // namespace cnoidal

#endif // CNOIDAL_ASSIST
