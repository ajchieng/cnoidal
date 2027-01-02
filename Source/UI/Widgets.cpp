// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Widgets.h"

#include "Plugin/Controllers.h"

namespace cnoidal
{

namespace
{
    juce::String amountText (float amount)
    {
        const int percent = juce::roundToInt (amount * 100.0f);
        return (percent > 0 ? "+" : "") + juce::String (percent) + " %";
    }

    // Where the parts of a control go in each look. `base` is the y of the line under it.
    struct Frame
    {
        juce::Rectangle<float> label, value;
        float base = 0.0f;
    };

    Frame frameFor (Look look, juce::Rectangle<float> b)
    {
        Frame f;
        switch (look)
        {
            case Look::Stacked:
            {
                const float y = b.getY() + juce::jmax (0.0f, (b.getHeight() - 44.0f) * 0.5f);
                f.label = { b.getX(), y, b.getWidth(), 13.0f };
                f.value = { b.getX(), y + 14.0f, b.getWidth(), 14.0f };
                f.base  = y + 37.0f;
                break;
            }
            case Look::Row:
                f.label = f.value = b.withTrimmedBottom (4.0f);
                f.base  = b.getBottom() - 2.0f;
                break;
            case Look::Vertical:
                f.value = b.withHeight (14.0f);
                f.label = b.withTop (b.getBottom() - 14.0f);
                f.base  = b.getBottom() - 22.0f;
                break;
            case Look::Compact:
                f.label = f.value = b.withTrimmedBottom (3.0f);
                f.base  = b.getBottom() - 1.5f;
                break;
            case Look::Line:
            default:
            {
                const float y = b.getY() + juce::jmax (0.0f, (b.getHeight() - (float) Fader::kLineHeight) * 0.5f);
                f.label = f.value = { b.getX(), y, b.getWidth(), 14.0f };
                f.base  = y + 25.0f;
                break;
            }
        }
        return f;
    }

    float labelWidth (const juce::String& text)
    {
        return fixedTextWidth (false, 10.0f, Weight::Medium, 0.09f, text.toUpperCase());
    }

    // the dashed line under a choice, a number or a switch
    void dashedRule (juce::Graphics& g, float x0, float x1, float y, juce::Colour c)
    {
        g.setColour (c);
        for (float x = x0; x < x1; x += 5.0f)
            g.fillRect (x, y, juce::jmin (3.0f, x1 - x), 1.0f);
    }

    // label and value side by side (Line, Row) or one above the other (Stacked)
    void drawLabelAndValue (juce::Graphics& g, Look look, const Frame& f, const juce::String& label, const juce::String& value,
                            juce::Colour labelColour, juce::Colour valueColour, float labelEnd = -1.0f)
    {
        if (look == Look::Compact)
        {
            drawValue (g, value, f.value, valueColour, juce::Justification::centredLeft);
            return;
        }
        if (look == Look::Vertical)
        {
            drawValue (g, value, f.value, valueColour, juce::Justification::centred);
            drawLabel (g, label, f.label, labelColour, juce::Justification::centred);
            return;
        }
        drawLabel (g, label, f.label, labelColour);
        auto v = f.value;
        if (look != Look::Stacked)
            v = v.withLeft (juce::jmin (v.getRight() - 12.0f, (labelEnd >= 0.0f ? labelEnd : f.label.getX() + labelWidth (label)) + 6.0f));
        drawValue (g, value, v, valueColour, look == Look::Stacked ? juce::Justification::centredLeft : juce::Justification::centredRight);
    }
}

// Passed on as if made on the part around: a Panel there opens its module's menu (and the parts
// that take no right-click do nothing with it). Only the press is passed on, which is all a menu
// needs; the drag and the release stay where they were, and are left alone there.
bool passOnMenuClick (juce::Component& on, const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu())
        return false;
    if (auto* around = on.getParentComponent())
        around->mouseDown (e.getEventRelativeTo (around));
    return true;
}

// =============================================================================================
UiContext::UiContext (CnoidalProcessor& p) : proc (p)
{
    cached = proc.patch();
    res = proc.resources();
    seenLearns = proc.learnCount();
    seenLoadNotices = proc.loadNoticeCount();
    proc.patchChanged.addChangeListener (this);
    startTimerHz (30);
}

UiContext::~UiContext()
{
    stopTimer();
    proc.patchChanged.removeChangeListener (this);
    if (proc.learningParam() >= 0)
        proc.learnController (-1);                  // nobody is left to see it finish
}

void UiContext::refresh()
{
    cached = proc.patch();
    res = proc.resources();
    listeners.call ([] (Listener& l) { l.patchChanged(); });
}

void UiContext::changeListenerCallback (juce::ChangeBroadcaster*)
{
    refresh();
}

void UiContext::timerCallback()
{
    // a controller has just been learned: say which, and what it moves now
    if (const int learns = proc.learnCount(); learns != seenLearns)
    {
        seenLearns = learns;
        const int param = proc.lastLearnedParam();
        if (showMessage && juce::isPositiveAndBelow (param, cno::kNumParams))
            showMessage ("MIDI controller " + juce::String (proc.lastLearnedController()) + " now moves " + toJuce (cno::paramInfo (param).name));
    }
    // a sound has just loaded that the player is to hear of: one from a newer version, part of
    // which is not used here, or a preset that changed the tuning they had set
    if (const int notices = proc.loadNoticeCount(); notices != seenLoadNotices)
    {
        seenLoadNotices = notices;
        if (showMessage)
            showMessage (proc.loadNotice());
    }

    listeners.call ([] (Listener& l) { l.tick(); });
    if (++ticks % 30 == 0)
        proc.engine().collectGarbage();
}

void UiContext::beginGesture (int paramId)  { proc.param (paramId).beginChangeGesture(); }
void UiContext::endGesture (int paramId)    { proc.param (paramId).endChangeGesture(); }

void UiContext::setParam (int paramId, float realValue)
{
    auto& p = proc.param (paramId);
    p.setValueNotifyingHost (p.convertTo0to1 (realValue));
}

void UiContext::undo()
{
    const juce::String what = proc.undoName();
    if (proc.undo() && showMessage)
        showMessage ("Undo: " + what);
}

void UiContext::redo()
{
    const juce::String what = proc.redoName();
    if (proc.redo() && showMessage)
        showMessage ("Redo: " + what);
}

void UiContext::setMatrix (const cno::ModMatrix& m)
{
    cached.matrix = m;
    proc.setModMatrix (m);
    listeners.call ([] (Listener& l) { l.patchChanged(); });
}

bool UiContext::connect (int source, int dest)
{
    if (source <= cno::ModSrc::None || source >= cno::ModSrc::Count || dest < 0 || dest >= cno::kNumParams
         || ! cno::paramInfo (dest).isModulatable())
        return false;

    cno::ModMatrix m = cached.matrix;
    if (m.find (source, dest) >= 0)
        return false;

    const bool bipolar = cno::modSourceIsBipolar (source);
    if (m.add (source, dest, bipolar ? 0.25f : 0.35f, bipolar) < 0)
    {
        if (showMessage) showMessage ("All " + juce::String (cno::kMaxModConnections) + " routes are in use: remove one on the ROUTING page first");
        return false;
    }
    setMatrix (m);
    return true;
}

void UiContext::setAmount (int source, int dest, float amount)
{
    cno::ModMatrix m = cached.matrix;
    const int i = m.find (source, dest);
    if (i < 0) return;
    m.c[i].amount = juce::jlimit (-1.0f, 1.0f, amount);
    setMatrix (m);
}

void UiContext::setBipolar (int source, int dest, bool bipolar)
{
    cno::ModMatrix m = cached.matrix;
    const int i = m.find (source, dest);
    if (i < 0) return;
    m.c[i].bipolar = bipolar;
    setMatrix (m);
}

void UiContext::setVia (int source, int dest, int via)
{
    cno::ModMatrix m = cached.matrix;
    const int i = m.find (source, dest);
    if (i < 0) return;
    m.c[i].via = (int16_t) juce::jlimit (0, cno::ModSrc::Count - 1, via);
    setMatrix (m);
}

void UiContext::disconnect (int source, int dest)
{
    cno::ModMatrix m = cached.matrix;
    const int i = m.find (source, dest);
    if (i < 0) return;
    m.remove (i);
    setMatrix (m);
}

// =============================================================================================
ParamControl::ParamControl (UiContext& c, int paramId, juce::String labelOverride)
    : ctx (c),
      id (paramId),
      info (cno::paramInfo (paramId)),
      param (c.proc.param (paramId)),
      label (labelOverride.isNotEmpty() ? labelOverride : toJuce (info.label)),
      attachment (param, [this] (float v)
                  {
                      current = v;
                      valueChanged();
                      repaint();
                      if (onValueChange) onValueChange();
                      if (isShowing())
                          if (auto* handler = getAccessibilityHandler())
                              handler->notifyAccessibilityEvent (juce::AccessibilityEvent::valueChanged);
                  })
{
    setTitle (toJuce (info.name));
    current = c.proc.value (paramId);
    attachment.sendInitialUpdate();
    ctx.addListener (this);
}

// A continuous value moves along the control's own scale, 0 to 1 as the fader does, so that a
// step is the same distance anywhere on a frequency or a time; a stepped value moves a step.
struct ParamControl::AccessibleValue final : public juce::AccessibilityValueInterface
{
    explicit AccessibleValue (ParamControl& c) : control (c) {}

    bool continuous() const                                   { return control.info.type == cno::PType::Float; }
    bool isReadOnly() const override                          { return false; }
    double getCurrentValue() const override                   { return continuous() ? control.norm() : control.current; }
    juce::String getCurrentValueAsString() const override     { return control.valueText(); }
    void setValue (double v) override
    {
        control.setValueNow (continuous() ? control.info.toValue ((float) juce::jlimit (0.0, 1.0, v)) : (float) v);
    }
    void setValueAsString (const juce::String& text) override
    {
        float v = 0.0f;
        if (control.info.parse (text.toStdString(), v, true))
            control.setValueNow (v);
    }
    AccessibleValueRange getRange() const override
    {
        return continuous() ? AccessibleValueRange ({ 0.0, 1.0 }, 0.01) : AccessibleValueRange ({ control.info.min, control.info.max }, 1.0);
    }

    ParamControl& control;
};

std::unique_ptr<juce::AccessibilityHandler> ParamControl::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler> (*this, accessibleRole(), accessibleActions(),
                                                         juce::AccessibilityHandler::Interfaces { std::make_unique<AccessibleValue> (*this) });
}

ParamControl::~ParamControl()
{
    endEdit();                      // the window closed in the middle of a drag: the host hears it end
    ctx.removeListener (this);
    closing = true;
    entry.reset();
}

void ParamControl::setValueNow (float realValue)
{
    if (! std::isfinite (realValue))
        return;
    const float v = juce::jlimit (info.min, info.max, realValue);
    if (editing)
        attachment.setValueAsPartOfGesture (v);     // a drag is going on: one gesture, not one inside another
    else
        attachment.setValueAsCompleteGesture (v);
}

void ParamControl::beginEdit()
{
    if (! editing)
    {
        editing = true;
        attachment.beginGesture();
    }
}

void ParamControl::setNormDuringEdit (float norm01)
{
    if (editing)
        attachment.setValueAsPartOfGesture (info.toValue (norm01));
}

void ParamControl::endEdit()
{
    if (editing)
    {
        attachment.endGesture();
        editing = false;
    }
}

void ParamControl::tick()
{
    const bool now = ctx.proc.learningParam() == id;
    if (now != learning)
    {
        learning = now;
        repaint();
    }
}

void ParamControl::paintOverChildren (juce::Graphics& g)
{
    if (! learning)
        return;
    const auto b = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (col::buoy.withAlpha (0.1f));
    g.fillRect (b);
    g.setColour (col::learn);
    g.drawRect (b, 1.2f);
}

juce::String ParamControl::describe() const
{
    const int controller = ControllerMap::shared().controllerFor (id);
    return toJuce (info.name) + (controller >= 0 ? juce::String::fromUTF8 ("   \xc2\xb7   MIDI controller ") + juce::String (controller) : juce::String());
}

void ParamControl::addBasicMenuItems (juce::PopupMenu& m)
{
    juce::Component::SafePointer<ParamControl> self (this);
    m.addSectionHeader (toJuce (info.name));
    m.addItem ("Reset to " + toJuce (info.format (info.def)), [self] { if (self != nullptr) self->resetToDefault(); });
    if (info.type == cno::PType::Float || info.type == cno::PType::Int)
        m.addItem ("Enter value...", [self] { if (self != nullptr) self->startTextEntry(); });

    // a knob, fader or button on a MIDI controller for this parameter
    m.addSeparator();
    const int controller = ControllerMap::shared().controllerFor (id);
    if (ctx.proc.learningParam() == id)
        m.addItem ("Stop learning", [self] { if (self != nullptr) self->ctx.proc.learnController (-1); });
    else
        m.addItem (controller >= 0 ? "Learn a different MIDI controller" : "Learn MIDI controller", [self]
        {
            if (self == nullptr) return;
            self->ctx.proc.learnController (self->id);
            if (self->ctx.showMessage)
                self->ctx.showMessage ("Move a knob or fader on your MIDI controller");
        });
    if (controller >= 0)
        m.addItem ("Forget MIDI controller " + juce::String (controller), [self, controller]
        {
            if (self == nullptr) return;
            ControllerMap::shared().forget (self->id);
            if (self->ctx.showMessage)
                self->ctx.showMessage ("MIDI controller " + juce::String (controller) + " no longer moves " + toJuce (self->info.name));
        });

    // the host's own entries for this parameter (automation, controller assignment ...), where it offers any
    if (auto* editor = findParentComponentOfClass<juce::AudioProcessorEditor>())
        if (auto* host = editor->getHostContext())
            if (auto hostMenu = host->getContextMenuForParameter (&param))
            {
                const auto sub = hostMenu->getEquivalentPopupMenu();
                if (sub.getNumItems() > 0)
                {
                    m.addSeparator();
                    m.addSubMenu ("Host", sub);
                }
            }
}

void ParamControl::startTextEntry()
{
    auto* root = uiRoot (this);
    if (root == nullptr || entry != nullptr)
        return;

    closing = false;
    entry = std::make_unique<juce::TextEditor>();
    entry->setTitle (toJuce (info.name));               // (for a screen reader: the control's own name)
    entry->setFont (monoFont (12.0f));
    entry->setJustification (juce::Justification::centred);
    entry->setIndents (2, 2);
    entry->setText (valueText(), false);
    entry->setSelectAllWhenFocused (true);

    const auto place = root->getLocalArea (this, getLocalBounds());
    entry->setBounds (juce::Rectangle<int> (juce::jmax (78, place.getWidth()), 22).withCentre ({ place.getCentreX(), place.getBottom() - 8 })
                          .constrainedWithin (root->getLocalBounds()));
    root->addAndMakeVisible (*entry);
    entry->grabKeyboardFocus();

    entry->onReturnKey = [this]
    {
        float v = current;
        if (! info.parse (entry->getText().toStdString(), v, true))
        {
            // left open to be put right: text that was not a value used to be read as far as it
            // could be and taken, without a word ("440 bananas" gave 440)
            if (ctx.showMessage)
                ctx.showMessage ("\"" + entry->getText().trim() + "\" is not a value for " + toJuce (info.name));
            entry->selectAll();
            return;
        }
        setValueNow (v);
        closeTextEntry();
    };
    entry->onEscapeKey = [this] { closeTextEntry(); };
    entry->onFocusLost = [this] { closeTextEntry(); };
}

void ParamControl::closeTextEntry()
{
    if (closing || entry == nullptr)
        return;
    closing = true;
    entry->setVisible (false);
    juce::Component::SafePointer<ParamControl> self (this);
    juce::MessageManager::callAsync ([self]
    {
        if (self != nullptr)
        {
            self->entry.reset();
            self->closing = false;
        }
    });
}

// =============================================================================================
Fader::Fader (UiContext& c, int paramId, juce::String labelText)
    : ParamControl (c, paramId, std::move (labelText)),
      bipolarParam (info.min < 0.0f && info.max > 0.0f)
{
    patchChanged();
}

juce::Rectangle<float> Fader::track() const
{
    const auto b = getLocalBounds().toFloat();
    const auto f = frameFor (look, b);
    if (look == Look::Vertical)
        return { b.getCentreX() - 6.0f, f.value.getBottom() + 8.0f, 12.0f, juce::jmax (8.0f, f.base - f.value.getBottom() - 8.0f) };
    return { b.getX(), f.base - 8.0f, b.getWidth(), 9.0f };
}

float Fader::valueToPos (float n) const
{
    const auto t = track();
    n = juce::jlimit (0.0f, 1.0f, n);
    return look == Look::Vertical ? t.getBottom() - n * t.getHeight() : t.getX() + n * t.getWidth();
}

juce::Rectangle<float> Fader::labelArea() const    { return frameFor (look, getLocalBounds().toFloat()).label; }
juce::Rectangle<float> Fader::valueArea() const    { return frameFor (look, getLocalBounds().toFloat()).value; }

juce::Rectangle<float> Fader::tagBox (int index) const
{
    const auto la = labelArea();
    const auto codeWidth = [this] (int i) { return fixedTextWidth (true, 8.0f, Weight::SemiBold, 0.0f, modCode (routes[(size_t) i].source)); };
    float x = la.getX() + (look == Look::Vertical ? 0.0f : labelWidth (label) + 5.0f);
    for (int i = 0; i < index && i < (int) routes.size(); ++i)
        x += codeWidth (i) + 9.0f;
    const float w = index < (int) routes.size() ? codeWidth (index) + 6.0f : 0.0f;
    if (look == Look::Vertical)
        return juce::Rectangle<float> (w, 11.0f).withCentre ({ (float) getWidth() * 0.5f, track().getY() - 6.0f });
    return { x, la.getCentreY() - 5.5f, w, 11.0f };
}

int Fader::tagAt (juce::Point<float> p) const
{
    const int count = juce::jmin (shownTags, (int) routes.size());
    for (int i = 0; i < count; ++i)
        if (tagBox (i).expanded (2.0f).contains (p))
            return i;
    return -1;
}

juce::String Fader::getTooltip()
{
    if (hoverTag >= 0 && hoverTag < (int) routes.size())
    {
        const auto& r = routes[(size_t) hoverTag];
        return juce::String (cno::modSourceName (r.source)) + " to " + toJuce (info.name) + ": " + amountText (r.amount)
             + "  (drag to change, double-click to remove)";
    }
    return describe();
}

void Fader::patchChanged()
{
    std::vector<Route> found;
    const auto& m = ctx.patch().matrix;
    for (int i = 0; i < m.count; ++i)
        if (m.c[i].dest == id && m.c[i].source > cno::ModSrc::None)
            found.push_back ({ m.c[i].source, m.c[i].via, m.c[i].amount, m.c[i].bipolar });

    bool same = found.size() == routes.size();
    for (size_t i = 0; same && i < found.size(); ++i)
        same = found[i].source == routes[i].source && found[i].via == routes[i].via
            && juce::exactlyEqual (found[i].amount, routes[i].amount) && found[i].bipolar == routes[i].bipolar;

    if (! same)
    {
        routes = std::move (found);
        if (hoverTag >= (int) routes.size()) hoverTag = -1;
        repaint();
    }
}

void Fader::tick()
{
    ParamControl::tick();

    const bool hint = ctx.draggedSource != 0 && info.isModulatable();
    if (hint != dropHint)
    {
        dropHint = hint;
        if (! hint) dropHover = false;
        repaint();
    }

    if (routes.empty())
    {
        if (liveNorm >= 0.0f) { liveNorm = -1.0f; repaint(); }
        return;
    }

    const float v = ctx.display().modNorm[id].load (std::memory_order_relaxed);
    if (std::abs (v - liveNorm) > 0.003f)
    {
        liveNorm = v;
        repaint();
    }
}

void Fader::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto f = frameFor (look, b);
    const auto t = track();
    const float n = norm();
    const bool vertical = look == Look::Vertical;

    // which route, if any, is being looked at
    int shown = dragSource != 0 ? -1 : hoverTag;
    if (dragSource != 0)
        for (size_t i = 0; i < routes.size(); ++i)
            if (routes[i].source == dragSource) shown = (int) i;

    // --- label, tags, value
    if (showLabel)
    {
        const bool showAmount = shown >= 0 && shown < (int) routes.size();
        const juce::String value = showAmount ? amountText (routes[(size_t) shown].amount) : valueText();

        // as many code tags as leave room for the value (squeezed a little at most)
        const int tags = vertical ? juce::jmin (1, (int) routes.size()) : juce::jmin (3, (int) routes.size());
        const float valueWidth = look == Look::Stacked ? 0.0f : juce::GlyphArrangement::getStringWidth (monoFont (11.0f), value) * 0.8f;
        float labelEnd = f.label.getX() + labelWidth (label);
        shownTags = 0;
        for (int i = 0; i < tags; ++i)
        {
            const auto box = tagBox (i);
            if (! vertical && box.getRight() > b.getRight() - valueWidth - 6.0f)
                break;
            ++shownTags;
            const bool lit = i == shown;
            if (lit)
            {
                g.setColour (col::buoy.withAlpha (0.16f));
                g.fillRect (box);
            }
            g.setColour (col::buoy);
            g.drawRect (box, 1.0f);
            g.setColour (col::buoyText);
            g.setFont (monoFont (8.0f, Weight::SemiBold));
            g.drawText (modCode (routes[(size_t) i].source), box, juce::Justification::centred, false);
            labelEnd = box.getRight();
        }

        const juce::Colour valueColour = showAmount ? col::buoyText : col::ink;
        drawLabelAndValue (g, look == Look::Compact ? Look::Compact : look, f, label, value,
                           hover || dragging ? col::ink : col::slate, valueColour, labelEnd);
    }
    else if (vertical)
    {
        // the name is drawn by the owner (a macro's renamable name): the value still goes on top
        const bool showAmount = shown >= 0 && shown < (int) routes.size();
        drawValue (g, showAmount ? amountText (routes[(size_t) shown].amount) : valueText(), f.value,
                   showAmount ? col::buoyText : col::ink, juce::Justification::centred);
    }

    if (look == Look::Compact)
        return;

    // --- the line
    const float origin = valueToPos (bipolarParam ? info.toNorm (0.0f) : 0.0f), pos = valueToPos (n);
    if (vertical)
    {
        const float x = t.getCentreX();
        g.setColour (col::rule (0.33f));
        g.fillRect (x - 0.5f, t.getY(), 1.0f, t.getHeight());
        for (const auto& rt : routes)
        {
            const float lo = valueToPos (rt.bipolar ? n - std::abs (rt.amount) : juce::jmin (n, n + rt.amount));
            const float hi = valueToPos (rt.bipolar ? n + std::abs (rt.amount) : juce::jmax (n, n + rt.amount));
            g.setColour (col::buoy.withAlpha (0.3f));
            g.fillRect (x - 6.0f, juce::jmin (lo, hi), 5.5f, std::abs (hi - lo));
        }
        g.setColour (col::ink);
        g.fillRect (x - 1.5f, juce::jmin (origin, pos), 3.0f, std::abs (pos - origin));
        if (liveNorm >= 0.0f && ! routes.empty())
        {
            g.setColour (col::buoyText);
            g.fillRect (x - 5.0f, valueToPos (liveNorm) - 0.75f, 10.0f, 1.5f);
        }
        g.setColour (col::buoy);
        g.fillRect (juce::Rectangle<float> (15.0f, 3.0f).withCentre ({ x, pos }));
    }
    else if (look == Look::Row)
    {
        g.setColour (col::rule (0.3f));
        g.fillRect (t.getX(), f.base, t.getWidth(), 1.0f);
        g.setColour (col::ink);
        g.fillRect (juce::jmin (origin, pos), f.base - 0.5f, std::abs (pos - origin), 2.0f);
        g.setColour (col::buoy);
        g.fillRect (pos - 1.0f, f.base - 4.0f, 2.5f, 7.0f);
    }
    else
    {
        const float y = f.base;
        g.setColour (col::rule (0.25f));
        for (int k = 1; k < 8; ++k)
            g.fillRect (t.getX() + std::round (t.getWidth() * (float) k / 8.0f), y - 5.0f, 1.0f, 5.0f);

        for (size_t i = 0; i < routes.size(); ++i)
        {
            const auto& rt = routes[i];
            const float lo = valueToPos (rt.bipolar ? n - std::abs (rt.amount) : juce::jmin (n, n + rt.amount));
            const float hi = valueToPos (rt.bipolar ? n + std::abs (rt.amount) : juce::jmax (n, n + rt.amount));
            g.setColour (col::buoy.withAlpha ((int) i == shown ? 0.5f : 0.3f));
            g.fillRect (lo, y - 6.0f, juce::jmax (1.0f, hi - lo), 6.0f);
        }

        g.setColour (col::rule (0.4f));
        g.fillRect (t.getX(), y, t.getWidth(), 1.0f);
        g.setColour (col::ink);
        g.fillRect (juce::jmin (origin, pos), y - 1.0f, std::abs (pos - origin), 2.0f);
        if (bipolarParam)
            g.fillRect (origin - 0.5f, y - 4.0f, 1.0f, 4.0f);

        if (liveNorm >= 0.0f && ! routes.empty())
        {
            g.setColour (col::buoyText);
            g.fillRect (valueToPos (liveNorm) - 0.75f, y - 9.0f, 1.5f, 9.0f);
        }

        g.setColour (col::buoy);
        g.fillRect (juce::jlimit (t.getX(), t.getRight() - 3.0f, pos - 1.5f), y - 7.0f, 3.0f, 12.0f);
    }

    // a modulation source is being dragged: this fader can take it
    if (dropHover || dropHint)
    {
        const auto area = (vertical ? t.expanded (6.0f, 4.0f) : t.withTrimmedTop (-3.0f).withHeight (t.getHeight() + 8.0f)).reduced (0.5f);
        if (dropHover)
        {
            g.setColour (col::buoy);
            g.drawRect (area, 1.5f);
        }
        else
        {
            const juce::Colour c = col::buoy.withAlpha (0.7f);
            dashedRule (g, area.getX(), area.getRight(), area.getY(), c);
            dashedRule (g, area.getX(), area.getRight(), area.getBottom() - 1.0f, c);
        }
    }
}

void Fader::mouseEnter (const juce::MouseEvent&)   { hover = true; repaint(); }

void Fader::mouseExit (const juce::MouseEvent&)
{
    hover = false;
    hoverTag = -1;
    repaint();
}

void Fader::mouseMove (const juce::MouseEvent& e)
{
    const int h = tagAt (e.position);
    if (h != hoverTag)
    {
        hoverTag = h;
        repaint();
    }
}

void Fader::mouseDown (const juce::MouseEvent& e)
{
    if (pointer.isOther (e))
        return;
    pointer.hold (e);
    if (e.mods.isPopupMenu())
    {
        showMenu();
        return;
    }

    lastPos = e.position;
    const int h = tagAt (e.position);
    if (h >= 0)
    {
        dragSource = routes[(size_t) h].source;
        handleAmount = routes[(size_t) h].amount;
        repaint();
        return;
    }

    if (e.mods.isCommandDown())
    {
        resetToDefault();
        return;
    }

    if (e.mods.isAltDown())
    {
        startTextEntry();
        return;
    }

    beginEdit();
    dragNorm = norm();
    dragging = true;
    repaint();
}

void Fader::mouseDrag (const juce::MouseEvent& e)
{
    if (pointer.isOther (e))
        return;
    const float dx = e.position.x - lastPos.x, dy = lastPos.y - e.position.y;
    lastPos = e.position;
    const bool fine = e.mods.isShiftDown();

    if (dragSource != 0)
    {
        handleAmount = juce::jlimit (-1.0f, 1.0f, handleAmount + (dx + dy) * (fine ? 0.0008f : 0.006f));
        ctx.setAmount (dragSource, id, std::round (handleAmount * 200.0f) / 200.0f);
        return;
    }

    if (dragging)
    {
        const auto t = track();
        float delta = look == Look::Vertical ? dy / juce::jmax (20.0f, t.getHeight())
                                             : dx / juce::jmax (20.0f, t.getWidth()) + dy * 0.0055f;
        if (fine) delta *= 0.12f;
        dragNorm = juce::jlimit (0.0f, 1.0f, dragNorm + delta);
        setNormDuringEdit (dragNorm);
    }
}

void Fader::mouseUp (const juce::MouseEvent& e)
{
    if (pointer.isOther (e))
        return;
    pointer.release();
    if (dragging)
        endEdit();
    dragging = false;
    dragSource = 0;
    repaint();
}

void Fader::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || pointer.isOther (e))
        return;
    const int h = tagAt (e.position);
    if (h >= 0)
        ctx.disconnect (routes[(size_t) h].source, id);
    else
        resetToDefault();
}

void Fader::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const float turn = wheelTurn (e, wheel);
    if (dragging || std::abs (turn) < 1.0e-4f)
        return;
    const float step = turn * (e.mods.isShiftDown() ? 0.02f : 0.12f);
    setValueNow (info.toValue (juce::jlimit (0.0f, 1.0f, norm() + step)));
}

bool Fader::isInterestedInDragSource (const SourceDetails& d)
{
    return info.isModulatable() && ModChip::sourceFromDescription (d.description) != 0;
}

void Fader::itemDragEnter (const SourceDetails&)   { dropHover = true; repaint(); }
void Fader::itemDragExit (const SourceDetails&)    { dropHover = false; repaint(); }

void Fader::itemDropped (const SourceDetails& d)
{
    dropHover = false;
    const int source = ModChip::sourceFromDescription (d.description);
    if (source != 0 && ! ctx.connect (source, id) && ctx.showMessage)
        ctx.showMessage (juce::String (cno::modSourceName (source)) + " already modulates " + toJuce (info.name));
    repaint();
}

void Fader::showMenu()
{
    juce::PopupMenu m;
    addBasicMenuItems (m);
    juce::Component::SafePointer<Fader> self (this);
    const int dest = id;

    if (info.isModulatable())
    {
        m.addSeparator();
        juce::PopupMenu add;
        int numSources = 0;
        const int* sources = cno::modSourceMenuOrder (numSources);
        for (int k = 0; k < numSources; ++k)
        {
            const int s = sources[k];
            bool exists = false;
            for (const auto& rt : routes) exists = exists || rt.source == s;
            add.addItem (cno::modSourceName (s), ! exists, false, [self, s, dest] { if (self != nullptr) self->ctx.connect (s, dest); });
            if (cno::modSourceEndsGroup (s)) add.addSeparator();
        }
        m.addSubMenu ("Add modulation", add);

        for (const auto& rt : routes)
        {
            const int s = rt.source;
            const bool bipolar = rt.bipolar;
            juce::PopupMenu sub, via;
            sub.addItem ("Bipolar", true, bipolar, [self, s, dest, bipolar] { if (self != nullptr) self->ctx.setBipolar (s, dest, ! bipolar); });
            via.addItem ("Nothing", true, rt.via == cno::ModSrc::None, [self, s, dest] { if (self != nullptr) self->ctx.setVia (s, dest, 0); });
            via.addSeparator();
            for (int k = 0; k < numSources; ++k)
                if (const int v = sources[k]; v != s)
                    via.addItem (cno::modSourceName (v), true, rt.via == v, [self, s, dest, v] { if (self != nullptr) self->ctx.setVia (s, dest, v); });
            sub.addSubMenu ("Scaled by", via);
            sub.addItem ("Remove", [self, s, dest] { if (self != nullptr) self->ctx.disconnect (s, dest); });
            m.addSubMenu (juce::String (cno::modSourceName (s)) + "   " + amountText (rt.amount), sub);
        }
    }

    m.showMenuAsync (menuOptions (this));
}

// =============================================================================================
NumBox::NumBox (UiContext& c, int paramId, juce::String labelText)
    : ParamControl (c, paramId, std::move (labelText))
{
}

void NumBox::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto f = frameFor (look, b);
    drawLabelAndValue (g, look, f, label, valueText(), hover || dragging ? col::ink : col::slate, col::ink);
    dashedRule (g, b.getX(), b.getRight(), f.base, hover || dragging ? col::ink : col::rule (0.55f));
}

void NumBox::mouseDown (const juce::MouseEvent& e)
{
    if (pointer.isOther (e))
        return;
    pointer.hold (e);
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m;
        addBasicMenuItems (m);
        m.showMenuAsync (menuOptions (this));
        return;
    }
    if (e.mods.isCommandDown())
    {
        resetToDefault();
        return;
    }
    if (e.mods.isAltDown())
    {
        startTextEntry();
        return;
    }
    startValue = current;
    dragging = true;
    beginEdit();
    repaint();
}

void NumBox::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging || pointer.isOther (e))
        return;
    const float steps = std::round ((float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / 7.0f);
    setNormDuringEdit (info.toNorm (juce::jlimit (info.min, info.max, startValue + steps)));
}

void NumBox::mouseUp (const juce::MouseEvent& e)
{
    if (pointer.isOther (e))
        return;
    pointer.release();
    if (dragging)
        endEdit();
    dragging = false;
    repaint();
}

void NumBox::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu() && ! pointer.isOther (e))
        resetToDefault();
}

void NumBox::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (dragging)                   // the drag has the value
        return;
    wheelAccum += wheel.deltaY * (wheel.isReversed ? -1.0f : 1.0f) * 8.0f;
    const int steps = (int) wheelAccum;
    if (steps != 0)
    {
        wheelAccum -= (float) steps;
        setValueNow (juce::jlimit (info.min, info.max, current + (float) steps));
    }
}

// =============================================================================================
ChoiceBox::ChoiceBox (UiContext& c, int paramId, juce::String labelText)
    : ParamControl (c, paramId, std::move (labelText))
{
}

void ChoiceBox::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const Look l = compact ? Look::Compact : look;
    const auto f = frameFor (l, b);
    if (l == Look::Compact)
    {
        drawValue (g, valueText(), f.value.withTrimmedRight (12.0f), hover ? col::ink : col::ink, juce::Justification::centredLeft);
        icon::chevron (g, juce::Rectangle<float> (b.getRight() - 9.0f, f.value.getCentreY() - 3.5f, 7.0f, 7.0f), 3, col::slate, 1.2f);
        if (hover)
            dashedRule (g, b.getX(), b.getRight(), f.base, col::rule (0.55f));
        return;
    }
    drawLabelAndValue (g, l, f, label, valueText(), hover ? col::ink : col::slate, col::ink);
    dashedRule (g, b.getX(), b.getRight(), f.base, hover ? col::ink : col::rule (0.55f));
}

void ChoiceBox::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m;
        addBasicMenuItems (m);
        m.showMenuAsync (menuOptions (this));
        return;
    }
    showChoices();
}

juce::AccessibilityActions ChoiceBox::accessibleActions()
{
    return juce::AccessibilityActions().addAction (juce::AccessibilityActionType::press, [this] { showChoices(); });
}

void ChoiceBox::showChoices()
{
    juce::PopupMenu m;
    const int selected = juce::roundToInt (current);
    for (int i = 0; i < (int) info.choices.size(); ++i)
        m.addItem (i + 1, toJuce (info.choices[(size_t) i]), true, i == selected);

    juce::Component::SafePointer<ChoiceBox> self (this);
    m.showMenuAsync (menuOptions (this).withMinimumWidth (getWidth()),
                     [self] (int result) { if (self != nullptr && result > 0) self->setValueNow ((float) (result - 1)); });
}

void ChoiceBox::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    wheelAccum += wheel.deltaY * (wheel.isReversed ? -1.0f : 1.0f) * 6.0f;
    const int steps = (int) wheelAccum;
    if (steps != 0)
    {
        wheelAccum -= (float) steps;
        setValueNow (juce::jlimit (info.min, info.max, current - (float) steps));
    }
}

// =============================================================================================
Toggle::Toggle (UiContext& c, int paramId, juce::String text, Style s)
    : ParamControl (c, paramId, std::move (text)), style (s)
{
}

void Toggle::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const bool on = isOn();

    if (style == Style::Power)
    {
        const float size = juce::jmin (11.0f, b.getWidth(), b.getHeight());
        const auto dot = b.withSizeKeepingCentre (size, size);
        if (on)
        {
            g.setColour (col::buoy);
            g.fillEllipse (dot);
        }
        else
        {
            g.setColour (col::paper);
            g.fillEllipse (dot);
            g.setColour (hover ? col::buoy : col::ink);
            g.drawEllipse (dot.reduced (0.75f), 1.5f);
        }
        return;
    }

    if (style == Style::Pill)
    {
        const float tw = juce::GlyphArrangement::getStringWidth (uiFont (10.0f, Weight::SemiBold, 0.1f), label.toUpperCase());
        const auto box = b.withSizeKeepingCentre (juce::jmin (b.getWidth(), tw + 14.0f), juce::jmin (b.getHeight(), 20.0f)).reduced (0.5f);
        if (on)
        {
            g.setColour (col::buoy.withAlpha (0.1f));
            g.fillRect (box);
        }
        g.setColour (on ? col::buoy : (hover ? col::ink : col::rule (0.4f)));
        g.drawRect (box, 1.0f);
        g.setColour (on ? col::buoyText : (hover ? col::ink : col::slate));
        g.setFont (uiFont (10.0f, Weight::SemiBold, 0.1f));
        g.drawText (label.toUpperCase(), box, juce::Justification::centred, false);
        return;
    }

    const auto f = frameFor (look, b);
    drawLabelAndValue (g, look, f, label, on ? "On" : "Off", hover ? col::ink : col::slate, on ? col::ink : col::slate);
    dashedRule (g, b.getX(), b.getRight(), f.base, hover ? col::ink : col::rule (0.55f));
}

void Toggle::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m;
        addBasicMenuItems (m);
        m.showMenuAsync (menuOptions (this));
        return;
    }
    flip();
}

std::unique_ptr<juce::AccessibilityHandler> Toggle::createAccessibilityHandler()
{
    struct Switch final : public juce::AccessibilityHandler
    {
        explicit Switch (Toggle& t)
            : juce::AccessibilityHandler (t, juce::AccessibilityRole::toggleButton,
                                          juce::AccessibilityActions().addAction (juce::AccessibilityActionType::press, [&t] { t.flip(); })
                                                                      .addAction (juce::AccessibilityActionType::toggle, [&t] { t.flip(); })),
              toggle (t)
        {
        }

        juce::AccessibleState getCurrentState() const override
        {
            const auto state = juce::AccessibilityHandler::getCurrentState().withCheckable();
            return toggle.isOn() ? state.withChecked() : state;
        }

        Toggle& toggle;
    };
    return std::make_unique<Switch> (*this);
}

// =============================================================================================
struct Segmented::Option final : public juce::Component
{
    Option (Segmented& o, int i) : owner (o), index (i)
    {
        setInterceptsMouseClicks (false, false);
        setTitle (owner.options[i]);
    }

    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override
    {
        struct Radio final : public juce::AccessibilityHandler
        {
            explicit Radio (Option& o)
                : juce::AccessibilityHandler (o, juce::AccessibilityRole::radioButton,
                                              juce::AccessibilityActions().addAction (juce::AccessibilityActionType::press,
                                                                                      [&o] { o.owner.choose (o.index); })),
                  option (o)
            {
            }

            juce::AccessibleState getCurrentState() const override
            {
                const auto state = juce::AccessibilityHandler::getCurrentState().withCheckable();
                return option.owner.selected == option.index ? state.withChecked() : state;
            }

            Option& option;
        };
        return std::make_unique<Radio> (*this);
    }

    Segmented& owner;
    const int index;
};

Segmented::Segmented (juce::StringArray names) : options (std::move (names))
{
    for (int i = 0; i < options.size(); ++i)
    {
        optionParts.push_back (std::make_unique<Option> (*this, i));
        addAndMakeVisible (*optionParts.back());
    }
}

Segmented::~Segmented() = default;

void Segmented::resized()
{
    for (size_t i = 0; i < optionParts.size(); ++i)
        optionParts[i]->setBounds (optionArea ((int) i).getSmallestIntegerContainer());
}

void Segmented::setSelected (int index)
{
    if (index == selected)
        return;
    selected = index;
    repaint();
    for (auto& part : optionParts)
        if (auto* handler = part->getAccessibilityHandler())
            handler->notifyAccessibilityEvent (juce::AccessibilityEvent::valueChanged);
}

void Segmented::choose (int index)
{
    if (! juce::isPositiveAndBelow (index, options.size()))
        return;
    setSelected (index);
    if (onSelect) onSelect (index);
}

std::unique_ptr<juce::AccessibilityHandler> Segmented::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler> (*this, juce::AccessibilityRole::group);
}

juce::Rectangle<float> Segmented::optionArea (int index) const
{
    const auto b = getLocalBounds().toFloat();
    const int n = juce::jmax (1, options.size());
    if (underline && packed)
    {
        const auto f = uiFont (textHeight, Weight::SemiBold, 0.12f);
        float x = b.getX();
        for (int i = 0; i < index; ++i)
            x += juce::GlyphArrangement::getStringWidth (f, options[i].toUpperCase()) + gap;
        return { x, b.getY(), juce::GlyphArrangement::getStringWidth (f, options[index].toUpperCase()), b.getHeight() };
    }
    const float w = b.getWidth() / (float) n;
    return { b.getX() + w * (float) index, b.getY(), w, b.getHeight() };
}

int Segmented::optionAt (juce::Point<float> p) const
{
    for (int i = 0; i < options.size(); ++i)
        if (optionArea (i).expanded (underline && packed ? gap * 0.5f : 0.0f, 0.0f).contains (p))
            return i;
    return -1;
}

void Segmented::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    if (! underline)
    {
        g.setColour (col::ink);
        g.drawRect (b, 1.0f);
    }

    for (int i = 0; i < options.size(); ++i)
    {
        const auto seg = optionArea (i);
        const bool on = i == selected;
        const juce::String text = options[i].toUpperCase();
        if (underline)
        {
            const auto f = uiFont (textHeight, Weight::SemiBold, 0.12f);
            const float tw = juce::GlyphArrangement::getStringWidth (f, text);
            g.setColour (on ? col::ink : (i == hoverIndex ? col::ink.withAlpha (0.8f) : col::slate));
            g.setFont (f);
            g.drawText (text, seg, juce::Justification::centred, false);
            if (on)
            {
                g.setColour (col::accent);
                g.fillRect (juce::Rectangle<float> (tw, 2.0f).withCentre ({ seg.getCentreX(), seg.getBottom() - 1.0f }));
            }
        }
        else
        {
            if (on)
            {
                g.setColour (col::ink);
                g.fillRect (seg);
            }
            else if (i > 0 && i - 1 != selected)
            {
                g.setColour (col::rule (0.4f));
                g.fillRect (seg.getX(), seg.getY() + 4.0f, 1.0f, seg.getHeight() - 8.0f);
            }
            g.setColour (on ? col::paper : (i == hoverIndex ? col::ink : col::slate));
            g.setFont (uiFont (10.0f, Weight::SemiBold, 0.1f));
            g.drawText (text, seg, juce::Justification::centred, false);
        }
    }
}

void Segmented::mouseMove (const juce::MouseEvent& e)
{
    const int i = optionAt (e.position);
    if (i != hoverIndex)
    {
        hoverIndex = i;
        repaint();
    }
}

void Segmented::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (onMenu)
            onMenu();
        else
            passOnMenuClick (*this, e);         // (ASK's NEW / CHANGE used to flip)
        return;
    }
    const int i = optionAt (e.position);
    if (i < 0)
        return;
    choose (i);
}

ChoiceTabs::ChoiceTabs (UiContext& c, int paramId, juce::StringArray shortNames)
    : ParamControl (c, paramId), tabs (std::move (shortNames))
{
    addAndMakeVisible (tabs);
    tabs.setAccessible (false);         // the control itself gives the choice to a screen reader
    tabs.setSelected (juce::roundToInt (current));
    tabs.onSelect = [this] (int i) { setValueNow ((float) i); };
    // A right-click gives the menu every control has (it used to switch the oscillator's type)
    tabs.onMenu = [this]
    {
        juce::PopupMenu m;
        addBasicMenuItems (m);
        m.showMenuAsync (menuOptions (this));
    };
}

// =============================================================================================
FlatButton::FlatButton (const juce::String& text) : juce::Button (text)
{
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
}

// juce::Button takes a press of any mouse button for a click: a right-click on a route's cross
// removed the route. Here a right-click asks for a menu, and the button stays up.
void FlatButton::mouseDown (const juce::MouseEvent& e)
{
    menuPress = e.mods.isPopupMenu();
    if (! menuPress)
        juce::Button::mouseDown (e);
    else if (onMenu)
        onMenu();
    else
        passOnMenuClick (*this, e);
}

void FlatButton::mouseDrag (const juce::MouseEvent& e)
{
    if (! menuPress)
        juce::Button::mouseDrag (e);
}

void FlatButton::mouseUp (const juce::MouseEvent& e)
{
    if (! std::exchange (menuPress, false))
        juce::Button::mouseUp (e);
}

void FlatButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const auto b = getLocalBounds().toFloat();
    const bool enabled = isEnabled();
    juce::Colour c = ! enabled ? col::textFaint : ((highlighted || lit) ? col::ink : col::ink.withAlpha (0.86f));

    if (primary && enabled)
    {
        g.setColour (down ? col::ink.withAlpha (0.85f) : col::ink);
        g.fillRect (b);
        c = col::paper;
    }
    else if (filled || lit)
    {
        if (down || (highlighted && filled))
        {
            g.setColour (col::ink.withAlpha (down ? 0.1f : 0.05f));
            g.fillRect (b);
        }
        g.setColour (lit ? col::accent : (enabled ? col::ink : col::rule (0.35f)));
        g.drawRect (b, lit ? 1.5f : 1.0f);
        if (lit) c = col::buoyText;
    }
    else if (! drawIcon)
    {
        c = ! enabled ? col::textFaint : (highlighted ? col::ink : col::slate);
    }

    if (drawIcon)
        drawIcon (g, b, c);
    else
    {
        g.setColour (c);
        g.setFont (uiFont (textHeight, weight, 0.1f));
        g.drawText (getButtonText().toUpperCase(), b.reduced (6.0f, 0.0f), justification, true);
    }
}

// =============================================================================================
ModChip::ModChip (UiContext& c, int modSource, juce::String chipText)
    : source (modSource), ctx (c), text (chipText.isNotEmpty() ? chipText : modCode (modSource))
{
    setTooltip ("Drag onto any value to modulate it with " + juce::String (cno::modSourceName (modSource)));
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
}

int ModChip::sourceFromDescription (const juce::var& description)
{
    const juce::String s = description.toString();
    if (! s.startsWith ("mod:"))
        return 0;
    const int source = s.substring (4).getIntValue();
    return source > cno::ModSrc::None && source < cno::ModSrc::Count ? source : 0;
}

float ModChip::idealWidth() const
{
    return juce::GlyphArrangement::getStringWidth (monoFont (10.0f, Weight::SemiBold), text) + 12.0f;
}

void ModChip::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    if (tabLook)
    {
        const auto f = uiFont (11.0f, Weight::SemiBold, 0.12f);
        const float tw = juce::GlyphArrangement::getStringWidth (f, text.toUpperCase());
        g.setColour (selected || hover ? col::ink : col::slate);
        g.setFont (f);
        g.drawText (text.toUpperCase(), b, juce::Justification::centred, false);
        if (selected)
        {
            g.setColour (col::buoy);
            g.fillRect (juce::Rectangle<float> (tw, 2.0f).withCentre ({ b.getCentreX(), b.getBottom() - 1.0f }));
        }
        return;
    }

    if (plainLook)
    {
        const bool lit = hover || ctx.draggedSource == source;
        drawLabel (g, text, b, lit ? col::buoyText : col::ink, juce::Justification::centred);
        return;
    }

    // a source that already modulates something is marked in orange
    bool inUse = false;
    const auto& m = ctx.patch().matrix;
    for (int i = 0; i < m.count && ! inUse; ++i)
        inUse = m.c[i].source == source || m.c[i].via == source;

    const bool lit = inUse || selected || ctx.draggedSource == source;
    const auto box = b.reduced (0.5f);
    if (hover)
    {
        g.setColour (col::ink.withAlpha (0.06f));
        g.fillRect (box);
    }
    g.setColour (lit ? col::buoy : (hover ? col::ink : col::rule (0.36f)));
    g.drawRect (box, 1.0f);
    g.setColour (lit ? col::buoyText : col::ink);
    g.setFont (monoFont (10.0f, Weight::SemiBold));
    g.drawFittedText (text, box.getSmallestIntegerContainer().reduced (3, 0), juce::Justification::centred, 1, 0.7f);
}

std::unique_ptr<juce::AccessibilityHandler> ModChip::createAccessibilityHandler()
{
    // A chip with a click (the tabs of the envelope and LFO panels) is a button, selected when its
    // panel shows; the others can only be dragged, which a screen reader cannot do, but they are
    // still named, so that what modulates what can be read.
    struct Chip final : public juce::AccessibilityHandler
    {
        explicit Chip (ModChip& c)
            : juce::AccessibilityHandler (c, c.onClick ? juce::AccessibilityRole::button : juce::AccessibilityRole::staticText,
                                          c.onClick ? juce::AccessibilityActions().addAction (juce::AccessibilityActionType::press,
                                                                                              [&c] { if (c.onClick) c.onClick(); })
                                                    : juce::AccessibilityActions()),
              chip (c)
        {
        }

        juce::String getTitle() const override     { return chip.plainLook ? chip.text : juce::String (cno::modSourceName (chip.source)); }

        juce::String getHelp() const override       { return chip.getTooltip(); }

        juce::AccessibleState getCurrentState() const override
        {
            const auto state = juce::AccessibilityHandler::getCurrentState();
            if (! chip.tabLook)
                return state;
            return chip.selected ? state.withCheckable().withChecked() : state.withCheckable();
        }

        ModChip& chip;
    };
    return std::make_unique<Chip> (*this);
}

// A right-click neither picks the chip (a tab) nor drags it: a right-drag dropped onto a knob used
// to make a route.
void ModChip::mouseDown (const juce::MouseEvent& e)
{
    dragStarted = false;
    menuPress = e.mods.isPopupMenu();
}

void ModChip::mouseDrag (const juce::MouseEvent& e)
{
    if (menuPress || dragStarted || e.getDistanceFromDragStart() < 4)
        return;

    if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor (this))
    {
        dragStarted = true;
        ctx.draggedSource = source;
        container->startDragging ("mod:" + juce::String (source), this,
                                  juce::ScaledImage (createComponentSnapshot (getLocalBounds(), true, 2.0f), 2.0), false, nullptr, &e.source);
    }
}

void ModChip::mouseUp (const juce::MouseEvent&)
{
    ctx.draggedSource = 0;
    const bool menu = std::exchange (menuPress, false);
    if (! dragStarted && ! menu && onClick)
        onClick();
    dragStarted = false;
}

// =============================================================================================
Panel::Panel (UiContext& c, juce::String panelTitle, int powerParam)
    : ctx (c), title (std::move (panelTitle))
{
    if (powerParam >= 0)
    {
        power = std::make_unique<Toggle> (c, powerParam, juce::String(), Toggle::Style::Power);
        power->onValueChange = [this] { repaint(); };
        addAndMakeVisible (*power);
    }
}

int Panel::titleRight() const
{
    float w = juce::GlyphArrangement::getStringWidth (uiFont (11.0f, Weight::SemiBold, 0.14f), title.toUpperCase());
    if (number.isNotEmpty())
        w += juce::GlyphArrangement::getStringWidth (monoFont (10.0f), number) + 10.0f;
    return (power != nullptr ? 20 : 0) + juce::roundToInt (w) + 10;
}

void Panel::resized()
{
    if (power != nullptr)
        power->setBounds (-2, titleTop + (kTitleHeight - 16) / 2, 16, 16);
}

void Panel::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    if (title.isNotEmpty())
        drawHeading (g, number, title, juce::Rectangle<float> (power != nullptr ? 20.0f : 0.0f, (float) titleTop, b.getWidth(), (float) kTitleHeight));
    g.setColour (col::rule (0.2f));
    if (ruleUnderTitle)
        g.fillRect (0.0f, (float) (titleTop + kTitleHeight) - 1.0f, b.getWidth(), 1.0f);
    if (ruleAtBottom)
        g.fillRect (0.0f, b.getBottom() - 1.0f, b.getWidth(), 1.0f);
}

void Panel::paintOverChildren (juce::Graphics& g)
{
    if (power != nullptr && ! power->isOn())
    {
        g.saveState();
        g.excludeClipRegion (power->getBounds());
        g.setColour (col::paper.withAlpha (0.55f));
        g.fillRect (getLocalBounds());
        g.restoreState();
    }
}

void Panel::mouseDown (const juce::MouseEvent& e)
{
    CnoidalProcessor::Module kind;
    int index = 0;
    if (e.mods.isPopupMenu() && shownModule (kind, index))
        showModuleMenu (ctx, *this, kind, index);
}

void showModuleMenu (UiContext& ctx, juce::Component& target, CnoidalProcessor::Module kind, int index)
{
    moduleMenu (ctx, target, kind, index, juce::SystemClipboard::getTextFromClipboard())
        .showMenuAsync (menuOptions (&target).withMousePosition());
}

juce::PopupMenu moduleMenu (UiContext& ctx, juce::Component& target, CnoidalProcessor::Module kind, int index, const juce::String& clip)
{
    using P = CnoidalProcessor;
    const juce::String name = P::moduleName (kind, index);
    P::Module copiedKind = kind;
    int copied = 0;
    const bool any = P::readModuleClip (clip, copiedKind, copied);
    const bool fits = any && copiedKind == kind && (kind != P::Module::Fx || copied == index);

    juce::Component::SafePointer<juce::Component> safe (&target);
    UiContext* context = &ctx;
    juce::PopupMenu m;
    m.addItem ("Copy " + name, [safe, context, kind, index, name]
    {
        if (safe == nullptr) return;
        juce::SystemClipboard::copyTextToClipboard (context->proc.copyModule (kind, index));
        if (context->showMessage)
            context->showMessage ("Copied " + name + ". Right-click another to paste it there.");
    });
    const juce::String paste = ! any ? juce::String ("Paste")
                             : fits  ? "Paste " + P::moduleName (copiedKind, copied) + " into " + name
                                     : "Paste " + P::moduleName (copiedKind, copied) + " (not into " + name + ")";
    m.addItem (paste, fits, false, [safe, context, kind, index, clip]
    {
        if (safe == nullptr) return;
        if (const juce::String error = context->proc.pasteModule (kind, index, clip); error.isNotEmpty() && context->showMessage)
            context->showMessage (error);
    });
    return m;
}

juce::Rectangle<int> Panel::cell (juce::Rectangle<int> row, int index, int count, int span)
{
    const float w = (float) row.getWidth() / (float) juce::jmax (1, count);
    const int x0 = row.getX() + juce::roundToInt (w * (float) index);
    const int x1 = row.getX() + juce::roundToInt (w * (float) (index + span));
    return { x0, row.getY(), x1 - x0, row.getHeight() };
}

} // namespace cnoidal
