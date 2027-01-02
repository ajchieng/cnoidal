// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "AskPage.h"

#if CNOIDAL_ASSIST

#include "Header.h"

namespace cnoidal
{

namespace
{
    using assist::Change;
    using assist::ModelServer;
    using Entry = assist::Session::Entry;

    const juce::String kDot = juce::String::fromUTF8 (" \xc2\xb7 ");
    const juce::String kArrow = juce::String::fromUTF8 (" \xe2\x86\x92 ");

    juce::String tildePath (const juce::String& path)
    {
        const juce::String home = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName();
        return path.startsWith (home) ? "~" + path.substring (home.length()) : path;
    }

    juce::String seconds (double s)
    {
        return juce::String (juce::roundToInt (s)) + " s";
    }

    // What the session is doing with a request, in words.
    juce::String stageText (const juce::String& stage)
    {
        if (stage == "wait")        return "Waiting for the model to load";
        if (stage == "reference")   return "The model is reading Cnoidal's reference";
        if (stage == "wake")        return "Waking the model";
        if (stage == "listen")      return "Playing and measuring the sound";
        if (stage == "start")       return "Choosing a starting point";
        if (stage == "write")       return "Writing the sound";
        if (stage == "repair")      return "Repairing the sound";
        return "Getting ready";
    }

    juce::String paramName (int id)
    {
        return juce::isPositiveAndBelow (id, cno::kNumParams) ? toJuce (cno::paramInfo (id).name) : juce::String();
    }

    juce::String oscLetter (int index)
    {
        return juce::String::charToString ((juce::juce_wchar) ('A' + index));
    }

    // One change as the two halves of a row: what, and from what to what.
    void describe (const Change& c, juce::String& what, juce::String& value)
    {
        const auto fromTo = [&c] { return c.before.isNotEmpty() ? c.before + kArrow + c.after : c.after; };
        switch (c.kind)
        {
            case Change::Kind::Setting:      what = paramName (c.param);                              value = fromTo(); break;
            case Change::Kind::Wavetable:    what = "Osc " + oscLetter (c.index) + " Wavetable";     value = c.after; break;
            case Change::Kind::Sample:       what = "Osc " + oscLetter (c.index) + " Sample";        value = c.after; break;
            case Change::Kind::LfoShape:     what = "LFO " + juce::String (c.index + 1) + " Shape";  value = fromTo(); break;
            case Change::Kind::MacroName:    what = "Macro " + juce::String (c.index + 1) + " Name"; value = c.after; break;
            case Change::Kind::RouteRemoved: what = modCode (c.source) + kArrow + paramName (c.param); value = "removed"; break;
            case Change::Kind::Route:
                what = modCode (c.source) + kArrow + paramName (c.param);
                value = fromTo() + (c.bipolar ? juce::String::fromUTF8 (" \xc2\xb1") : juce::String())
                      + (c.via != cno::ModSrc::None ? " via " + modCode (c.via) : juce::String());
                break;
        }
    }

    void colourBox (juce::TextEditor& box)
    {
        colourTextBox (box, col::ink, col::buoy);
        box.setColour (juce::TextEditor::highlightColourId, col::ink.withAlpha (0.14f));
        box.setColour (juce::CaretComponent::caretColourId, col::ink);
    }

    void styleBox (juce::TextEditor& box)
    {
        box.setFont (uiFont (14.0f));
        box.setIndents (10, 8);
        colourBox (box);
    }
}

// =============================================================================================
// 01: the conversation, oldest at the top. Laid out for the width it is given; as tall as it needs.
class AskPage::Conversation : public juce::Component
{
public:
    Conversation()
    {
        setComponentID ("askConversation");
    }

    // Lays the entries out again. Returns the height they need.
    int setContent (const assist::Session::View& shown, int width)
    {
        blocks.clear();
        busy = shown.busy;
        stage = shown.stage;
        playing = shown.playing;
        busySince = shown.busySince;
        float y = 6.0f;
        const float w = (float) width;
        const float indent = 18.0f;

        const auto addBlock = [&] (const juce::AttributedString& text, float x, float gapBefore)
        {
            Block b;
            b.layout.createLayout (text, w - x - 6.0f);
            y += gapBefore;
            b.at = { x, y };
            y += b.layout.getHeight();
            blocks.push_back (std::move (b));
        };

        if (shown.log.empty() && ! shown.busy)
        {
            juce::AttributedString intro;
            intro.setWordWrap (juce::AttributedString::WordWrap::byWord);
            intro.setLineSpacing (3.0f);
            intro.append ("Describe a sound. An AI language model running on this computer writes it into the synth: play it on the keys below, "
                          "then ask for changes. The sounds are yours to keep and use.",
                          uiFont (15.0f), col::ink);
            addBlock (intro, 0.0f, 6.0f);

            juce::AttributedString examples;
            examples.setWordWrap (juce::AttributedString::WordWrap::byWord);
            examples.setLineSpacing (5.0f);
            for (const char* line : { "warm pad that opens slowly\n", "plucky bass, short and dry\n", "brighter\n", "less reverb, longer tail" })
            {
                examples.append ("> ", monoFont (12.0f), col::slate);
                examples.append (line, uiFont (14.0f, Weight::Medium), col::slate);
            }
            addBlock (examples, 0.0f, 18.0f);
        }

        for (const auto& e : shown.log)
        {
            juce::AttributedString text;
            text.setWordWrap (juce::AttributedString::WordWrap::byWord);
            text.setLineSpacing (2.0f);

            switch (e.kind)
            {
                case Entry::Kind::request:
                    text.append ("> ", monoFont (12.0f), col::slate);
                    text.append (e.text, uiFont (15.0f, Weight::SemiBold), col::ink);
                    if (e.startedFrom.isNotEmpty())             // one of 3 MORE
                        text.append (kDot + "from " + e.startedFrom, uiFont (14.0f, Weight::Medium), col::slate);
                    addBlock (text, 0.0f, blocks.empty() ? 2.0f : 16.0f);
                    break;

                case Entry::Kind::reply:
                {
                    if (e.startedFrom.isNotEmpty())
                        text.append ("Began from " + e.startedFrom + ". ", uiFont (14.0f, Weight::Medium), col::ink);
                    text.append (e.text.isNotEmpty() ? e.text : juce::String ("Done."), uiFont (14.0f), col::ink);
                    addBlock (text, indent, 5.0f);

                    juce::AttributedString meta;
                    juce::String line = e.soundName + kDot + juce::String (e.changes) + (e.changes == 1 ? " change" : " changes") + kDot + seconds (e.seconds);
                    if (e.repairs > 0)
                        line << kDot << (e.repairs == 1 ? "repaired once" : "repaired " + juce::String (e.repairs) + " times");
                    meta.append (line, monoFont (10.0f), col::slate);
                    addBlock (meta, indent, 4.0f);

                    for (const auto& problem : e.problems)
                    {
                        juce::AttributedString p;
                        p.setWordWrap (juce::AttributedString::WordWrap::byWord);
                        p.append ("Still wrong: " + problem, uiFont (13.0f, Weight::Medium), col::buoyText);
                        addBlock (p, indent, 3.0f);
                    }
                    for (const auto& miss : e.missed)
                    {
                        juce::AttributedString p;
                        p.setWordWrap (juce::AttributedString::WordWrap::byWord);
                        p.append ("Off its aim: it " + miss, uiFont (13.0f, Weight::Medium), col::buoyText);
                        addBlock (p, indent, 3.0f);
                    }
                    break;
                }

                case Entry::Kind::error:
                    text.append (e.text, uiFont (14.0f, Weight::Medium), col::buoyText);
                    addBlock (text, indent, 5.0f);
                    break;

                case Entry::Kind::note:
                    text.append (e.text, uiFont (14.0f), col::slate);
                    addBlock (text, indent, 5.0f);
                    break;
            }
        }

        if (busy)
        {
            y += 8.0f;
            statusY = y;
            y += 20.0f;
        }
        return juce::roundToInt (y + 10.0f);
    }

    void paint (juce::Graphics& g) override
    {
        for (const auto& b : blocks)
            b.layout.draw (g, juce::Rectangle<float> (b.at.x, b.at.y, (float) getWidth() - b.at.x, b.layout.getHeight()));

        if (busy)
        {
            // what is happening now, and for how long
            const double waited = (juce::Time::getMillisecondCounterHiRes() - busySince) / 1000.0;
            const bool blink = (juce::Time::getMillisecondCounter() / 500) % 2 == 0;
            g.setColour (col::buoy.withAlpha (blink ? 1.0f : 0.35f));
            g.fillRect (2.0f, statusY + 7.0f, 6.0f, 6.0f);
            // (a new sound's starting sound is in the synth meanwhile, to be played)
            const juce::String meanwhile = playing.isNotEmpty() ? kDot + "playing " + playing : juce::String();
            drawValue (g, stageText (stage) + kDot + seconds (waited) + meanwhile, juce::Rectangle<float> (18.0f, statusY, (float) getWidth() - 24.0f, 20.0f),
                       col::ink, juce::Justification::centredLeft, 11.0f);
        }
    }

    float statusLine() const noexcept   { return statusY; }
    bool isBusy() const noexcept        { return busy; }

private:
    struct Block { juce::TextLayout layout; juce::Point<float> at; };
    std::vector<Block> blocks;
    bool busy = false;
    juce::String stage, playing;
    double busySince = 0.0;
    float statusY = 0.0f;
};

// =============================================================================================
// 02: what the last reply changed, one row each.
class AskPage::ChangeList : public juce::Component
{
public:
    static constexpr int kRowHeight = 23;

    int setContent (const std::vector<Change>& changes)
    {
        rows.clear();
        for (const auto& c : changes)
        {
            Row r;
            describe (c, r.what, r.value);
            r.route = c.kind == Change::Kind::Route || c.kind == Change::Kind::RouteRemoved;
            rows.push_back (std::move (r));
        }
        return (int) rows.size() * kRowHeight;
    }

    void paint (juce::Graphics& g) override
    {
        const float w = (float) getWidth();
        for (size_t i = 0; i < rows.size(); ++i)
        {
            const juce::Rectangle<float> r (0.0f, (float) ((int) i * kRowHeight), w, (float) kRowHeight);
            g.setColour (col::rule (0.2f));
            g.fillRect (r.getX(), r.getBottom() - 1.0f, r.getWidth(), 1.0f);

            // the name takes what it needs, up to a little over half; the value is squeezed into the rest
            const auto labelFont = uiFont (10.0f, Weight::Medium, 0.09f);
            const float labelWidth = juce::jmin (w * 0.58f, juce::GlyphArrangement::getStringWidth (labelFont, rows[i].what.toUpperCase()) + 4.0f);
            drawLabel (g, rows[i].what, r.withWidth (labelWidth), rows[i].route ? col::buoyText : col::slate);
            drawValue (g, rows[i].value, r.withTrimmedLeft (labelWidth + 8.0f).withTrimmedRight (2.0f), col::ink, juce::Justification::centredRight, 11.0f);
        }
    }

private:
    struct Row { juce::String what, value; bool route = false; };
    std::vector<Row> rows;
};

// =============================================================================================
AskPage::AskPage (UiContext& c)
    : ctx (c), session (c.proc.assistSession())
{
    setComponentID ("askPage");

    conversation = std::make_unique<Conversation>();
    changeList = std::make_unique<ChangeList>();
    for (auto* v : { &talkView, &changesView })
    {
        v->setScrollBarsShown (true, false);
        v->setScrollBarThickness (10);
        addAndMakeVisible (*v);
    }
    talkView.setViewedComponent (conversation.get(), false);
    changesView.setViewedComponent (changeList.get(), false);

    styleBox (input);
    input.setComponentID ("askInput");
    input.setTitle ("Your request");                    // (for a screen reader; "Request" is the NEW / CHANGE switch)
    input.setInputRestrictions (400);
    input.setSelectAllWhenFocused (false);
    input.onReturnKey = [this] { send(); };
    input.onEscapeKey = [this] { input.giveAwayKeyboardFocus(); };
    input.onTextChange = [this] { updateButtons(); };
    addAndMakeVisible (input);

    mode.setComponentID ("askMode");
    mode.setTitle ("Request");
    mode.onSelect = [this] (int) { updateButtons(); repaint(); };
    addAndMakeVisible (mode);

    sendButton.primary = true;
    sendButton.setTooltip ("Send (Return)");
    sendButton.onClick = [this] { send(); };
    cancelButton.setTooltip ("Give up on this request; the sound in the synth stays as it is");
    cancelButton.onClick = [this] { session.cancel(); };
    undoButton.setTooltip ("Take back the last change to the sound");
    undoButton.onClick = [this] { ctx.undo(); };
    saveButton.setTooltip ("Save this sound to your presets");
    saveButton.onClick = [this]
    {
        if (ctx.openSaveDialog)
            ctx.openSaveDialog ("AI");
    };
    startButton.primary = true;
    startButton.setTooltip ("Load the model into memory");
    startButton.onClick = [this] { session.startModel(); };
    stopButton.setTooltip ("Stop the model and free its memory");
    stopButton.onClick = [this] { session.stopModel (view.stopNeedsConfirm); };
    useButton.setTooltip ("Send your requests to this server, though Cnoidal did not start it");
    useButton.onClick = [this] { session.useStranger(); };
    loadHeldButton.primary = true;
    loadHeldButton.setComponentID ("askLoadHeld");
    loadHeldButton.setTooltip ("Put the new sound in the synth, in place of the one there now");
    loadHeldButton.onClick = [this] { session.loadHeld(); refresh(); };
    keepMineButton.setComponentID ("askKeepMine");
    keepMineButton.setTooltip ("Leave the synth as it is and drop the new sound");
    keepMineButton.onClick = [this] { session.keepMine(); refresh(); };

    for (int i = 0; i < kMore; ++i)
    {
        auto& b = moreButtons[(size_t) i];
        b.setComponentID ("askMore" + juce::String (i + 1));
        b.onClick = [this, i]
        {
            if (i < moreNames.size() && session.tryCandidate (moreNames[i]))
                refresh();
        };
    }

    for (auto* b : { &sendButton, &cancelButton, &undoButton, &saveButton, &startButton, &stopButton, &useButton, &loadHeldButton, &keepMineButton })
    {
        b->textHeight = 10.0f;
        b->weight = Weight::SemiBold;
        addChildComponent (*b);
    }
    for (auto& b : moreButtons)
    {
        b.textHeight = 10.0f;
        b.weight = Weight::Medium;
        addChildComponent (b);
    }
    undoButton.setVisible (true);
    saveButton.setVisible (true);

    ctx.addListener (this);
    refresh();
    for (const auto& e : view.log)
        if (e.kind == Entry::Kind::reply) ++repliesSeen;
    mode.setSelected (repliesSeen > 0 ? 1 : 0);
    updateButtons();
}

AskPage::~AskPage()
{
    if (watching)
        session.watchModel (false);
    ctx.removeListener (this);
}

void AskPage::visibilityChanged()
{
    const bool showing = isVisible();
    if (showing != watching)
    {
        watching = showing;
        session.watchModel (showing);
    }
    if (showing)
        refresh();
}

void AskPage::lookAndFeelChanged()
{
    colourBox (input);
    updateButtons();                                    // (the hint in the box is set there)
    refresh();                                          // the conversation's text is laid out in the chart's colours
}

void AskPage::layOut()
{
    // 3 MORE sits between the conversation and the box, under the reply it belongs to
    const int h = getHeight(), rowY = h - 88 - 8 - 26, labelW = 64;
    if (h <= 0)
        return;                                 // (not laid out yet: resized() comes)
    talkView.setBounds (kTalkX, 36, kTalkW, (moreShown ? rowY - 10 : h - 100) - 36);
    const int buttonW = (kTalkW - labelW - 8 * (kMore - 1)) / kMore;
    for (int i = 0; i < kMore; ++i)
        moreButtons[(size_t) i].setBounds (kTalkX + labelW + i * (buttonW + 8), rowY, buttonW, 26);
}

void AskPage::resized()
{
    const int h = getHeight(), by = h - 40;
    layOut();
    input.setBounds (kTalkX, h - 88, kTalkW, 36);
    mode.setBounds (kTalkX, by, 132, 26);
    sendButton.setBounds (kTalkX + kTalkW - 84, by, 84, 26);
    cancelButton.setBounds (sendButton.getBounds());
    keepMineButton.setBounds (sendButton.getX() - 8 - 92, by, 92, 26);
    loadHeldButton.setBounds (keepMineButton.getX() - 8 - 76, by, 76, 26);

    changesView.setBounds (kChangesX, 36, kChangesW, by - 36 - 14);
    undoButton.setBounds (kChangesX, by, 64, 26);
    saveButton.setBounds (kChangesX + 72, by, 88, 26);

    startButton.setBounds (kSoundX, by, 76, 26);
    stopButton.setBounds (kSoundX, by, 76, 26);
    useButton.setBounds (kSoundX + 84, by, 76, 26);
    refresh();
}

void AskPage::patchChanged()
{
    if (isVisible())
    {
        updateButtons();
        repaint();
    }
}

void AskPage::tick()
{
    if (session.version() != seen)
        refresh();

    // the seconds that are counting
    if (isVisible() && (++ticks % 8) == 0)
    {
        if (view.busy)
            conversation->repaint();
        if (view.modelBusy || view.modelReading || view.model.state == ModelServer::State::loading)
            repaint (kSoundX, kModelTop, kSoundW, getHeight() - kModelTop);
        if (ctx.proc.historyVersion() != historySeen)
            updateButtons();
    }
}

void AskPage::refresh()
{
    seen = session.version();
    view = session.view();

    // a first reply turns the switch to CHANGE: what is typed next is most likely about this sound
    int replies = 0;
    for (const auto& e : view.log)
        if (e.kind == Entry::Kind::reply) ++replies;
    if (replies > repliesSeen && mode.getSelected() == 0)
        mode.setSelected (1);
    repliesSeen = replies;

    // 3 MORE: the candidates other than the one the sound began as, best word match first
    moreNames.clear();
    juce::StringArray moreTips;
    for (const auto& c : view.candidates)
        if (c.name != view.candidateChosen && moreNames.size() < kMore)
        {
            moreNames.add (c.name);
            moreTips.add (c.made ? c.category + ". Puts back the sound made from " + c.name + ", at once."
                                 : c.category + ". Begins \"" + view.candidateRequest + "\" from " + c.name
                                       + " instead: it plays at once, and the model then writes your request into it.");
        }
    if (moreShown != (moreNames.size() > 0))
    {
        moreShown = moreNames.size() > 0;
        layOut();
    }
    for (int i = 0; i < kMore; ++i)
    {
        auto& b = moreButtons[(size_t) i];
        b.setVisible (i < moreNames.size());
        b.setButtonText (moreNames[i]);
        b.setTooltip (moreTips[i]);
        b.setTitle (moreNames[i]);
    }

    // the conversation: taken to its end when it was there or has grown, otherwise left where the
    // player has scrolled to (a request under way updates it at every stage)
    const int talkWidth = talkView.getWidth() - talkView.getScrollBarThickness();
    if (talkWidth > 0)
    {
        const int was = talkView.getViewPositionY();
        const bool atEnd = was >= conversation->getHeight() - talkView.getHeight() - 2;
        const bool grown = view.log.size() > logSeen;
        const int needed = conversation->setContent (view, talkWidth);
        conversation->setSize (talkWidth, juce::jmax (needed, talkView.getHeight()));
        const int end = juce::jmax (0, conversation->getHeight() - talkView.getHeight());
        talkView.setViewPosition (0, atEnd || grown ? end : juce::jmin (was, end));
        conversation->repaint();
        logSeen = view.log.size();
    }
    const int changesWidth = changesView.getWidth() - changesView.getScrollBarThickness();
    if (changesWidth > 0)
    {
        changeList->setSize (changesWidth, juce::jmax (1, changeList->setContent (view.changes)));
        changeList->repaint();
    }

    // for the tools
    auto& p = getProperties();
    p.set ("entries", (int) view.log.size());
    p.set ("changes", (int) view.changes.size());
    p.set ("busy", view.busy);
    p.set ("held", view.held);
    p.set ("stage", view.stage);
    p.set ("model", (int) view.model.state);
    p.set ("lastKind", view.log.empty() ? -1 : (int) view.log.back().kind);
    p.set ("more", moreNames.joinIntoString ("\n"));
    p.set ("chosen", view.candidateChosen);
    p.set ("lastText", view.log.empty() ? juce::String() : view.log.back().text);

    updateButtons();
    repaint();
}

void AskPage::updateButtons()
{
    historySeen = ctx.proc.historyVersion();
    sendButton.setVisible (! view.busy);
    cancelButton.setVisible (view.busy);
    loadHeldButton.setVisible (view.held && ! view.busy);
    keepMineButton.setVisible (view.held && ! view.busy);
    sendButton.setEnabled (input.getText().trim().isNotEmpty());
    input.setTextToShowWhenEmpty (mode.getSelected() == 0 ? "Describe a new sound" : "What should change in " + ctx.patch().name + "?", col::slate);

    const juce::String back = ctx.proc.undoName();
    undoButton.setEnabled (back.isNotEmpty());
    undoButton.setTooltip (back.isNotEmpty() ? "Undo: " + back : juce::String ("Nothing to undo"));

    using State = ModelServer::State;
    const State state = view.model.state;
    const bool known = view.modelKnown && ModelServer::canStart();
    const bool running = state == State::ready || state == State::asleep || state == State::loading;
    // A server on record that holds another model, or another key, is Cnoidal's own: STOP is what
    // helps there (START and USE IT did nothing, and were offered all the same).
    const bool ownOther = state == State::stranger && view.model.canStop;
    startButton.setVisible (known && ! view.modelBusy && (state == State::stopped || state == State::failed || (state == State::stranger && ! ownOther)));
    useButton.setVisible (view.modelKnown && ! view.modelBusy && state == State::stranger && ! ownOther);
    stopButton.setVisible (known && (running || ownOther) && view.model.canStop);
    stopButton.setButtonText (view.stopNeedsConfirm ? "STOP FOR ALL" : "STOP");
    stopButton.setSize (view.stopNeedsConfirm ? 112 : 76, stopButton.getHeight());
    stopButton.setEnabled (! view.modelStopping);                // (also while the model reads the reference after START)
}

void AskPage::send()
{
    const juce::String text = input.getText().trim();
    if (text.isEmpty() || view.busy)
        return;

    assist::Sound now;
    juce::String error;
    if (! assist::Sound::fromVar (ctx.proc.stateToVar (false), now, error))
    {
        if (ctx.showMessage) ctx.showMessage (error);
        return;
    }
    if (session.ask (text, mode.getSelected() == 0 ? assist::Session::Mode::newSound : assist::Session::Mode::changeSound, now))
    {
        input.clear();
        refresh();
    }
}

// =============================================================================================
void AskPage::paint (juce::Graphics& g)
{
    const float h = (float) getHeight();
    const auto heading = [&g] (const juce::String& number, const juce::String& title, int x, int y, int w)
    {
        drawHeading (g, number, title, juce::Rectangle<float> ((float) x, (float) y + 4.0f, (float) w, 24.0f));
        g.setColour (col::rule (0.2f));
        g.fillRect ((float) x, (float) y + 27.0f, (float) w, 1.0f);
    };

    // the rules between the columns
    g.setColour (col::ink);
    g.fillRect ((float) (kChangesX - 24), 0.0f, 1.0f, h);
    g.fillRect ((float) (kSoundX - 24), 0.0f, 1.0f, h);

    // 01 Conversation
    heading ("01", "Conversation", kTalkX, 0, kTalkW);
    drawLabel (g, mode.getSelected() == 0 ? "A new sound replaces the one that is loaded" : "Changes the sound that is loaded",
               juce::Rectangle<float> ((float) kTalkX, 4.0f, (float) kTalkW, 24.0f), col::slate, juce::Justification::centredRight);
    if (moreShown)
        drawLabel (g, juce::String (moreNames.size()) + " more", moreButtons[0].getBounds().toFloat().withX ((float) kTalkX).withWidth (60.0f), col::slate);

    // 02 Changes
    heading ("02", "Changes", kChangesX, 0, kChangesW);
    if (! view.changes.empty())
        drawValue (g, juce::String ((int) view.changes.size()), juce::Rectangle<float> ((float) kChangesX, 4.0f, (float) kChangesW, 24.0f), col::slate,
                   juce::Justification::centredRight, 10.0f);
    else
        drawLabel (g, "What the last reply changed shows here", juce::Rectangle<float> ((float) kChangesX, 40.0f, (float) kChangesW, 20.0f), col::slate);

    paintSound (g);
    paintModel (g);
}

// 03 Sound: what is loaded now, and what the last reply measured as while it is still that sound.
void AskPage::paintSound (juce::Graphics& g)
{
    const float x = (float) kSoundX, w = (float) kSoundW;
    drawHeading (g, "03", "Sound", juce::Rectangle<float> (x, 4.0f, w, 24.0f));
    g.setColour (col::rule (0.2f));
    g.fillRect (x, 27.0f, w, 1.0f);

    const auto& patch = ctx.patch();
    const int current = ctx.proc.currentPresetIndex();
    const auto& all = ctx.proc.presets.presets();
    const bool known = juce::isPositiveAndBelow (current, all.size());
    drawValue (g, patch.category + kDot + (known ? (all.getReference (current).factory ? "Factory" : "User") : "Not saved"),
               juce::Rectangle<float> (x, 38.0f, w, 16.0f), col::slate, juce::Justification::centredLeft, 10.0f);

    const auto nameFont = uiFont (26.0f, Weight::SemiBold);
    g.setColour (col::ink);
    g.setFont (nameFont);
    g.drawFittedText (patch.name, juce::Rectangle<float> (x, 56.0f, w - 14.0f, 34.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    if (ctx.proc.isModified())
    {
        const float nameW = juce::jmin (w - 14.0f, juce::GlyphArrangement::getStringWidth (nameFont, patch.name));
        g.setColour (col::buoy);
        g.fillEllipse (x + nameW + 5.0f, 63.0f, 7.0f, 7.0f);
    }

    // oscillator A's wave
    {
        const juce::String key = patch.osc[0].table + "@" + juce::String (ctx.value (cno::oscParam (0, cno::OscP::Pos)))
                               + "#" + juce::String (ctx.value (cno::oscParam (0, cno::OscP::Type)));
        if (key != waveFor)
        {
            std::vector<float> values ((size_t) cno::kNumParams);
            for (int i = 0; i < cno::kNumParams; ++i) values[(size_t) i] = ctx.value (i);
            wave = oscShape (patch, values.data(), 256);
            waveFor = key;
        }
        const juce::Rectangle<float> plot (x, 98.0f, w, 58.0f);
        if (! wave.empty())
            PresetBrowser::drawShape (g, wave, plot.reduced (0.0f, 3.0f), col::ink, 1.6f);
        g.setColour (col::rule (0.33f));
        g.fillRect (x, plot.getBottom() + 2.0f, w, 1.0f);
    }

    float y = 172.0f;
    const float labelW = 70.0f, valueX = x + labelW + 4.0f, valueW = w - labelW - 4.0f;
    const float bottom = (float) kModelTop - 12.0f;

    // the notes, as many lines as there is room for once the measurements are in
    const bool measured = view.heard.played && ! view.heard.silent && view.heardName == patch.name;
    const float notesRoom = bottom - y - (measured ? 6.0f * 19.0f + 12.0f : 0.0f);
    {
        drawLabel (g, "Notes", juce::Rectangle<float> (x, y + 2.0f, labelW, 14.0f), col::slate);
        const int lines = juce::jmax (1, (int) (notesRoom / 18.0f));
        juce::GlyphArrangement wrapped;
        wrapped.addJustifiedText (uiFont (13.0f, Weight::Medium), patch.notes.isNotEmpty() ? patch.notes : juce::String ("None yet"), valueX, y + 13.0f, valueW, juce::Justification::left);
        const int used = juce::jlimit (1, lines, (int) std::ceil ((wrapped.getBoundingBox (0, -1, true).getHeight() - 1.0f) / 18.0f));
        g.setColour (patch.notes.isNotEmpty() ? col::ink : col::slate);
        g.setFont (uiFont (13.0f, Weight::Medium));
        g.drawFittedText (patch.notes.isNotEmpty() ? patch.notes : juce::String ("None yet"),
                          juce::Rectangle<float> (valueX, y, valueW, 18.0f * (float) used).toNearestInt(), juce::Justification::topLeft, used, 1.0f);
        y += 18.0f * (float) used + 12.0f;
    }

    if (measured && y + 6.0f * 19.0f <= bottom + 1.0f)
    {
        const auto row = [&] (const char* label, const juce::String& value)
        {
            drawLabel (g, label, juce::Rectangle<float> (x, y, labelW, 17.0f), col::slate);
            drawValue (g, value, juce::Rectangle<float> (valueX, y, valueW, 17.0f), col::ink, juce::Justification::centredLeft, 11.0f);
            y += 19.0f;
        };
        const auto& heard = view.heard;
        const auto hertz = [] (double f) { return f >= 1000.0 ? juce::String (f / 1000.0, 1) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz"; };
        row ("Speaks", juce::String (juce::roundToInt (heard.speakMs)) + " ms");
        row ("Holds", (heard.heldDb > -0.5 ? juce::String ("0") : juce::String (juce::roundToInt (heard.heldDb))) + " dB after "
                          + juce::String (juce::roundToInt (heard.heldSeconds)) + " s");
        row ("Rings", heard.tailSeconds >= 14.9 ? juce::String ("15 s or more") : juce::String (heard.tailSeconds, 1) + " s");
        row ("Bright", hertz (heard.centreHz));
        row ("Pitch", heard.clarity < 0.5 ? juce::String ("no clear pitch")
                                          : (std::abs (heard.pitchOffset) < 0.05 ? juce::String ("on the key")
                                                                                 : juce::String (heard.pitchOffset, 2) + " semitones off"));
        row ("Level", juce::String (heard.loudDb, 1) + " dB" + kDot + "peaks " + juce::String (heard.peakDb, 1));
    }
}

// 04 Model: the program that holds the model.
void AskPage::paintModel (juce::Graphics& g)
{
    const float x = (float) kSoundX, w = (float) kSoundW, top = (float) kModelTop;
    drawHeading (g, "04", "AI model", juce::Rectangle<float> (x, top + 4.0f, w, 24.0f));
    g.setColour (col::rule (0.2f));
    g.fillRect (x, top + 27.0f, w, 1.0f);

    using State = ModelServer::State;
    const State state = view.model.state;
    const double waited = (juce::Time::getMillisecondCounterHiRes() - view.modelSince) / 1000.0;
    const juce::String size = view.modelGigabytes > 0.05 ? juce::String (view.modelGigabytes, 1) + " GB" : juce::String();
    const juce::String name = view.modelName;
    const int idleMinutes = view.model.idleSeconds > 0 ? juce::jmax (1, juce::roundToInt ((double) view.model.idleSeconds / 60.0)) : 0;

    juce::String title, detail, timer;
    bool on = false;
    if (! view.modelKnown)
    {
        title = "Looking";
    }
    else if (view.modelReading)
    {
        title = "Reading";
        timer = seconds (waited);
        on = true;
        detail = "The model is reading Cnoidal's reference. That happens each time it is loaded and takes about 40 seconds.";
    }
    else switch (state)
    {
        case State::ready:
            title = "Ready";
            on = true;
            detail = name + ". " + (size.isNotEmpty() ? "Holds about " + size + " of memory" : juce::String ("Holds its memory"))
                   + (idleMinutes > 0 ? ", and lets go of it after " + juce::String (idleMinutes) + " minutes without a request." : juce::String (" until it is stopped."));
            break;
        case State::asleep:
            title = "Asleep";
            detail = name + ". Unloaded to free memory. The next request loads it again, which adds about 40 seconds.";
            break;
        case State::loading:
            title = "Loading";
            timer = seconds (waited);
            detail = name + " is being loaded into memory" + (size.isNotEmpty() ? " (" + size + ")." : juce::String ("."));
            break;
        case State::stopped:
            title = "Stopped";
            detail = ModelServer::canStart() ? name + ". START loads it into memory, which takes under a minute" + (size.isNotEmpty() ? " and about " + size + " of memory." : juce::String ("."))
                                                 + (view.modelProgram.isNotEmpty() ? " It runs " + tildePath (view.modelProgram) + "." : juce::String())
                                             : juce::String ("Start llama-server on this computer and this page finds it.");
            break;
        case State::notInstalled:
            title = "Not installed";
           #if JUCE_MAC
            detail = "The program that runs the model was not found. In Terminal: brew install llama.cpp (that needs Homebrew, from brew.sh).";
           #else
            detail = "The program that runs the model (llama-server, from llama.cpp) was not found. Install llama.cpp and START finds it.";
           #endif
            break;
        case State::noModel:
            title = "No model file";
            detail = "Looked for " + tildePath (view.model.detail) + ".";
            if (view.model.detail.endsWith ("Qwen3.6-27B-Q4_K_M.gguf"))         // the usual file: what it is, and what it takes
                detail << " That file is Qwen3.6-27B at 4 bits, about 17 GB, from unsloth/Qwen3.6-27B-GGUF on Hugging Face. "
                          "Running it needs a Mac with 32 GB of memory or more. The manual says how to set it up, under Asking for a sound.";
            break;
        case State::failed:
            title = "Could not start";
            detail = view.model.detail;
            break;
        case State::stranger:
            if (view.model.canStop)
            {
                title = "Started with other settings";
                detail = "The model server on port " + juce::String (view.model.port) + " was started by Cnoidal or its script with other settings"
                       + (view.model.detail.isNotEmpty() ? " (" + view.model.detail + ")" : juce::String()) + ". STOP it, then START runs the model this window is set up for.";
                break;
            }
            title = "Not started here";
            detail = "Something answers on port " + juce::String (view.model.port) + " that Cnoidal and its script did not start"
                   + (view.model.detail.isNotEmpty() ? " (" + view.model.detail + ")" : juce::String()) + ". Nothing is sent to it unless you press USE IT."
                   + (ModelServer::canStart() ? " START runs the model beside it." : "");
            break;
    }
    if (view.model.trusted && (state == State::ready || state == State::asleep || state == State::loading))
        detail = "A server on port " + juce::String (view.model.port) + " that Cnoidal did not start. Requests go to it because you pressed USE IT.";
    if (view.modelBusy && state != State::loading && ! view.modelReading && view.modelKnown)
        title = state == State::stopped || state == State::failed ? "Starting" : "Stopping";

    // how the starting sounds are found, once there is a model to make sounds from them
    if (view.modelKnown && ! view.modelReading && (state == State::ready || state == State::asleep))
        detail << "\n\n" << (view.searchesBySound() ? "Starting sounds are found by words and by sound."
                               : view.searchInstalled ? "Starting sounds are found by words only: the sound search is not running."
                                                      : "Starting sounds are found by words only.");

    // the state: a dot that is filled in orange when the model can be asked
    const float sy = top + 40.0f;
    const juce::Rectangle<float> dot (x + 1.0f, sy + 7.0f, 9.0f, 9.0f);
    if (on)
    {
        g.setColour (col::buoy);
        g.fillEllipse (dot);
    }
    else
    {
        g.setColour (state == State::failed && view.modelKnown ? col::buoyText : col::ink);
        g.drawEllipse (dot.reduced (0.6f), 1.2f);
    }
    g.setColour (col::ink);
    g.setFont (uiFont (17.0f, Weight::SemiBold));
    g.drawText (title, juce::Rectangle<float> (x + 18.0f, sy, w - 80.0f, 23.0f), juce::Justification::centredLeft, true);
    if (timer.isNotEmpty())
        drawValue (g, timer, juce::Rectangle<float> (x + w - 60.0f, sy, 60.0f, 23.0f), col::slate, juce::Justification::centredRight, 11.0f);

    g.setColour (state == State::failed && view.modelKnown ? col::buoyText : col::slate);
    g.setFont (uiFont (12.5f));
    const float detailTop = sy + 30.0f, detailBottom = (float) getHeight() - 50.0f;
    g.drawFittedText (detail, juce::Rectangle<float> (x, detailTop, w, detailBottom - detailTop).toNearestInt(), juce::Justification::topLeft,
                      juce::jmax (1, (int) ((detailBottom - detailTop) / 16.0f)), 0.9f);
}

} // namespace cnoidal

#endif // CNOIDAL_ASSIST
