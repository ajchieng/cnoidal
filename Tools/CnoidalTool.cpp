// CnoidalTool - development helper. Not part of the product.
//
//   CnoidalTool snapshot <out.png> [--tab 0|1|2] [--browser] [--save] [--scale 1.0] [--preset "Name"] [--silent]
//                                 [--wavetable <osc> [--blank]] [--learn <parameter id>] [--do "click:x,y;..."]
//                                 nothing is shown on screen while it works; --window uses a real window instead
//   CnoidalTool render   <preset name | file.cnopreset> <out.wav> [--seconds 4] [--note 60] [--chord]
//   CnoidalTool presets  <output folder>          write the factory bank
//   CnoidalTool check [--verbose]                 play every factory preset; check its level against the bank's targets
//   CnoidalTool state                             save / restore round trip of every preset
//   CnoidalTool user [--trash]                    saving, listing, stepping, importing and deleting the user's own presets;
//                                                 needs CNOIDAL_USER_DIR set to an empty scratch folder
//   CnoidalTool edits                             undo and redo, MIDI learn and the wavetable editor's model;
//                                                 needs CNOIDAL_USER_DIR set to an empty scratch folder as well
//   CnoidalTool ui                                the editor itself, worked with a scripted mouse and keyboard and with no
//                                                 window on screen; needs CNOIDAL_USER_DIR set to an empty scratch folder
//   CnoidalTool repeat [--preset "Name"]          a render after a reset is the same every time, whatever came before
//   CnoidalTool survey [--category X] [--note N]  measured attack, tail, balance, offset, brightness and pitch per preset
//   CnoidalTool sample <audio file>               what a file loads as: length, rate, root note
//   CnoidalTool icon <out.png>                    draw the application icon
//
// Text to sound (a development prototype; needs the model server from scripts/ai-server.sh):
//   CnoidalTool ask "<description>" [--from "<preset>"] [--out <folder>]
//                                                 one sound from a description: a preset and an audio file
//   CnoidalTool chat [--out <folder>]             the same as a conversation: describe, then "brighter", "less reverb" ...
//   CnoidalTool ask-batch <descriptions file> <out folder>
//                                                 every line of the file (> continues the sound before); timings and a page to listen from
//   CnoidalTool assist-check [--verbose]          the same code checked on prepared replies; needs no model
//   CnoidalTool assist-show reference|grammar|system|describe "<preset>"
//                                                 what the model is given
#include "Assist/SoundCheck.h"
#include "Assist/SoundDesigner.h"
#include "Plugin/Controllers.h"
#include "Plugin/Library.h"
#include "Plugin/Settings.h"
#include "Plugin/PluginProcessor.h"
#include "Plugin/TableDraft.h"
#include "UI/PluginEditor.h"

#include "FactoryPresets.h"
#include "Engine/Fft.h"

#include <functional>
#include <iostream>

#if JUCE_MAC
 #include <objc/message.h>
 #include <objc/runtime.h>
#endif

using namespace cnoidal;

namespace
{

constexpr double kRate = 48000.0;
constexpr int kBlock = 256;

void pump (int ms)
{
    juce::MessageManager::getInstance()->runDispatchLoopUntil (ms);
}

// `snapshot` draws the editor in a real window, and the real mouse pointer may happen to be over
// it. Its movements must not get mixed into the scripted ones (a move in the middle of a
// scripted drag ends the drag), so this process stops listening to the real mouse altogether.
void ignoreTheRealMouse()
{
   #if JUCE_MAC
    using Handler = void* (^) (void*);
    static const Handler withoutTheMouse = ^void* (void* event)
    {
        const auto type = ((unsigned long (*) (void*, SEL)) objc_msgSend) (event, sel_registerName ("type"));
        const bool mouse = (type >= 1 && type <= 9) || type == 22 || (type >= 25 && type <= 27);     // buttons, moves, drags, enter and exit, the wheel
        return mouse ? nullptr : event;
    };
    const unsigned long long everything = ~0ull;
    ((void* (*) (void*, SEL, unsigned long long, Handler)) objc_msgSend) ((void*) objc_getClass ("NSEvent"),
                                                                          sel_registerName ("addLocalMonitorForEventsMatchingMask:handler:"),
                                                                          everything, withoutTheMouse);
   #endif
}

// A window that is not there. The editor believes it is on screen and takes scripted mouse and
// key presses the usual way, but nothing appears on the real screen, and the real mouse and
// keyboard cannot reach it.
struct NoWindow final : public juce::ComponentPeer
{
    NoWindow (juce::Component& c, int flags) : juce::ComponentPeer (c, flags) {}

    using juce::ComponentPeer::localToGlobal;
    using juce::ComponentPeer::globalToLocal;

    void* getNativeHandle() const override                                      { return nullptr; }
    void setVisible (bool) override                                             {}
    void setTitle (const juce::String&) override                                {}
    void setBounds (const juce::Rectangle<int>& b, bool) override               { bounds = b; }
    juce::Rectangle<int> getBounds() const override                             { return bounds; }
    juce::Point<float> localToGlobal (juce::Point<float> p) override            { return p + bounds.getPosition().toFloat(); }
    juce::Point<float> globalToLocal (juce::Point<float> p) override            { return p - bounds.getPosition().toFloat(); }
    void setMinimised (bool) override                                           {}
    bool isMinimised() const override                                           { return false; }
    bool isShowing() const override                                             { return true; }
    void setFullScreen (bool) override                                          {}
    bool isFullScreen() const override                                          { return false; }
    void setIcon (const juce::Image&) override                                  {}
    bool contains (juce::Point<int> p, bool) const override                     { return bounds.withZeroOrigin().contains (p); }
    OptionalBorderSize getFrameSizeIfPresent() const override                   { return {}; }
    juce::BorderSize<int> getFrameSize() const override                         { return {}; }
    bool setAlwaysOnTop (bool) override                                         { return true; }
    void toFront (bool) override                                                {}
    void toBehind (juce::ComponentPeer*) override                               {}
    bool isFocused() const override                                             { return focused; }
    void grabFocus() override                                                   { focused = true; }
    void textInputRequired (juce::Point<int>, juce::TextInputTarget&) override  {}
    void repaint (const juce::Rectangle<int>&) override                         {}
    void performAnyPendingRepaintsNow() override                                {}
    void setAlpha (float) override                                              {}
    juce::StringArray getAvailableRenderingEngines() override                   { return { "None" }; }

    juce::Rectangle<int> bounds;
    bool focused = false;
};

// The editor, put where it can be worked: by default on a window that is not there. A real
// window (realWindow) shows on the screen of whoever is at the machine and can take their
// keyboard, so that is only for when somebody asks to watch.
struct Stage final : public juce::Component
{
    Stage (juce::AudioProcessorEditor& e, bool realWindow) : editor (e), real (realWindow)
    {
        setOpaque (true);
        setBounds (40, 40, editor.getWidth(), editor.getHeight());
        addAndMakeVisible (editor);
        editor.setTopLeftPosition (0, 0);
        if (real)
            ignoreTheRealMouse();
        addToDesktop (0);
        setVisible (true);
    }

    ~Stage() override
    {
        removeFromDesktop();
        removeChildComponent (&editor);
    }

    void paint (juce::Graphics& g) override     { g.fillAll (juce::Colours::black); }

    juce::ComponentPeer* createNewPeer (int flags, void* native) override
    {
        if (real)
            return juce::Component::createNewPeer (flags, native);
        return new NoWindow (*this, flags);
    }

    juce::AudioProcessorEditor& editor;
    const bool real;
};

struct Host
{
    Host()
    {
        proc.setPlayConfigDetails (0, 2, kRate, kBlock);
        proc.prepareToPlay (kRate, kBlock);
    }

    ~Host() { proc.releaseResources(); }

    void noteOn (int note, float velocity = 0.8f)   { pending.addEvent (juce::MidiMessage::noteOn (1, note, velocity), 0); }
    void noteOff (int note)                         { pending.addEvent (juce::MidiMessage::noteOff (1, note), 0); }
    void controller (int number, int value)         { pending.addEvent (juce::MidiMessage::controllerEvent (1, number, value), 0); }

    // Runs `blocks` blocks; appends to `out` when given. Returns the processing time in seconds.
    double run (int blocks, std::vector<float>* outL = nullptr, std::vector<float>* outR = nullptr)
    {
        double seconds = 0.0;
        for (int b = 0; b < blocks; ++b)
        {
            buffer.clear();
            const auto start = juce::Time::getHighResolutionTicks();
            proc.processBlock (buffer, pending);
            seconds += juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - start);
            pending.clear();
            if (outL != nullptr) outL->insert (outL->end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + kBlock);
            if (outR != nullptr) outR->insert (outR->end(), buffer.getReadPointer (1), buffer.getReadPointer (1) + kBlock);
        }
        return seconds;
    }

    bool load (const juce::String& nameOrFile)
    {
        const juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile (nameOrFile);
        juce::String error;
        if (nameOrFile.endsWithIgnoreCase (PresetManager::fileExtension()) && file.existsAsFile())
            error = proc.loadPresetFile (file);
        else
        {
            const int index = proc.presets.indexOf (nameOrFile, {});
            error = index >= 0 ? proc.loadPreset (index) : "No preset called " + nameOrFile;
        }
        if (error.isNotEmpty())
            std::cerr << error << std::endl;
        return error.isEmpty();
    }

    CnoidalProcessor proc;
    juce::AudioBuffer<float> buffer { 2, kBlock };
    juce::MidiBuffer pending;
};

juce::String option (const juce::StringArray& args, const juce::String& name, const juce::String& fallback = {})
{
    const int i = args.indexOf (name);
    return i >= 0 && i + 1 < args.size() ? args[i + 1] : fallback;
}

bool writeAudio (juce::AudioFormat& format, const juce::File& file, const std::vector<float>& l, const std::vector<float>& r)
{
    file.deleteFile();
    file.getParentDirectory().createDirectory();
    auto fileStream = std::make_unique<juce::FileOutputStream> (file);
    if (! fileStream->openedOk())
        return false;
    std::unique_ptr<juce::OutputStream> stream (std::move (fileStream));
    auto writer = format.createWriterFor (stream, juce::AudioFormatWriterOptions()
                                                      .withSampleRate (kRate)
                                                      .withNumChannels (2)
                                                      .withBitsPerSample (24));
    if (writer == nullptr)
        return false;
    const float* channels[2] = { l.data(), r.data() };
    return writer->writeFromFloatArrays (channels, 2, (int) l.size());
}

bool writeWav (const juce::File& file, const std::vector<float>& l, const std::vector<float>& r)
{
    juce::WavAudioFormat wav;
    return writeAudio (wav, file, l, r);
}

struct Level { float peak = 0.0f, rms = 0.0f; bool finite = true; };

Level measure (const std::vector<float>& l, const std::vector<float>& r)
{
    Level v;
    double sum = 0.0;
    for (size_t i = 0; i < l.size(); ++i)
    {
        if (! std::isfinite (l[i]) || ! std::isfinite (r[i])) { v.finite = false; continue; }
        v.peak = juce::jmax (v.peak, std::abs (l[i]), std::abs (r[i]));
        sum += 0.5 * ((double) l[i] * l[i] + (double) r[i] * r[i]);
    }
    v.rms = l.empty() ? 0.0f : (float) std::sqrt (sum / (double) l.size());
    return v;
}

// ---------------------------------------------------------------------------------------------
int snapshot (const juce::StringArray& args)
{
    if (args.size() < 2)
        return 2;

    Host host;
    const juce::String preset = option (args, "--preset");
    if (preset.isNotEmpty())
        host.load (preset);

    std::unique_ptr<juce::AudioProcessorEditor> editor (host.proc.createEditor());
    auto* cnoidal = dynamic_cast<CnoidalEditor*> (editor.get());
    if (cnoidal == nullptr)
        return 1;

    const float scale = option (args, "--scale", "1").getFloatValue();
    editor->setSize (juce::roundToInt ((float) kEditorWidth * scale), juce::roundToInt ((float) kEditorHeight * scale));
    Stage stage (*editor, args.contains ("--window"));

    cnoidal->showTab (option (args, "--tab", "0").getIntValue());
    if (args.contains ("--browser")) cnoidal->showBrowser (true);
    if (args.contains ("--save"))    cnoidal->showSaveDialog (true);
    if (args.contains ("--wavetable")) cnoidal->showWavetableEditor (option (args, "--wavetable", "0").getIntValue(), args.contains ("--blank"));
    if (args.contains ("--learn"))   host.proc.learnController (cno::findParam (option (args, "--learn").toStdString()));

    // play a chord so the scope, meters and modulation rings have something to show
    if (! args.contains ("--silent"))
        for (int note : { 48, 60, 64, 67 })
            host.noteOn (note);

    for (int i = 0; i < 16; ++i)
    {
        host.run (6);
        pump (25);
    }

    // scripted mouse gestures, in base (1280 x 832) coordinates:
    //   click:x,y  rclick:x,y  dclick:x,y  drag:x1,y1,x2,y2  move:x,y  wait:ms  type:text  key:return|escape|undo|redo|left|right  cc:number,value
    if (auto* peer = stage.getPeer())
    {
        const auto send = [&] (juce::Point<float> p, juce::ModifierKeys mods)
        {
            peer->handleMouseEvent (juce::MouseInputSource::InputSourceType::mouse, p * scale, mods, 0.0f, 0.0f, juce::Time::currentTimeMillis());
            pump (30);
        };

        for (const auto& step : juce::StringArray::fromTokens (option (args, "--do"), ";", {}))
        {
            const juce::String verb = step.upToFirstOccurrenceOf (":", false, false).trim();
            const juce::String rest = step.fromFirstOccurrenceOf (":", false, false);
            const auto n = juce::StringArray::fromTokens (rest, ",", {});
            const juce::Point<float> a (n[0].getFloatValue(), n[1].getFloatValue()), b (n[2].getFloatValue(), n[3].getFloatValue());
            const juce::ModifierKeys none, left (juce::ModifierKeys::leftButtonModifier), right (juce::ModifierKeys::rightButtonModifier);

            if (verb == "move")        send (a, none);
            else if (verb == "click")  { send (a, none); send (a, left); send (a, none); }
            else if (verb == "rclick")
            {
                // a right-click opens a menu, and a menu is a real window even when the editor's is not
                if (args.contains ("--window")) { send (a, none); send (a, right); send (a, none); }
                else                            std::cout << "rclick skipped: it would open a real menu on screen (use --window to allow it)" << std::endl;
            }
            else if (verb == "aclick")      // alt-click: keyboard modifiers come from the global state, not from the event
            {
                juce::ModifierKeys::currentModifiers = juce::ModifierKeys (juce::ModifierKeys::altModifier);
                send (a, none); send (a, left); send (a, none);
                juce::ModifierKeys::currentModifiers = juce::ModifierKeys();
            }
            else if (verb == "dclick") { send (a, none); send (a, left); send (a, none); send (a, left); send (a, none); }
            else if (verb == "drag")
            {
                send (a, none);
                send (a, left);
                for (int i = 1; i <= 8; ++i)
                    send (a + (b - a) * ((float) i / 8.0f), left);
                send (b, none);
            }
            else if (verb == "hold")   { send (a, none); send (a, left); for (int i = 1; i <= 8; ++i) send (a + (b - a) * ((float) i / 8.0f), left); }
            else if (verb == "wait")   pump (rest.getIntValue());
            else if (verb == "cc")     host.controller (n[0].getIntValue(), n[1].getIntValue());     // a MIDI controller moves
            else if (verb == "type")
            {
                for (auto c : rest)
                {
                    peer->handleKeyPress (juce::KeyPress ((int) c, juce::ModifierKeys(), c));
                    pump (10);
                }
            }
            else if (verb == "key")
            {
                const int command = juce::ModifierKeys::commandModifier, shift = juce::ModifierKeys::shiftModifier;
                const juce::KeyPress press = rest == "return" ? juce::KeyPress (juce::KeyPress::returnKey)
                                           : rest == "undo"   ? juce::KeyPress ('z', command, 0)
                                           : rest == "redo"   ? juce::KeyPress ('z', command | shift, 0)
                                           : rest == "left"   ? juce::KeyPress (juce::KeyPress::leftKey)
                                           : rest == "right"  ? juce::KeyPress (juce::KeyPress::rightKey)
                                                              : juce::KeyPress (juce::KeyPress::escapeKey);
                peer->handleKeyPress (press);
                pump (30);
            }

            host.run (4);
            pump (60);
        }
    }

    for (int i = 0; i < 8; ++i)
    {
        host.run (6);
        pump (25);
    }

    const juce::Image image = editor->createComponentSnapshot (editor->getLocalBounds(), true, option (args, "--density", "1").getFloatValue());
    const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    out.deleteFile();
    out.getParentDirectory().createDirectory();
    juce::FileOutputStream stream (out);
    const bool ok = stream.openedOk() && juce::PNGImageFormat().writeImageToStream (image, stream);

    // what the wavetable editor is letting the oscillator play (its drawing, built in the background)
    if (args.contains ("--wavetable"))
    {
        const int osc = option (args, "--wavetable", "0").getIntValue();
        if (const auto table = host.proc.previewedTable (osc))
        {
            double sum = 0.0;
            for (const float x : table->sourceData()) sum += std::abs ((double) x);
            std::cout << "listening to \"" << table->name() << "\": " << table->numFrames() << " frame(s), mean level "
                      << juce::String (sum / (double) juce::jmax ((size_t) 1, table->sourceData().size()), 5) << std::endl;
        }
        else
            std::cout << "the oscillator is playing its own table (" << host.proc.patch().osc[juce::jlimit (0, cno::kNumOscs - 1, osc)].table << ")" << std::endl;
    }

    std::cout << (ok ? "wrote " : "could not write ") << out.getFullPathName() << std::endl;
    return ok ? 0 : 1;
}

// Pop-up menus close themselves when the process is not in front, so they cannot be captured
// with `snapshot`. This draws one with the same look-and-feel calls instead.
int menuSample (const juce::StringArray& args)
{
    if (args.size() < 2)
        return 2;

    CnoidalLookAndFeel look;
    struct Entry { const char* text; bool separator, header, active, highlighted, ticked, sub; };
    const Entry entries[] = {
        { "Filter 1 Cutoff", false, true, true, false, false, false },
        { "Reset to 2.00 kHz", false, false, true, false, false, false },
        { "Enter value...", false, false, true, true, false, false },
        { "", true, false, true, false, false, false },
        { "Add modulation", false, false, true, false, false, true },
        { "LFO 1   +25%", false, false, true, false, true, true },
        { "Not available", false, false, false, false, false, false } };

    int width = 0, total = 2 * look.getPopupMenuBorderSize();
    std::vector<int> heights;
    for (const auto& e : entries)
    {
        int w = 0, h = 0;
        look.getIdealPopupMenuItemSize (e.text, e.separator, 22, w, h);
        if (e.header) h = 22;
        width = juce::jmax (width, w);
        heights.push_back (h);
        total += h;
    }

    juce::Image image (juce::Image::ARGB, (width + 40) * 2, (total + 40) * 2, true);
    {
        juce::Graphics g (image);
        g.addTransform (juce::AffineTransform::scale (2.0f));
        g.fillAll (col::bg);
        g.setOrigin (20, 20);
        {
            juce::Graphics::ScopedSaveState state (g);
            g.reduceClipRegion (0, 0, width, total);
            look.drawPopupMenuBackground (g, width, total);
        }
        int y = look.getPopupMenuBorderSize();
        for (size_t i = 0; i < heights.size(); ++i)
        {
            const auto& e = entries[i];
            const juce::Rectangle<int> area (0, y, width, heights[i]);
            if (e.header) look.drawPopupMenuSectionHeader (g, area, e.text);
            else          look.drawPopupMenuItem (g, area, e.separator, e.active, e.highlighted, e.ticked, e.sub, e.text, {}, nullptr, nullptr);
            y += heights[i];
        }
        g.setOrigin (0, total + 4);
        look.drawTooltip (g, "Drag onto a knob to modulate it with LFO 1", 280, 24);
    }

    const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    out.deleteFile();
    juce::FileOutputStream stream (out);
    return stream.openedOk() && juce::PNGImageFormat().writeImageToStream (image, stream) ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------
int render (const juce::StringArray& args)
{
    if (args.size() < 3)
        return 2;

    Host host;
    if (! host.load (args[1]))
        return 1;

    const double seconds = option (args, "--seconds", "4").getDoubleValue();
    const int note = option (args, "--note", "60").getIntValue();
    const bool chord = args.contains ("--chord");
    std::vector<float> l, r;

    host.run (8);
    host.noteOn (note);
    if (chord) { host.noteOn (note + 4); host.noteOn (note + 7); host.noteOn (note + 12); }
    host.run ((int) (seconds * 0.6 * kRate / kBlock), &l, &r);
    host.noteOff (note);
    if (chord) { host.noteOff (note + 4); host.noteOff (note + 7); host.noteOff (note + 12); }
    host.run ((int) (seconds * 0.4 * kRate / kBlock), &l, &r);

    const Level level = measure (l, r);
    const bool ok = writeWav (juce::File::getCurrentWorkingDirectory().getChildFile (args[2]), l, r);
    std::cout << args[1] << ": peak " << juce::Decibels::gainToDecibels (level.peak) << " dB, rms "
              << juce::Decibels::gainToDecibels (level.rms) << " dB" << (ok ? "" : "  (could not write the file)") << std::endl;
    return ok ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------
// Level targets for the factory bank: the loudest 400 ms of a typical phrase sits at
// kTargetLoudness (RMS, dBFS) unless that would put its peaks above kTargetPeak.
constexpr float kTargetLoudness = -17.0f;
constexpr float kTargetPeak = -3.0f;

// How loud a preset is when it is played the way its category usually is.
struct Audition { float peak = 0.0f, rms = 0.0f, loud = 0.0f; double load = 0.0; bool finite = true; };

// A preset is played three times and the loudest take counts. Each take starts from a reset (so
// the result is repeatable), at a different point of the free-running LFOs and a few keys away
// from the last, which covers sounds whose level moves slowly or changes across the keyboard.
// `held` (seconds) holds the notes longer than the category's usual phrase, for a sound that is
// known to take that long to reach its level; 0 is the phrase the factory bank is levelled with.
Audition audition (Host& host, const juce::String& category, double held = 0.0)
{
    const bool low = category == "Bass" || category == "Drums";
    const bool mono = low || category == "Lead" || category == "FX";
    const bool sustained = category == "Pad" || category == "Strings" || category == "Texture" || category == "Vocal" || category == "Brass"
                        || category == "Arp" || category == "Sequence" || category == "FX" || held > 0.0;
    const int root = low ? 36 : (category == "Lead" || category == "Bells" || category == "Pluck" ? 60 : 48);
    const int phrase = (int) ((sustained ? juce::jmax (6.0, held * 1.5) : 0.5) * kRate / kBlock);   // two thirds of it held
    const int repeats = sustained ? 1 : 4;
    const int transpose[3] = { 0, 5, -4 };
    const size_t window = (size_t) (0.4 * kRate);

    Audition a;
    double time = 0.0, played = 0.0;

    for (int take = 0; take < 3; ++take)
    {
        const int base = root + transpose[take];
        const std::vector<int> notes = mono ? std::vector<int> { base } : std::vector<int> { base, base + 7, base + 12, base + 16 };

        host.proc.reset();
        host.run (8 + take * (int) (5.3 * kRate / kBlock));

        std::vector<float> l, r;
        for (int rep = 0; rep < repeats; ++rep)
        {
            for (int n : notes) host.noteOn (n, 0.8f);
            time += host.run (phrase * 2 / 3, &l, &r);
            for (int n : notes) host.noteOff (n);
            time += host.run (phrase / 3, &l, &r);
        }
        time += host.run ((int) (1.0 * kRate / kBlock), &l, &r);
        played += (double) l.size() / kRate;

        const Level level = measure (l, r);
        a.peak = juce::jmax (a.peak, level.peak);
        a.rms = juce::jmax (a.rms, level.rms);
        a.finite = a.finite && level.finite;

        // loudness: the level of the loudest 400 ms
        double best = 0.0;
        for (size_t start = 0; start + window <= l.size(); start += window / 4)
        {
            double sum = 0.0;
            for (size_t i = start; i < start + window; ++i)
                sum += 0.5 * ((double) l[i] * l[i] + (double) r[i] * r[i]);
            best = juce::jmax (best, sum / (double) window);
        }
        a.loud = juce::jmax (a.loud, (float) std::sqrt (best));
    }

    a.load = time / played;
    return a;
}

int writePresets (const juce::StringArray& args)
{
    if (args.size() < 2)
        return 2;
    const juce::File folder = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    folder.createDirectory();
    for (const auto& old : folder.findChildFiles (juce::File::findFiles, false, "*" + PresetManager::fileExtension()))
        old.deleteFile();

    Host host;
    const auto bank = buildFactoryPresets();
    const float targetLoud = juce::Decibels::decibelsToGain (kTargetLoudness);
    const float targetPeak = juce::Decibels::decibelsToGain (kTargetPeak);
    int written = 0;

    for (const auto& preset : bank)
    {
        juce::var data = preset.patch.toVar (preset.values.v);
        juce::String error = host.proc.applyState (data, true);
        if (error.isNotEmpty())
        {
            std::cerr << preset.patch.name << ": " << error << std::endl;
            return 1;
        }

        // Bring every preset to about the same level with its master volume. The master gain is
        // the last thing before the limiter, so one measurement at 0 dB with the limiter off
        // tells exactly how much gain the sound needs: enough to reach the loudness target, but
        // never so much that its peaks pass the peak target.
        host.proc.setValue (cno::pid::MasterVolume, 0.0f);
        host.proc.setValue (cno::pid::LimiterOn, 0.0f);
        const Audition a = audition (host, preset.patch.category);

        if (! a.finite || a.loud < 1.0e-4f)
        {
            std::cerr << preset.patch.name << ": " << (a.finite ? "silent" : "not finite") << std::endl;
            return 1;
        }

        const float wanted = juce::Decibels::gainToDecibels (juce::jmin (targetLoud / a.loud, targetPeak / a.peak));
        const float master = juce::jlimit (-24.0f, cno::paramInfo (cno::pid::MasterVolume).max, wanted);

        cno::ParamValues values = preset.values;
        values[cno::pid::MasterVolume] = std::round (master * 10.0f) / 10.0f;
        data = preset.patch.toVar (values.v);

        const juce::String fileName = PresetManager::legalName (preset.patch.category + " - " + preset.patch.name) + PresetManager::fileExtension();
        if (! folder.getChildFile (fileName).replaceWithText (juce::JSON::toString (data, false)))
        {
            std::cerr << "could not write " << fileName << std::endl;
            return 1;
        }
        ++written;
        std::cout << juce::String (preset.patch.category).paddedRight (' ', 10) << juce::String (preset.patch.name).paddedRight (' ', 26)
                  << " master " << juce::String (values[cno::pid::MasterVolume], 1).paddedLeft (' ', 6)
                  << (wanted > master + 0.05f ? " (wanted " + juce::String (wanted, 1) + ")" : juce::String()).paddedRight (' ', 15)
                  << " loud " << juce::String (juce::Decibels::gainToDecibels (a.loud) + master, 1).paddedLeft (' ', 6)
                  << "  peak " << juce::String (juce::Decibels::gainToDecibels (a.peak) + master, 1).paddedLeft (' ', 6)
                  << "  cpu " << juce::String (a.load * 100.0, 1).paddedLeft (' ', 5) << "%" << std::endl;
    }

    std::cout << written << " presets written to " << folder.getFullPathName() << std::endl;
    return 0;
}

// Plays every factory preset as it ships and checks its level against the bank's targets.
int check (const juce::StringArray& args)
{
    const bool verbose = args.contains ("--verbose");
    Host host;
    const auto& list = host.proc.presets.presets();
    int problems = 0, tested = 0;
    double worst = 0.0;
    juce::String worstName;
    float quietest = 100.0f, loudest = -100.0f;

    for (int i = 0; i < list.size(); ++i)
    {
        const auto& info = list.getReference (i);
        if (! info.factory)
            continue;
        const juce::String error = host.proc.loadPreset (i);
        if (error.isNotEmpty())
        {
            std::cout << "FAIL " << info.name << ": " << error << std::endl;
            ++problems;
            continue;
        }

        ++tested;
        const Audition a = audition (host, info.category);
        const float loud = juce::Decibels::gainToDecibels (a.loud), peak = juce::Decibels::gainToDecibels (a.peak);

        // how much more gain the preset could take before it reaches one of the two targets
        const float room = juce::jmin (kTargetLoudness - loud, kTargetPeak - peak);
        const bool bad = ! a.finite || a.loud < 1.0e-4f || room > 1.0f || room < -0.5f;
        if (bad) ++problems;
        if (a.load > worst) { worst = a.load; worstName = info.name; }
        quietest = juce::jmin (quietest, -room);
        loudest = juce::jmax (loudest, -room);
        if (bad || (verbose && std::abs (room) > 0.25f))
            std::cout << (bad ? "FAIL " : "note ") << info.category << " / " << info.name << ": loudness " << loud << " dB, peak " << peak << " dB"
                      << (a.finite ? "" : ", not finite") << std::endl;
    }

    std::cout << tested << " factory presets, " << problems << " problems. Level against the target: " << quietest << " to " << loudest
              << " dB. Heaviest: " << worstName << " at " << worst * 100.0 << "% of one core." << std::endl;
    return problems == 0 && tested > 0 ? 0 : 1;
}

// Renders every preset, plays a different one, then renders the first again: after a reset the
// two renders have to be the same sample for sample, whatever was played in between.
int repeatable (const juce::StringArray& args)
{
    Host host;
    const auto& list = host.proc.presets.presets();
    const juce::String only = option (args, "--preset");
    int problems = 0, tested = 0;

    auto render = [&host] (std::vector<float>& l, std::vector<float>& r)
    {
        host.proc.reset();
        host.run (8);
        for (int n : { 48, 55, 60, 64 }) host.noteOn (n, 0.8f);
        host.run ((int) (1.2 * kRate / kBlock), &l, &r);
        for (int n : { 48, 55, 60, 64 }) host.noteOff (n);
        host.run ((int) (0.6 * kRate / kBlock), &l, &r);
    };

    for (int i = 0; i < list.size(); ++i)
    {
        const auto& info = list.getReference (i);
        if (! info.factory || (only.isNotEmpty() && info.name != only))
            continue;

        std::vector<float> l1, r1, l2, r2, scratchL, scratchR;
        if (host.proc.loadPreset (i).isNotEmpty()) { ++problems; continue; }
        render (l1, r1);

        if (host.proc.loadPreset ((i + 7) % list.size()).isNotEmpty()) { ++problems; continue; }
        for (int n : { 41, 53, 65 }) host.noteOn (n, 1.0f);
        host.run ((int) (0.4 * kRate / kBlock), &scratchL, &scratchR);          // left sounding on purpose

        if (host.proc.loadPreset (i).isNotEmpty()) { ++problems; continue; }
        render (l2, r2);

        float peak = 0.0f, worst = 0.0f;
        size_t where = 0;
        for (size_t k = 0; k < l1.size(); ++k)
        {
            peak = juce::jmax (peak, std::abs (l1[k]), std::abs (r1[k]));
            const float d = juce::jmax (std::abs (l1[k] - l2[k]), std::abs (r1[k] - r2[k]));
            if (d > worst) { worst = d; where = k; }
        }

        ++tested;
        if (worst > 1.0e-5f * juce::jmax (peak, 1.0e-3f))
        {
            ++problems;
            std::cout << "FAIL " << info.category << " / " << info.name << ": differs by " << juce::Decibels::gainToDecibels (worst / juce::jmax (peak, 1.0e-6f))
                      << " dB of its peak, first at " << juce::String ((double) where / kRate, 3) << " s" << std::endl;
        }
    }

    std::cout << tested << " presets rendered twice, " << problems << " not repeatable." << std::endl;
    return problems == 0 && tested > 0 ? 0 : 1;
}

// What one held note of the sound now loaded measures as: how fast it speaks, how long it rings,
// its balance and offset, where its energy sits and whether it is in tune. The note and its
// length follow the category (a bass is played low, a pad is held), unless a note is given.
struct Measured
{
    int root = 60;
    double hold = 1.0, speak = 0.0, tail = 0.0, balance = 0.0, dc = 0.0, centre = 0.0, offset = 0.0, clarity = 0.0, rms = 0.0;
};

Measured measureNote (Host& host, const juce::String& c, int noteOption)
{
    const bool low = c == "Bass" || c == "Drums";
    const bool sustained = c == "Pad" || c == "Strings" || c == "Texture" || c == "Vocal" || c == "Brass" || c == "Arp" || c == "Sequence" || c == "FX";
    const int root = noteOption >= 0 ? noteOption : (low ? 36 : (c == "Lead" || c == "Bells" || c == "Pluck" ? 60 : 48));
    const double hold = sustained ? 4.0 : 1.0;

    std::vector<float> l, r;
    host.proc.reset();
    host.run (8);
    host.noteOn (root, 0.8f);
    host.run ((int) (hold * kRate / kBlock), &l, &r);
    host.noteOff (root);
    const size_t held = l.size();

    auto rmsOf = [&l, &r] (size_t from, size_t to)
    {
        double sum = 0.0;
        for (size_t k = from; k < to; ++k) sum += 0.5 * ((double) l[k] * l[k] + (double) r[k] * r[k]);
        return to > from ? std::sqrt (sum / (double) (to - from)) : 0.0;
    };

    // how fast it speaks: when the 10 ms level first reaches half of the loudest 10 ms
    const size_t frame = (size_t) (0.010 * kRate), hop = frame / 2;
    double loudest = 0.0;
    for (size_t k = 0; k + frame <= held; k += hop) loudest = juce::jmax (loudest, rmsOf (k, k + frame));
    double speak = hold;
    for (size_t k = 0; k + frame <= held; k += hop)
        if (rmsOf (k, k + frame) >= 0.5 * loudest) { speak = (double) k / kRate; break; }

    // how long it rings after the key is let go (down to -60 dB of its loudest moment)
    double tail = 0.0;
    const size_t chunk = (size_t) (0.05 * kRate);
    for (int step = 0; step < 300; ++step)                                    // at most 15 s
    {
        const size_t before = l.size();
        host.run ((int) (0.05 * kRate / kBlock) + 1, &l, &r);
        if (rmsOf (before, l.size()) > 0.001 * loudest)
            tail = (double) (l.size() - held) / kRate;
        else if ((double) (l.size() - held) / kRate > tail + 1.0)
            break;
    }
    juce::ignoreUnused (chunk);

    // balance and offset over the held part
    double sl = 0.0, sr2 = 0.0, mean = 0.0;
    for (size_t k = 0; k < held; ++k) { sl += (double) l[k] * l[k]; sr2 += (double) r[k] * r[k]; mean += 0.5 * (l[k] + r[k]); }
    const double rms = std::sqrt (0.5 * (sl + sr2) / (double) held);
    const double balance = 10.0 * std::log10 ((sl + 1.0e-20) / (sr2 + 1.0e-20));
    const double dc = std::abs (mean / (double) held) / juce::jmax (rms, 1.0e-9);

    // where the energy sits
    const int N = 8192;
    std::vector<std::complex<double>> bins ((size_t) N);
    double weighted = 0.0, total = 0.0;
    for (size_t start = 0; start + (size_t) N <= held; start += (size_t) N / 2)
    {
        for (int k = 0; k < N; ++k)
            bins[(size_t) k] = 0.5 * (l[start + (size_t) k] + r[start + (size_t) k]) * (0.5 - 0.5 * std::cos (2.0 * cno::kPi * k / N));
        cno::fft (bins.data(), N, false);
        for (int k = 1; k < N / 2; ++k)
        {
            const double power = std::norm (bins[(size_t) k]);
            weighted += power * k * kRate / N;
            total += power;
        }
    }
    const double centre = total > 0.0 ? weighted / total : 0.0;

    // pitch: the strongest repeat in the autocorrelation of a slice from the middle of the note
    const int M = 16384;
    double offset = 0.0, clarity = 0.0;
    const size_t from = juce::jmin ((size_t) (0.3 * hold * kRate), held > (size_t) M ? held - (size_t) M : (size_t) 0);
    if (from + (size_t) M <= held)
    {
        std::vector<std::complex<double>> acf ((size_t) M * 2);
        for (int k = 0; k < M; ++k) acf[(size_t) k] = 0.5 * (l[from + (size_t) k] + r[from + (size_t) k]);
        cno::fft (acf.data(), M * 2, false);
        for (auto& v : acf) v = std::norm (v);
        cno::fft (acf.data(), M * 2, true);

        const int minLag = (int) (kRate / 4000.0), maxLag = (int) (kRate / 25.0);
        int lag = minLag;
        while (lag < maxLag && acf[(size_t) lag].real() > 0.0) ++lag;        // past the first lobe
        double best = 0.0;
        for (int k = lag; k < maxLag; ++k) best = juce::jmax (best, acf[(size_t) k].real() / (1.0 - (double) k / M));
        int found = 0;
        for (int k = lag + 1; k < maxLag - 1 && found == 0; ++k)
        {
            const double v = acf[(size_t) k].real() / (1.0 - (double) k / M);
            if (v >= 0.92 * best && v >= acf[(size_t) k - 1].real() / (1.0 - (double) (k - 1) / M)
                                 && v >= acf[(size_t) k + 1].real() / (1.0 - (double) (k + 1) / M))
                found = k;
        }
        if (found > 0 && acf[0].real() > 0.0)
        {
            const double y0 = acf[(size_t) found - 1].real(), y1 = acf[(size_t) found].real(), y2 = acf[(size_t) found + 1].real();
            const double shift = (y0 - 2.0 * y1 + y2) != 0.0 ? 0.5 * (y0 - y2) / (y0 - 2.0 * y1 + y2) : 0.0;
            const double freq = kRate / ((double) found + shift);
            offset = 12.0 * std::log2 (freq / (440.0 * std::exp2 ((root - 69) / 12.0)));
            clarity = best / acf[0].real();
        }
    }

    Measured m;
    m.root = root; m.hold = hold; m.speak = speak; m.tail = tail; m.balance = balance; m.dc = dc;
    m.centre = centre; m.offset = offset; m.clarity = clarity; m.rms = rms;
    return m;
}

// Plays one note of every preset and prints what can be measured about it: how fast it speaks,
// how long it rings, where its energy sits, how it sits between the speakers, whether it is in
// tune. A stand-in for a listening pass; the columns are read by a person.
int survey (const juce::StringArray& args)
{
    Host host;
    const auto& list = host.proc.presets.presets();
    const juce::String only = option (args, "--category");
    const int noteOption = option (args, "--note", "-1").getIntValue();

    std::cout << "category  name                        speak ms  tail s   L-R dB    dc   centre Hz   pitch st  clear   rms dB" << std::endl;

    for (int i = 0; i < list.size(); ++i)
    {
        const auto& info = list.getReference (i);
        if (! info.factory || (only.isNotEmpty() && info.category != only))
            continue;
        if (host.proc.loadPreset (i).isNotEmpty())
            return 1;

        const Measured m = measureNote (host, info.category, noteOption);

        std::cout << info.category.paddedRight (' ', 10) << info.name.paddedRight (' ', 26)
                  << juce::String (m.speak * 1000.0, 0).paddedLeft (' ', 9)
                  << (m.tail >= 14.9 ? juce::String (">15") : juce::String (m.tail, 1)).paddedLeft (' ', 8)
                  << juce::String (m.balance, 1).paddedLeft (' ', 9)
                  << juce::String (m.dc, 3).paddedLeft (' ', 7)
                  << juce::String (m.centre, 0).paddedLeft (' ', 11)
                  << juce::String (m.offset, 2).paddedLeft (' ', 10)
                  << juce::String (m.clarity, 2).paddedLeft (' ', 7)
                  << juce::String (juce::Decibels::gainToDecibels ((float) m.rms), 1).paddedLeft (' ', 9) << std::endl;
    }
    return 0;
}

// Draws the application icon (the logo on a dark rounded tile) as a 1024 x 1024 PNG.
int appIcon (const juce::StringArray& args)
{
    if (args.size() < 2)
        return 2;

    const int size = 1024;
    juce::Image image (juce::Image::ARGB, size, size, true);
    {
        juce::Graphics g (image);
        const auto tile = juce::Rectangle<float> (0.0f, 0.0f, (float) size, (float) size).reduced (100.0f);       // the margin macOS icons keep
        juce::Path shape;
        shape.addRoundedRectangle (tile, tile.getWidth() * 0.225f);

        g.setGradientFill (juce::ColourGradient (col::controlHi, tile.getCentreX(), tile.getY(),
                                                 col::bg.darker (0.35f), tile.getCentreX(), tile.getBottom(), false));
        g.fillPath (shape);

        g.saveState();
        g.reduceClipRegion (shape);
        g.setGradientFill (juce::ColourGradient (col::accent.withAlpha (0.20f), tile.getCentreX(), tile.getCentreY() + 40.0f,
                                                 col::accent.withAlpha (0.0f), tile.getCentreX(), tile.getY(), true));
        g.fillRect (tile);
        g.restoreState();

        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.strokePath (shape, juce::PathStrokeType (3.0f));

        // the mark, as in the header: one crest of a cnoidal wave, sech^2 (x)
        const auto a = tile.reduced (tile.getWidth() * 0.16f, tile.getHeight() * 0.28f);
        juce::Path wave;
        const int steps = 160;
        for (int i = 0; i <= steps; ++i)
        {
            const float t = (float) i / (float) steps;
            const float sech = 1.0f / std::cosh ((t - 0.5f) * 7.0f);
            const float px = a.getX() + t * a.getWidth(), py = a.getBottom() - sech * sech * a.getHeight();
            if (i == 0) wave.startNewSubPath (px, py); else wave.lineTo (px, py);
        }
        const juce::PathStrokeType stroke (46.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        g.setColour (col::accent.withAlpha (0.22f));
        g.strokePath (wave, juce::PathStrokeType (96.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (col::accent.brighter (0.5f), a.getCentreX(), a.getY(), col::accent, a.getCentreX(), a.getBottom(), false));
        g.strokePath (wave, stroke);
    }

    const juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    file.getParentDirectory().createDirectory();
    file.deleteFile();
    juce::FileOutputStream out (file);
    const bool ok = out.openedOk() && juce::PNGImageFormat().writeImageToStream (image, out);
    std::cout << (ok ? "wrote " : "could not write ") << file.getFullPathName() << std::endl;
    return ok ? 0 : 1;
}

// Saves the state of every preset, restores it into a second instance and compares the sound.
int stateRoundTrip (const juce::StringArray&)
{
    Host a, b;
    const auto& list = a.proc.presets.presets();
    int problems = 0, tested = 0;

    for (int i = 0; i < list.size(); ++i)
    {
        if (! list.getReference (i).factory)
            continue;
        if (a.proc.loadPreset (i).isNotEmpty()) { ++problems; continue; }

        juce::MemoryBlock state;
        a.proc.getStateInformation (state);
        b.proc.setStateInformation (state.getData(), (int) state.getSize());

        bool same = b.proc.currentPatchName() == a.proc.currentPatchName();
        for (int p = 0; p < cno::kNumParams && same; ++p)
            same = std::abs (a.proc.param (p).getValue() - b.proc.param (p).getValue()) < 1.0e-6f;

        const Patch pa = a.proc.patch(), pb = b.proc.patch();
        same = same && pa.matrix.count == pb.matrix.count && std::memcmp (pa.fxOrder.slot, pb.fxOrder.slot, sizeof (pa.fxOrder.slot)) == 0;
        for (int m = 0; m < pa.matrix.count && same; ++m)
            same = pa.matrix.c[m].source == pb.matrix.c[m].source && pa.matrix.c[m].dest == pb.matrix.c[m].dest
                && std::abs (pa.matrix.c[m].amount - pb.matrix.c[m].amount) < 1.0e-6f && pa.matrix.c[m].via == pb.matrix.c[m].via
                && pa.matrix.c[m].bipolar == pb.matrix.c[m].bipolar;
        for (int o = 0; o < cno::kNumOscs && same; ++o)
            same = pa.osc[o].table == pb.osc[o].table && pa.osc[o].sample == pb.osc[o].sample;
        for (int l = 0; l < cno::kNumLfos && same; ++l)
            same = pa.lfos.shape[l].numPoints == pb.lfos.shape[l].numPoints;

        ++tested;
        if (! same)
        {
            ++problems;
            std::cout << "FAIL " << list.getReference (i).name << ": the restored state differs" << std::endl;
        }
    }

    std::cout << tested << " presets round-tripped through the saved state, " << problems << " problems." << std::endl;
    return problems == 0 && tested > 0 ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------
// What does this audio file load as? Prints its length, rate and root note, as a sample.
int sampleInfo (const juce::StringArray& args)
{
    if (args.size() < 2)
        return 2;
    const juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    juce::String error;
    const auto sample = Library::instance().sampleFromFile (file, error);
    if (sample == nullptr)
    {
        std::cout << "not loaded: " << error << std::endl;
        return 1;
    }
    std::cout << file.getFileName() << ": " << sample->numFrames << " frames at " << sample->sampleRate << " Hz ("
              << juce::String ((double) sample->numFrames / sample->sampleRate, 2) << " s), root note " << sample->rootNote
              << (sample->loopable ? ", loops" : ", one shot") << std::endl;
    return 0;
}

// ---------------------------------------------------------------------------------------------
// The user's own presets: everything the SAVE dialog, the browser and the preset arrows rely on.
int userPresets (const juce::StringArray& args)
{
    const juce::String rootPath = juce::SystemStats::getEnvironmentVariable ("CNOIDAL_USER_DIR", {});
    if (rootPath.isEmpty() || Library::userRoot() != juce::File (rootPath))
    {
        std::cout << "Set CNOIDAL_USER_DIR to an empty scratch folder first: this test writes and deletes presets." << std::endl;
        return 2;
    }
    const juce::File root (rootPath);
    if (root.getNumberOfChildFiles (juce::File::findFilesAndDirectories) > 0)
    {
        std::cout << rootPath << " is not empty; refusing to use it." << std::endl;
        return 2;
    }

    int problems = 0, checks = 0;
    const auto expect = [&] (bool ok, const juce::String& what)
    {
        ++checks;
        if (! ok)
        {
            ++problems;
            std::cout << "FAIL " << what << std::endl;
        }
    };

    Host host;
    auto& proc = host.proc;
    const int factoryCount = proc.presets.presets().size();
    expect (factoryCount > 100, "the factory bank is there");

    // ---- a changed factory sound saved under its own name: both are listed, and can be told apart
    const int original = proc.presets.indexOf ("Wobble Bass", "Bass");
    expect (original >= 0, "the factory preset to start from exists");
    expect (proc.loadPreset (original).isEmpty(), "it loads");
    expect (proc.currentPresetIndex() == original && ! proc.isModified(), "a loaded preset is the current one and not modified");

    proc.setValue (cno::pid::MasterTune, 37.0f);
    proc.setMacroName (0, "TESTED");
    pump (50);
    expect (proc.isModified(), "changing a control marks the sound as modified");
    expect (proc.saveUserPreset ("Wobble Bass", "Bass", "Tester").isEmpty(), "saving works");
    const juce::File saved = Library::presetDir().getChildFile ("Bass").getChildFile ("Wobble Bass.cnopreset");
    expect (saved.existsAsFile(), "the file is where the dialog said it would be");
    expect (proc.presets.presets().size() == factoryCount + 1, "the list has one more entry");
    expect (! proc.isModified(), "a saved sound is no longer modified");

    const int mine = proc.currentPresetIndex();
    expect (mine == original + 1, "the user's copy is listed right after the factory original");
    expect (juce::isPositiveAndBelow (mine, proc.presets.presets().size()) && ! proc.presets.presets().getReference (mine).factory,
            "the current preset is the user's copy");

    // ---- the arrows walk through the whole list once, duplicates included
    {
        const int n = proc.presets.presets().size();
        proc.loadPreset (0);
        juce::Array<int> seen;
        for (int i = 0; i < n; ++i)
        {
            seen.addIfNotAlreadyThere (proc.currentPresetIndex());
            proc.stepPreset (1);
        }
        expect (seen.size() == n && proc.currentPresetIndex() == 0, "stepping forwards visits every preset once and comes round");
        seen.clear();
        for (int i = 0; i < n; ++i)
        {
            seen.addIfNotAlreadyThere (proc.currentPresetIndex());
            proc.stepPreset (-1);
        }
        expect (seen.size() == n && proc.currentPresetIndex() == 0, "stepping backwards does the same");
    }

    // ---- the two sounds are really different, and each comes back as it was
    expect (proc.loadPreset (original).isEmpty() && std::abs (proc.value (cno::pid::MasterTune)) < 1.0e-3f, "the factory original is untouched");
    expect (proc.loadPreset (mine).isEmpty() && std::abs (proc.value (cno::pid::MasterTune) - 37.0f) < 1.0e-3f, "the user's copy has the change");
    expect (proc.patch().macroName[0] == "TESTED" && proc.patch().author == "Tester", "and its macro name and author");

    // ---- a session saved with the user's copy comes back pointing at the user's copy
    {
        juce::MemoryBlock state;
        proc.getStateInformation (state);
        Host other;
        other.proc.setStateInformation (state.getData(), (int) state.getSize());
        expect (other.proc.currentPresetIndex() == mine, "a restored session knows the sound was the user's copy");
        expect (std::abs (other.proc.value (cno::pid::MasterTune) - 37.0f) < 1.0e-3f, "and has its settings");
    }

    // ---- MPE belongs to the player's set-up: presets leave it alone, sessions keep it
    {
        proc.setValue (cno::pid::MpeOn, 1.0f);
        proc.setValue (cno::pid::MpeBend, 24.0f);
        proc.loadPreset (original);
        proc.stepPreset (1);
        proc.initPatch();
        pump (20);
        expect (proc.value (cno::pid::MpeOn) > 0.5f && std::abs (proc.value (cno::pid::MpeBend) - 24.0f) < 0.5f,
                "MPE stays on through preset changes and New sound");

        juce::MemoryBlock state;
        proc.getStateInformation (state);
        Host other;
        other.proc.setStateInformation (state.getData(), (int) state.getSize());
        expect (other.proc.value (cno::pid::MpeOn) > 0.5f && std::abs (other.proc.value (cno::pid::MpeBend) - 24.0f) < 0.5f,
                "and a saved session brings it back");
        proc.setValue (cno::pid::MpeOn, 0.0f);
        proc.setValue (cno::pid::MpeBend, 48.0f);
        proc.loadPreset (mine);
    }

    // ---- saving again replaces, it does not add
    proc.setValue (cno::pid::MasterTune, -12.0f);
    expect (proc.saveUserPreset ("Wobble Bass", "Bass", "Tester").isEmpty(), "saving over it works");
    expect (proc.presets.presets().size() == factoryCount + 1, "and does not add a second copy");
    proc.loadPreset (original);
    proc.loadPreset (proc.presets.indexOf ("Wobble Bass", "Bass", true));
    expect (std::abs (proc.value (cno::pid::MasterTune) + 12.0f) < 1.0e-3f, "the replaced preset has the newer setting");

    // ---- a new category, and a name with characters a file name cannot have
    expect (proc.saveUserPreset ("  Night / Drive: 2?  ", "My Sounds", "").isEmpty(), "an awkward name is accepted");
    const juce::String cleaned = proc.currentPatchName();
    expect (cleaned == "Night Drive 2", "and cleaned up (" + cleaned + ")");
    expect (Library::presetDir().getChildFile ("My Sounds").getChildFile (cleaned + ".cnopreset").existsAsFile(), "into the new category's folder");
    expect (proc.presets.categories().contains ("My Sounds"), "the new category is listed");
    expect (proc.saveUserPreset ("   ", "My Sounds", "").isNotEmpty(), "an empty name is refused");
    expect (proc.saveUserPreset ("No Category", "", "").isEmpty()
             && Library::presetDir().getChildFile ("User").getChildFile ("No Category.cnopreset").existsAsFile(), "no category means User");

    // ---- a preset file dropped loose into the folder is found, in User
    expect (saved.copyFileTo (Library::presetDir().getChildFile ("Loose One.cnopreset")), "copy a file into the preset folder");
    proc.presets.rescan();
    const int loose = proc.presets.indexOf ("Loose One", "User", true);
    expect (loose >= 0 && proc.loadPreset (loose).isEmpty() && proc.currentPresetIndex() == loose, "a loose file in the preset folder is listed under User and loads");

    // ---- export, then import into a fresh instance
    {
        proc.loadPreset (proc.presets.indexOf ("Wobble Bass", "Bass", true));
        const juce::File exported = root.getChildFile ("Elsewhere").getChildFile ("Exported Sound.cnopreset");
        exported.getParentDirectory().createDirectory();
        expect (exported.replaceWithText (juce::JSON::toString (proc.stateToVar (false), false)), "export writes a file");

        Host other;
        expect (other.proc.loadPresetFile (exported).isEmpty(), "the exported file imports");
        expect (other.proc.currentPatchName() == "Exported Sound", "an imported sound takes the file's name");
        expect (std::abs (other.proc.value (cno::pid::MasterTune) + 12.0f) < 1.0e-3f, "and has the exported settings");
        expect (other.proc.currentPresetIndex() < 0, "it is not in the preset list until it is saved");

        // a file inside the preset folder is the preset itself
        expect (other.proc.loadPresetFile (saved).isEmpty() && other.proc.currentPresetIndex() == other.proc.presets.indexOf ("Wobble Bass", "Bass", true),
                "opening a file from the preset folder selects that preset");

        // a file from before the rename: the old ending, and the old name as its mark
        {
            juce::var old = proc.stateToVar (false);
            auto* fields = old.getDynamicObject();
            const bool marked = fields != nullptr && fields->hasProperty ("cnoidal");
            if (marked)
            {
                fields->setProperty ("soliton", fields->getProperty ("cnoidal"));
                fields->removeProperty ("cnoidal");
            }
            const juce::File oldFile = root.getChildFile ("Elsewhere").getChildFile ("Old Sound.solpreset");
            expect (marked && oldFile.replaceWithText (juce::JSON::toString (old, false)), "write a preset as it was before the rename");

            Host third;
            expect (PresetManager::isPresetFile (oldFile.getFullPathName()), "a file with the old ending counts as a preset");
            expect (third.proc.loadPresetFile (oldFile).isEmpty(), "a preset from before the rename imports");
            expect (third.proc.currentPatchName() == "Old Sound" && std::abs (third.proc.value (cno::pid::MasterTune) + 12.0f) < 1.0e-3f,
                    "with its name and settings");

            // and a project saved before the rename: the same data under the old four letters
            juce::MemoryBlock state;
            proc.getStateInformation (state);
            expect (state.getSize() > 8 && std::memcmp (state.getData(), "CNOI", 4) == 0, "a saved project starts with the new four letters");
            std::memcpy (state.getData(), "SLTN", 4);
            Host fourth;
            fourth.proc.setStateInformation (state.getData(), (int) state.getSize());
            expect (std::abs (fourth.proc.value (cno::pid::MasterTune) + 12.0f) < 1.0e-3f, "a project saved before the rename loads");
        }

        const juce::File junk = root.getChildFile ("Elsewhere").getChildFile ("Junk.cnopreset");
        junk.replaceWithText ("this is not a preset");
        expect (other.proc.loadPresetFile (junk).isNotEmpty(), "a file that is not a preset is refused");
        expect (other.proc.loadPresetFile (root.getChildFile ("nowhere.cnopreset")).isNotEmpty(), "so is a missing file");
        expect (std::abs (other.proc.value (cno::pid::MasterTune) + 12.0f) < 1.0e-3f, "and neither disturbs the sound that was loaded");
    }

    // ---- a sample and a wavetable of the user's own
    {
        // note names in file names, with C3 as note 60
        expect (rootNoteFromFileName ("Pad C3.wav") == 60 && rootNoteFromFileName ("bass_F#1.aif") == 42
                 && rootNoteFromFileName ("Glass Bb2 soft.wav") == 58 && rootNoteFromFileName ("A-1.wav") == 21
                 && rootNoteFromFileName ("Take 2 D4.flac") == 74, "note names in file names are understood");
        expect (rootNoteFromFileName ("Cello.wav") < 0 && rootNoteFromFileName ("Kick 808.wav") < 0
                 && rootNoteFromFileName ("Bass2000.wav") < 0 && rootNoteFromFileName ("E.wav") < 0, "and words that only look like one are not");

        const juce::File folder = root.getChildFile ("Audio");
        std::vector<float> tone ((size_t) kRate), silence;
        for (size_t i = 0; i < tone.size(); ++i)
            tone[i] = 0.5f * std::sin (2.0f * juce::MathConstants<float>::pi * 110.0f * (float) i / (float) kRate);
        const juce::File wav = folder.getChildFile ("Test Pad C2.wav");
        expect (writeWav (wav, tone, tone), "write a test sample");

        proc.loadPreset (proc.presets.indexOf ("Basic Sampler", "Templates"));

        // the other kinds of file that every platform reads, each written here and read back
        {
            juce::AiffAudioFormat aiff;
            juce::FlacAudioFormat flac;
            juce::OggVorbisAudioFormat ogg;
            const std::pair<juce::AudioFormat*, const char*> kinds[] = { { &aiff, "Test Pad E2.aiff" }, { &flac, "Test Pad E2.flac" }, { &ogg, "Test Pad E2.ogg" } };
            for (const auto& [format, name] : kinds)
            {
                const juce::File file = folder.getChildFile (name);
                const juce::String kind = format->getFormatName();
                expect (writeAudio (*format, file, tone, tone), "write a test sample: " + kind);
                expect (proc.importSample (0, file).isEmpty()
                         && std::abs (proc.value (cno::oscParam (0, cno::OscP::SmpRoot)) - 52.0f) < 0.5f, "it loads as a sample: " + kind);
                std::vector<float> l, r;
                host.noteOn (52);
                host.run (60, &l, &r);
                host.noteOff (52);
                host.run (200);
                expect (measure (l, r).peak > 0.01f, "and is heard: " + kind);
            }
        }

        expect (proc.importSample (0, wav).isEmpty(), "a WAV file loads as a sample");
        expect (proc.patch().osc[0].sample == "file:" + wav.getFullPathName(), "the sound refers to the file");
        expect (std::abs (proc.value (cno::oscParam (0, cno::OscP::SmpRoot)) - 48.0f) < 0.5f, "the root note comes from the file name (C2)");
        expect (proc.missingSample (0).isEmpty(), "and nothing is reported missing");

        std::vector<float> l, r;
        host.noteOn (48);
        host.run (60, &l, &r);
        host.noteOff (48);
        host.run (200);
        expect (measure (l, r).peak > 0.01f, "the sample is heard");

        expect (proc.saveUserPreset ("With My Sample", "User", "").isEmpty(), "a sound using it saves");
        expect (wav.deleteFile(), "remove the sample file");
        proc.loadPreset (original);
        expect (proc.loadPreset (proc.presets.indexOf ("With My Sample", "User", true)).isEmpty(), "the preset still loads without its sample");
        expect (proc.missingSample (0) == "Test Pad C2.wav", "and says which file is missing");
        l.clear(); r.clear();
        host.noteOn (48);
        host.run (60, &l, &r);
        host.noteOff (48);
        host.run (200);
        const Level quiet = measure (l, r);
        expect (quiet.finite && quiet.peak < 1.0e-4f, "the oscillator without its sample is silent");
        expect (proc.importSample (0, folder.getChildFile ("not there.wav")).isNotEmpty(), "a missing file is refused");
        expect (proc.importSample (0, saved).isNotEmpty(), "so is a file that is not audio");

        // eight different cycles of 2048 samples: a wavetable
        std::vector<float> cycles ((size_t) 8 * 2048);
        for (int f = 0; f < 8; ++f)
            for (int i = 0; i < 2048; ++i)
                cycles[(size_t) (f * 2048 + i)] = 0.8f * std::sin (2.0f * juce::MathConstants<float>::pi * (float) (f + 1) * (float) i / 2048.0f);
        const juce::File tableFile = folder.getChildFile ("Eight Steps.wav");
        expect (writeWav (tableFile, cycles, cycles), "write a test wavetable");

        proc.loadPreset (proc.presets.indexOf ("Basic Saw", "Templates"));
        expect (proc.importWavetable (0, tableFile).isEmpty(), "a WAV of 2048-sample cycles loads as a wavetable");
        {
            const Patch patch = proc.patch();
            const auto found = patch.userTables.find ("Eight Steps");
            expect (patch.osc[0].table == "user:Eight Steps" && found != patch.userTables.end() && found->second != nullptr
                     && found->second->numFrames() == 8, "with its eight frames");
        }
        expect (proc.saveUserPreset ("With My Table", "User", "").isEmpty(), "a sound using it saves");
        expect (tableFile.deleteFile(), "remove the wavetable file");

        Host other;
        expect (other.proc.loadPreset (other.proc.presets.indexOf ("With My Table", "User", true)).isEmpty(), "the preset loads in a new instance");
        const Patch patch = other.proc.patch();
        const auto found = patch.userTables.find ("Eight Steps");
        expect (found != patch.userTables.end() && found->second != nullptr && found->second->numFrames() == 8,
                "and carries the wavetable inside it, file or no file");
        l.clear(); r.clear();
        other.noteOn (57);
        other.run (60, &l, &r);
        expect (measure (l, r).peak > 0.01f, "and plays");

        // loading a table from the factory list drops the imported one that is no longer used
        expect (other.proc.setOscTable (0, "factory:Basic Shapes").isEmpty() && other.proc.patch().userTables.empty(),
                "an imported wavetable that is no longer used is not carried along");
    }

    // ---- the settings shared by every instance
    {
        expect (settings::file().isAChildOf (root), "the settings file follows the user folder when that is moved");
        expect (std::abs (settings::windowScale() - 1.0f) < 1.0e-6f && settings::author().isEmpty(), "settings start out at their defaults");
        expect (! settings::file().exists(), "reading settings does not create a file");
        settings::setWindowScale (1.25f);
        settings::setAuthor ("  Test Author  ");
        expect (std::abs (settings::windowScale() - 1.25f) < 1.0e-6f && settings::author() == "Test Author", "settings are kept");
        Host fresh;
        expect (std::abs (fresh.proc.uiScale.load() - 1.25f) < 1.0e-6f, "a new instance opens at the chosen window size");
        settings::setWindowScale (9.0f);
        expect (std::abs (settings::windowScale() - 2.0f) < 1.0e-6f, "a silly window size is limited");
        settings::file().replaceWithText ("{ not json");
        expect (std::abs (settings::windowScale() - 1.0f) < 1.0e-6f, "a damaged settings file is ignored");
        settings::setWindowScale (1.0f);
        expect (std::abs (settings::windowScale() - 1.0f) < 1.0e-6f && settings::author().isEmpty(), "and replaced by the next change");

        const juce::File manual = settings::manualPage();
        const juce::String text = manual.loadFileAsString();
        expect (manual.existsAsFile() && manual.isAChildOf (root), "the built-in manual can be written out");
        expect (text.startsWith ("<!DOCTYPE html>") && text.contains ("<h1 id=\"cnoidal-user-manual\">") && text.trimEnd().endsWith ("</html>"),
                "and is the whole page");

        const juce::String licences = settings::licencesPage().loadFileAsString();
        for (const char* needed : { "third-party software", "SIL OPEN FONT LICENSE", "Steinberg Media Technologies", "Apache License",
                                    "Independent JPEG Group", "Xiph.Org Foundation", "Raw Material Software" })
            expect (licences.containsIgnoreCase (needed), juce::String ("the built-in licence texts include ") + needed);
    }

    // ---- deleting
    expect (! proc.presets.remove (proc.presets.presets().getReference (original)), "a factory preset cannot be deleted");
    if (args.contains ("--trash"))
    {
        // moves one file to the real Trash, so it is not part of the automatic run
        const int doomed = proc.presets.indexOf ("No Category", "User", true);
        const int before = proc.presets.presets().size();
        expect (doomed >= 0 && proc.presets.remove (PresetInfo (proc.presets.presets().getReference (doomed))), "a user preset can be deleted");
        expect (proc.presets.presets().size() == before - 1 && proc.presets.indexOf ("No Category", "User", true) < 0, "and leaves the list");
        expect (! Library::presetDir().getChildFile ("User").getChildFile ("No Category.cnopreset").exists(), "and the folder");
    }

    std::cout << checks << " checks of the user's presets, " << problems << " failed." << std::endl;
    return problems == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------
// Undo and redo, MIDI learn and the wavetable editor's model: what is behind those three
// features and does not need a window.
struct Sound
{
    explicit Sound (CnoidalProcessor& proc)
        : patch (proc.patch()), modified (proc.isModified()), index (proc.currentPresetIndex()),
          json (juce::JSON::toString (proc.stateToVar (false), true))
    {
        for (int i = 0; i < cno::kNumParams; ++i)
            norm.push_back (proc.param (i).getValue());
    }

    // The same sound: every parameter, every part of the patch, its place in the preset list.
    bool sameAs (const Sound& other, juce::String* why = nullptr) const
    {
        for (size_t i = 0; i < norm.size(); ++i)
            if (std::abs (norm[i] - other.norm[i]) > 1.0e-6f)
            {
                if (why != nullptr) *why = "parameter " + juce::String (cno::paramInfo ((int) i).name);
                return false;
            }
        if (! patch.sameAs (other.patch)) { if (why != nullptr) *why = "the patch";                return false; }
        if (index != other.index)         { if (why != nullptr) *why = "the place in the list";    return false; }
        return true;
    }

    std::vector<float> norm;
    Patch patch;
    bool modified;
    int index;
    juce::String json;
};

int edits (const juce::StringArray&)
{
    const juce::String rootPath = juce::SystemStats::getEnvironmentVariable ("CNOIDAL_USER_DIR", {});
    if (rootPath.isEmpty() || Library::userRoot() != juce::File (rootPath))
    {
        std::cout << "Set CNOIDAL_USER_DIR to an empty scratch folder first: this test writes settings and files." << std::endl;
        return 2;
    }
    const juce::File root (rootPath);
    if (root.getNumberOfChildFiles (juce::File::findFilesAndDirectories) > 0)
    {
        std::cout << rootPath << " is not empty; refusing to use it." << std::endl;
        return 2;
    }

    int problems = 0, checks = 0;
    const auto expect = [&] (bool ok, const juce::String& what)
    {
        ++checks;
        if (! ok)
        {
            ++problems;
            std::cout << "FAIL " << what << std::endl;
        }
    };
    const auto near = [] (float a, float b, float tolerance = 1.0e-3f) { return std::abs (a - b) <= tolerance; };
    const auto nameOf = [] (int id) { return juce::String (cno::paramInfo (id).name); };

    const int tune = cno::pid::MasterTune, cutoff = cno::filterParam (0, cno::FltP::Cutoff);

    // =========================================================================================
    // Undo and redo
    // =========================================================================================
    {
        Host host;
        auto& proc = host.proc;
        expect (! proc.canUndo() && ! proc.canRedo() && proc.undoName().isEmpty(), "a new instance has nothing to undo");
        expect (! proc.undo() && ! proc.redo(), "and undo and redo then do nothing");

        // ---- one control
        const Sound fresh (proc);
        proc.setValue (tune, 12.0f);
        expect (proc.canUndo() && proc.undoName() == nameOf (tune) && proc.isModified(), "moving a control can be undone, and says what it was");
        expect (proc.undo() && near (proc.value (tune), 0.0f) && ! proc.isModified(), "undo puts the value back, and the sound is unmodified again");
        expect (Sound (proc).sameAs (fresh) && Sound (proc).json == fresh.json, "nothing else moved");
        expect (! proc.canUndo() && proc.canRedo() && proc.redoName() == nameOf (tune), "then it can be redone");
        expect (proc.redo() && near (proc.value (tune), 12.0f) && proc.isModified(), "redo brings the change back");
        expect (! proc.canRedo() && ! proc.redo(), "and there is nothing more to redo");

        // ---- what counts as one step
        proc.endUndoGroup();
        proc.setValue (tune, 20.0f);
        proc.setValue (tune, 30.0f);
        proc.setValue (tune, 40.0f);
        expect (proc.undo() && near (proc.value (tune), 12.0f), "quick changes to one control are one step");
        expect (proc.redo() && near (proc.value (tune), 40.0f), "and come back as one");

        proc.endUndoGroup();
        proc.setValue (tune, 50.0f);
        proc.endUndoGroup();
        proc.setValue (tune, 60.0f);
        expect (proc.undo() && near (proc.value (tune), 50.0f) && proc.undo() && near (proc.value (tune), 40.0f),
                "changes made one after another are separate steps");
        proc.redo();
        proc.redo();

        proc.endUndoGroup();
        proc.setValue (tune, 70.0f);
        juce::Thread::sleep (900);
        proc.setValue (tune, 80.0f);
        expect (proc.undo() && near (proc.value (tune), 70.0f), "a change made a while after the last one is a step of its own");
        proc.redo();

        // a new change throws the redo list away
        proc.endUndoGroup();
        proc.undo();
        expect (proc.canRedo(), "after an undo there is something to redo");
        proc.setValue (cno::pid::Transpose, 3.0f);
        expect (! proc.canRedo() && proc.undoName() == nameOf (cno::pid::Transpose), "a new change replaces what could be redone");

        // two controls moved by one drag are one step
        proc.endUndoGroup();
        proc.setValue (cno::envParam (0, cno::EnvP::Decay), 1.5f);
        proc.setValue (cno::envParam (0, cno::EnvP::Sustain), 0.25f);
        expect (proc.undoName().contains (nameOf (cno::envParam (0, cno::EnvP::Decay))) && proc.undoName().contains (nameOf (cno::envParam (0, cno::EnvP::Sustain))),
                "two controls moved in the same moment are one step, named after both (" + proc.undoName() + ")");
        const float sustainDefault = cno::paramInfo (cno::envParam (0, cno::EnvP::Sustain)).def;
        expect (proc.undo() && near (proc.value (cno::envParam (0, cno::EnvP::Sustain)), sustainDefault)
                 && proc.undoName() == nameOf (cno::pid::Transpose), "and one undo takes both back");

        // what the host does is not part of it
        proc.endUndoGroup();
        const juce::String before = proc.undoName();
        const int version = proc.historyVersion();
        proc.param (cutoff).setValueNotifyingHost (0.9f);
        expect (proc.undoName() == before && proc.historyVersion() == version, "automation from the host is not recorded");

        // ---- the parts of a sound that are not parameters
        proc.initPatch();
        proc.endUndoGroup();
        {
            const Sound start (proc);
            cno::ModMatrix m = proc.patch().matrix;
            m.add (cno::ModSrc::Lfo1, cutoff, 0.5f, false);
            proc.holdUndoGroup (true);                  // a modulator is dragged onto a knob and dropped
            proc.setModMatrix (m);
            proc.holdUndoGroup (false);
            expect (proc.undoName() == "Modulation" && proc.patch().matrix.count == start.patch.matrix.count + 1, "a modulation route is a step");

            // dragging an amount calls this many times with the mouse held: still one step
            proc.holdUndoGroup (true);
            for (float amount : { 0.1f, 0.2f, 0.3f, 0.4f })
            {
                m.c[m.count - 1].amount = amount;
                proc.setModMatrix (m);
            }
            proc.holdUndoGroup (false);
            expect (proc.undo() && near (proc.patch().matrix.c[m.count - 1].amount, 0.5f), "a whole drag of a modulation amount is one step");
            expect (proc.undo() && Sound (proc).sameAs (start) && ! proc.isModified(), "and the route itself is the step before it");
            expect (proc.redo() && proc.redo() && near (proc.patch().matrix.c[m.count - 1].amount, 0.4f), "both come back");

            // a press that changes something at once and is then dragged on is still one step:
            // the shape gets a point where the mouse went down, and the point is then moved
            proc.endUndoGroup();
            const cno::LfoShape shapeBefore = proc.patch().lfos.shape[1];
            cno::LfoShape shape;
            shape.add (0.0f, 0.0f); shape.add (0.5f, 1.0f); shape.add (1.0f, 0.0f);
            proc.setLfoShape (1, shape);                // on the press ...
            proc.holdUndoGroup (true);                  // ... which the window hears about just after
            for (float x : { 0.4f, 0.3f, 0.25f })
            {
                shape.x[1] = x;
                shape.curve[1] = 0.5f;
                proc.setLfoShape (1, shape);
            }
            proc.holdUndoGroup (false);
            expect (proc.undoName() == "LFO 2 Shape" && proc.patch().lfos.shape[1].numPoints == 3
                     && near (proc.patch().lfos.shape[1].x[1], 0.25f), "an LFO shape is a step");
            expect (proc.undo() && proc.patch().lfos.shape[1].numPoints == shapeBefore.numPoints && proc.undoName() == "Modulation",
                    "a press that changes something and the drag that follows it are one step");
            proc.redo();

            // but a press some time after a change made without the mouse starts a new step
            proc.endUndoGroup();
            proc.setValue (tune, 3.0f);                 // the scroll wheel, say
            juce::Thread::sleep (120);
            proc.holdUndoGroup (true);
            proc.setValue (tune, 6.0f);
            proc.holdUndoGroup (false);
            expect (proc.undo() && near (proc.value (tune), 3.0f) && proc.undo() && near (proc.value (tune), 0.0f),
                    "a drag that comes after a turn of the wheel is a step of its own");

            proc.endUndoGroup();
            cno::FxOrder order = proc.patch().fxOrder;
            std::swap (order.slot[0], order.slot[3]);
            proc.setFxOrder (order);
            expect (proc.undoName() == "Effect Order", "so is the order of the effects");

            proc.endUndoGroup();
            proc.setMacroName (2, "GROWL");
            proc.endUndoGroup();
            proc.setPatchInfo ("Somebody", "Notes about it");
            const Sound edited (proc);

            for (int i = 0; i < 6; ++i)
                proc.undo();
            juce::String why;
            expect (Sound (proc).sameAs (start, &why) && ! proc.isModified(), "undoing every one of them gives the sound it started as (" + why + ")");
            expect (Sound (proc).json == start.json, "to the last digit");
            for (int i = 0; i < 6; ++i)
                proc.redo();
            expect (Sound (proc).sameAs (edited, &why) && Sound (proc).json == edited.json && proc.isModified(),
                    "and redoing them all gives the edited one (" + why + ")");
            expect (proc.patch().macroName[2] == "GROWL" && proc.patch().author == "Somebody", "names and notes included");
        }

        // ---- loading presets
        {
            proc.initPatch();
            proc.endUndoGroup();
            proc.setValue (tune, -33.0f);
            cno::ModMatrix m = proc.patch().matrix;
            m.add (cno::ModSrc::Velocity, cutoff, 0.3f, false);
            proc.endUndoGroup();
            proc.setModMatrix (m);
            const Sound unsaved (proc);
            expect (unsaved.modified, "a sound that has been worked on is modified");

            const int first = proc.presets.indexOf ("Wobble Bass", "Bass");
            expect (first >= 0 && proc.loadPreset (first).isEmpty(), "a preset loads over it");
            const Sound loaded (proc);
            expect (proc.undoName() == "Load Wobble Bass", "loading is a step, named after the preset (" + proc.undoName() + ")");

            juce::String why;
            expect (proc.undo() && Sound (proc).sameAs (unsaved, &why) && proc.isModified(), "undo brings the unsaved sound back whole (" + why + ")");
            expect (Sound (proc).json == unsaved.json, "to the last digit");
            expect (proc.redo() && Sound (proc).sameAs (loaded, &why) && ! proc.isModified() && proc.currentPresetIndex() == first,
                    "and redo loads the preset again, unmodified (" + why + ")");
            expect (Sound (proc).json == loaded.json, "to the last digit as well");

            // stepping through presets is one step back to where you started
            proc.undo();
            proc.stepPreset (1);
            proc.stepPreset (1);
            proc.loadPreset (proc.presets.indexOf ("Basic Saw", "Templates"));
            const Sound last (proc);
            expect (proc.undo() && Sound (proc).sameAs (unsaved, &why) && proc.isModified(), "after browsing several presets one undo still brings the unsaved sound back (" + why + ")");
            expect (proc.redo() && Sound (proc).sameAs (last, &why), "and redo goes to the last one looked at (" + why + ")");

            // loading the preset that is already there changes nothing and adds no step
            const juce::String top = proc.undoName();
            const int versionNow = proc.historyVersion();
            proc.loadPreset (proc.presets.indexOf ("Basic Saw", "Templates"));
            expect (proc.undoName() == top && proc.historyVersion() == versionNow, "loading the sound that is already there is not a step");

            // a preset that cannot be loaded leaves everything alone
            expect (proc.loadPreset (100000).isNotEmpty() && proc.undoName() == top, "a preset that does not load is not a step either");
        }

        // ---- samples and wavetables
        {
            const juce::File folder = root.getChildFile ("Audio");
            std::vector<float> tone ((size_t) kRate / 2);
            for (size_t i = 0; i < tone.size(); ++i)
                tone[i] = 0.5f * std::sin (2.0f * juce::MathConstants<float>::pi * 220.0f * (float) i / (float) kRate);
            const juce::File wav = folder.getChildFile ("Undo Test A2.wav");
            expect (writeWav (wav, tone, tone), "write a test sample");

            proc.loadPreset (proc.presets.indexOf ("Basic Sampler", "Templates"));
            proc.endUndoGroup();
            const Sound start (proc);
            const int rootId = cno::oscParam (0, cno::OscP::SmpRoot);
            expect (proc.importSample (0, wav).isEmpty() && near (proc.value (rootId), 57.0f, 0.5f), "a sample loads and brings its root note");
            expect (proc.undoName() == "Osc A Sample", "as one step (" + proc.undoName() + ")");
            juce::String why;
            expect (proc.undo() && Sound (proc).sameAs (start, &why) && proc.resources()->sample[0] != nullptr
                     && proc.patch().osc[0].sample == start.patch.osc[0].sample, "which undo takes back, root note and all (" + why + ")");
            expect (proc.redo() && proc.patch().osc[0].sample == "file:" + wav.getFullPathName() && near (proc.value (rootId), 57.0f, 0.5f),
                    "and redo brings back");

            // a wavetable made in the editor
            proc.loadPreset (proc.presets.indexOf ("Basic Saw", "Templates"));
            proc.endUndoGroup();
            const Sound saw (proc);
            TableDraft draft;
            draft.setShape (0, cno::wave::Shape::Square);
            const auto table = draft.build ("Drawn");
            expect (proc.applyUserTable (0, "  Drawn  ", table).isEmpty(), "a drawn wavetable can be given to an oscillator");
            expect (proc.patch().osc[0].table == "user:Drawn" && proc.patch().userTables.count ("Drawn") == 1
                     && proc.resources()->table[0] == table, "it is kept in the patch under its name, and is the one that plays");
            expect (proc.undoName() == "Osc A Wavetable" && proc.isModified(), "that is a step too");
            expect (proc.undo() && Sound (proc).sameAs (saw, &why) && proc.patch().userTables.empty()
                     && proc.resources()->table[0] != table, "undo takes the table out of the patch again (" + why + ")");
            expect (proc.redo() && proc.resources()->table[0] == table && proc.patch().userTables.count ("Drawn") == 1, "redo puts the very same table back");
            expect (proc.applyUserTable (0, "Nothing", {}).isNotEmpty() && proc.applyUserTable (7, "Drawn", table).isNotEmpty(), "nonsense is refused");

            // trying a table out changes the sound that is heard and nothing else
            const Sound withTable (proc);
            TableDraft silentDraft;
            silentDraft.setShape (0, cno::wave::Shape::Silence);
            const auto render = [&]
            {
                std::vector<float> l, r;
                host.run (40);
                host.noteOn (57);
                host.run (40, &l, &r);
                host.noteOff (57);
                host.run (200);
                return measure (l, r).peak;
            };
            const float normal = render();
            const juce::String top = proc.undoName();
            proc.previewTable (0, silentDraft.build ("Silent"));
            const float previewed = render();
            expect (normal > 0.01f && previewed < 1.0e-4f, "a table that is being tried out is the one that sounds");
            expect (Sound (proc).sameAs (withTable) && Sound (proc).json == withTable.json && proc.undoName() == top
                     && proc.resources()->table[0] == table, "while the patch, its wavetables and the undo list stay as they were");
            proc.previewTable (0, {});
            expect (render() > 0.01f, "and when the trial ends the oscillator plays its own table again");

            // the trial does not outlive a preset change
            proc.previewTable (0, silentDraft.build ("Silent"));
            proc.loadPreset (proc.presets.indexOf ("Basic Saw", "Templates"));
            expect (render() > 0.01f, "loading a preset ends a trial");
        }

        // ---- saving, and the modified flag
        {
            proc.loadPreset (proc.presets.indexOf ("Wobble Bass", "Bass"));
            proc.endUndoGroup();
            proc.setValue (tune, 5.0f);
            proc.endUndoGroup();
            proc.setValue (tune, 9.0f);
            expect (proc.saveUserPreset ("Undo Save Test", "User", "").isEmpty() && ! proc.isModified(), "the edited sound saves");
            expect (proc.undo() && near (proc.value (tune), 5.0f) && proc.isModified(), "undoing past a save gives a modified sound");
            expect (proc.redo() && near (proc.value (tune), 9.0f) && ! proc.isModified(), "redoing back to what was saved gives the unmodified one");
            expect (proc.currentPatchName() == "Undo Save Test", "the name it was saved under stays");
            proc.undo();
            proc.undo();
            proc.undo();
            expect (proc.currentPatchName() != "Undo Save Test", "undoing the load before it goes back to the sound before");
        }

        // ---- limits
        {
            proc.initPatch();
            for (int i = 0; i < 150; ++i)
            {
                proc.endUndoGroup();
                proc.setValue (tune, (float) (i % 2 == 0 ? 10 + i / 4 : -10 - i / 4));
            }
            int steps = 0;
            while (proc.undo() && steps < 1000)
                ++steps;
            expect (steps == EditHistory::kMaxSteps, "the history keeps the last " + juce::String (EditHistory::kMaxSteps) + " steps (" + juce::String (steps) + ")");

            // a session coming back starts a new history
            proc.setValue (tune, 1.0f);
            expect (proc.canUndo(), "something to undo");
            juce::MemoryBlock state;
            proc.getStateInformation (state);
            proc.setStateInformation (state.getData(), (int) state.getSize());
            expect (! proc.canUndo() && ! proc.canRedo() && near (proc.value (tune), 1.0f), "restoring a session empties the history and keeps the sound");
        }
    }

    // =========================================================================================
    // MIDI learn
    // =========================================================================================
    {
        auto& map = ControllerMap::shared();
        expect (map.isEmpty() && ! settings::file().exists(), "no controllers are assigned to begin with, and no settings file is made");
        expect (! ControllerMap::canLearn (64) && ! ControllerMap::canLearn (0) && ! ControllerMap::canLearn (123)
                 && ! ControllerMap::canLearn (6) && ! ControllerMap::canLearn (98) && ! ControllerMap::canLearn (-1) && ! ControllerMap::canLearn (128)
                 && ControllerMap::canLearn (1) && ControllerMap::canLearn (7) && ControllerMap::canLearn (21) && ControllerMap::canLearn (74),
                "the pedal, bank select, data entry and channel mode messages cannot be learned; the rest can");

        Host host;
        auto& proc = host.proc;
        proc.loadPreset (proc.presets.indexOf ("Basic Saw", "Templates"));
        host.run (4);

        // ---- learning
        proc.learnController (cutoff);
        expect (proc.learningParam() == cutoff, "learning waits for a controller");
        host.controller (64, 127);                              // the pedal is not a candidate
        host.run (1);
        proc.serviceControllers();
        expect (proc.learningParam() == cutoff && map.isEmpty(), "the sustain pedal is not taken");

        const float cutoffBefore = proc.value (cutoff);
        const int learnsBefore = proc.learnCount();
        host.controller (21, 100);
        host.run (1);
        expect (near (proc.engine().params().v[cutoff], cutoffBefore, 0.5f), "the movement that teaches does not move the parameter");
        proc.serviceControllers();
        expect (proc.learningParam() < 0 && map.controllerFor (cutoff) == 21 && map.paramFor (21) == cutoff, "the first controller that moves is assigned");
        expect (proc.learnCount() == learnsBefore + 1 && proc.lastLearnedController() == 21 && proc.lastLearnedParam() == cutoff, "and the panel can say so");
        expect (settings::controllers().count (21) == 1 && settings::controllers()[21] == juce::String (cno::paramInfo (cutoff).id),
                "the assignment is written to the settings");

        // ---- moving
        const float top = cno::paramInfo (cutoff).max;
        proc.endUndoGroup();
        host.controller (21, 127);
        host.run (1);
        expect (near (proc.engine().params().v[cutoff], top, 1.0f) && near (proc.value (cutoff), cutoffBefore, 0.5f),
                "a learned controller is heard in the same block, before the parameter has been told");
        {
            const juce::var early = proc.stateToVar (false);
            expect (near ((float) (double) early["params"][juce::Identifier (cno::paramInfo (cutoff).id)], top, 1.0f),
                    "a state saved in that moment already has the new value");
        }
        host.run (3);
        expect (near (proc.engine().params().v[cutoff], top, 1.0f), "and stays put in the blocks that follow");
        proc.serviceControllers();
        expect (near (proc.value (cutoff), top, 1.0f) && proc.isModified(), "then the parameter follows, and the sound counts as modified");
        host.run (2);
        expect (near (proc.engine().params().v[cutoff], top, 1.0f), "with nothing jumping when it does");

        host.controller (21, 0);
        host.controller (21, 64);
        host.run (1);
        proc.serviceControllers();
        const float middle = cno::paramInfo (cutoff).toValue (64.0f / 127.0f);
        expect (near (proc.value (cutoff), middle, middle * 0.001f), "of several movements in one block the last one counts");

        // the move is one undo step once the controller has come to rest
        expect (proc.undoName() != nameOf (cutoff), "while the controller is still moving nothing is recorded yet");
        juce::Thread::sleep (450);
        proc.serviceControllers();
        expect (proc.undoName() == nameOf (cutoff), "a controller that has come to rest leaves one step (" + proc.undoName() + ")");
        host.controller (21, 20);
        host.run (1);
        proc.serviceControllers();
        juce::Thread::sleep (450);
        proc.serviceControllers();
        expect (proc.undo() && near (proc.value (cutoff), cutoffBefore, 0.5f), "however often it moved in between: undo goes back to where the knob was before");
        proc.redo();

        // undo straight after a move, before the controller has come to rest
        {
            const float rested = proc.value (cutoff);
            host.controller (21, 90);
            host.run (1);
            proc.serviceControllers();
            const bool moved = ! near (proc.value (cutoff), rested, 0.5f);
            expect (moved && proc.undo() && near (proc.value (cutoff), rested, 0.5f),
                    "undo straight after a controller has moved takes that move back");
            host.run (2);
            expect (near (proc.engine().params().v[cutoff], rested, 0.5f), "and the sound goes back with it");
            expect (proc.redo() && ! near (proc.value (cutoff), rested, 0.5f) && ! proc.canRedo(), "redo brings the move back");
        }

        // ---- switches and lists
        const int filterOn = cno::filterParam (1, cno::FltP::On), filterType = cno::filterParam (0, cno::FltP::Type);
        map.assign (22, filterOn);
        map.assign (23, filterType);
        host.controller (22, 127);
        host.controller (23, 127);
        host.run (1);
        proc.serviceControllers();
        expect (proc.value (filterOn) > 0.5f && juce::roundToInt (proc.value (filterType)) == cno::FilterType::Count - 1,
                "a switch goes on at the top of the controller's travel, and a list reaches its last entry");
        host.controller (22, 0);
        host.controller (23, 0);
        host.run (1);
        proc.serviceControllers();
        expect (proc.value (filterOn) < 0.5f && juce::roundToInt (proc.value (filterType)) == 0, "and off, and the first entry, at the bottom");

        // ---- one controller, one parameter
        map.assign (21, tune);
        expect (map.controllerFor (cutoff) < 0 && map.controllerFor (tune) == 21, "teaching a controller something new takes it away from the old parameter");
        map.assign (30, tune);
        expect (map.paramFor (21) < 0 && map.controllerFor (tune) == 30, "and a parameter follows only the controller it learned last");
        map.assign (64, tune);
        map.assign (31, -5);
        map.assign (31, cno::kNumParams);
        expect (map.controllerFor (tune) == 30 && map.paramFor (31) < 0, "assignments that make no sense are ignored");

        // ---- the mod wheel still works when it has not been taught anything, and a learned controller no longer reaches the engine
        {
            cno::ModMatrix m;
            m.add (cno::ModSrc::ModWheel, cutoff, 1.0f, false);
            proc.setModMatrix (m);
            proc.setValue (cutoff, 200.0f);
            const auto brightness = [&]
            {
                std::vector<float> l, r;
                host.noteOn (45);
                host.run (60, &l, &r);
                host.noteOff (45);
                host.run (200);
                double diff = 0.0;
                for (size_t i = 1; i < l.size(); ++i) diff += std::abs (l[i] - l[i - 1]);
                return (float) diff;
            };
            host.controller (1, 0);
            host.run (20);
            const float dark = brightness();
            host.controller (1, 127);
            host.run (20);
            const float bright = brightness();
            expect (bright > dark * 1.5f, "the mod wheel modulates as before while nothing has learned it");

            host.controller (1, 0);
            host.run (20);
            map.assign (1, cno::pid::BendUp);                  // something that is not heard while no bend is applied
            host.controller (1, 127);
            host.run (20);
            proc.serviceControllers();
            const float taught = brightness();
            expect (taught < dark * 1.2f && near (proc.value (cno::pid::BendUp), cno::paramInfo (cno::pid::BendUp).max, 0.01f),
                    "once it has been taught a parameter it moves that, and is no longer the Mod Wheel source");
            map.forget (cno::pid::BendUp);
            proc.setValue (cno::pid::BendUp, cno::paramInfo (cno::pid::BendUp).def);
        }

        // ---- MPE: controller 74 belongs to the fingers
        proc.setValue (cno::pid::MpeOn, 1.0f);
        host.run (1);
        proc.learnController (cutoff);
        host.controller (74, 90);
        host.run (1);
        proc.serviceControllers();
        expect (proc.learningParam() == cutoff && map.paramFor (74) < 0, "with MPE on, controller 74 is the slide and is not learned");
        proc.learnController (-1);
        expect (proc.learningParam() < 0, "learning can be cancelled");
        proc.setValue (cno::pid::MpeOn, 0.0f);
        host.run (1);

        // a controller that moves when nothing is being taught is not remembered for later
        host.controller (40, 100);
        host.run (1);
        proc.learnController (cutoff);
        proc.serviceControllers();
        expect (proc.learningParam() == cutoff, "a controller that moved before learning began does not count");
        proc.learnController (-1);

        // ---- every instance follows the same assignments, and they survive a restart
        map.assign (21, cutoff);
        {
            Host other;
            other.proc.loadPreset (other.proc.presets.indexOf ("Basic Saw", "Templates"));
            other.controller (21, 127);
            other.run (1);
            other.proc.serviceControllers();
            expect (near (other.proc.value (cutoff), top, 1.0f), "another instance follows the same controller");
        }
        map.reload();
        expect (map.controllerFor (cutoff) == 21 && map.controllerFor (tune) == 30 && map.controllerFor (filterOn) == 22,
                "the assignments read back from the settings file are the same");

        // a settings file with nonsense in it does no harm
        {
            const juce::File file = settings::file();
            juce::var all = juce::JSON::parse (file.loadFileAsString());
            auto* bad = new juce::DynamicObject();
            bad->setProperty ("21", juce::String (cno::paramInfo (cutoff).id));
            bad->setProperty ("64", juce::String (cno::paramInfo (tune).id));
            bad->setProperty ("25", "no_such_parameter");
            bad->setProperty ("900", juce::String (cno::paramInfo (tune).id));
            bad->setProperty ("x", 12);
            all.getDynamicObject()->setProperty ("controllers", juce::var (bad));
            file.replaceWithText (juce::JSON::toString (all));
            map.reload();
            expect (map.controllerFor (cutoff) == 21 && map.controllerFor (tune) < 0 && map.paramFor (25) < 0 && map.paramFor (64) < 0,
                    "entries in the settings that make no sense are left out");
        }

        map.forget (cutoff);
        expect (map.controllerFor (cutoff) < 0 && settings::controllers().count (21) == 0, "an assignment can be forgotten, in the settings too");
        map.assign (21, cutoff);
        map.assign (22, filterOn);
        map.forgetAll();
        expect (map.isEmpty() && settings::controllers().empty(), "and all of them at once");
        const float held = proc.value (cutoff);
        host.controller (21, 3);
        host.run (1);
        proc.serviceControllers();
        expect (near (proc.value (cutoff), held, 0.01f), "a forgotten controller moves nothing");
    }

    // =========================================================================================
    // The wavetable editor's model
    // =========================================================================================
    {
        const int N = TableDraft::kFrameSize;
        float bars[TableDraft::kNumBars];

        TableDraft draft;
        draft.harmonics (0, bars);
        expect (draft.numFrames() == 1 && near (bars[0], 1.0f, 0.01f) && bars[1] < 1.0e-3f, "a new draft is one frame with a sine in it");

        // ---- drawing
        draft.setShape (0, cno::wave::Shape::Silence);
        draft.draw (0, 0.25f, 0.5f, 0.75f, -0.5f);
        expect (near (draft.frame (0)[N / 4], 0.5f, 0.01f) && near (draft.frame (0)[N / 2], 0.0f, 0.01f) && near (draft.frame (0)[3 * N / 4], -0.5f, 0.01f)
                 && near (draft.frame (0)[N / 8], 0.0f) && near (draft.frame (0)[7 * N / 8], 0.0f), "a pen stroke draws a line between its two ends, and only there");
        TableDraft backwards;
        backwards.setShape (0, cno::wave::Shape::Silence);
        backwards.draw (0, 0.75f, -0.5f, 0.25f, 0.5f);
        expect (backwards == draft, "whichever way the pen went");
        draft.draw (0, -3.0f, 9.0f, 0.1f, 9.0f);
        expect (near (draft.frame (0)[0], 1.0f) && near (draft.frame (0)[N / 20], 1.0f), "strokes that leave the page are kept on it");
        draft.setShape (0, cno::wave::Shape::Silence);
        draft.drawStep (0, 0.30f, 0.8f, 8);
        expect (near (draft.frame (0)[2 * N / 8], 0.8f) && near (draft.frame (0)[3 * N / 8 - 1], 0.8f) && near (draft.frame (0)[2 * N / 8 - 1], 0.0f)
                 && near (draft.frame (0)[3 * N / 8], 0.0f), "drawing in steps sets one whole step");

        // ---- harmonics
        draft.setShape (0, cno::wave::Shape::Saw);
        draft.harmonics (0, bars);
        expect (near (bars[1] / bars[0], 0.5f, 0.01f) && near (bars[9] / bars[0], 0.1f, 0.01f), "the bars of a saw fall off as one over the harmonic number");
        draft.setHarmonic (0, 2, 0.0f);
        draft.harmonics (0, bars);
        expect (bars[1] < 1.0e-3f && bars[0] > 0.3f && bars[2] > 0.1f, "a bar pulled down removes that harmonic and leaves the others");
        draft.setShape (0, cno::wave::Shape::Sine);
        draft.setHarmonic (0, 3, 1.0f);
        float peak = 0.0f;
        for (int i = 0; i < N; ++i) peak = juce::jmax (peak, std::abs (draft.frame (0)[i]));
        draft.harmonics (0, bars);
        expect (peak <= 1.0001f && near (bars[2] / bars[0], 1.0f, 0.01f), "a bar pushed up adds one, and the frame is scaled back to fit");

        // ---- frames
        TableDraft table;
        table.setShape (0, cno::wave::Shape::Sine);
        expect (table.duplicateFrame (0) && table.numFrames() == 2, "a frame can be duplicated");
        table.setShape (1, cno::wave::Shape::Square);
        expect (table.duplicateFrame (1) && table.numFrames() == 3, "again");
        table.setShape (2, cno::wave::Shape::Saw);
        const TableDraft three = table;
        expect (table.moveFrame (2, 0) && std::equal (table.frame (0), table.frame (0) + N, three.frame (2))
                 && std::equal (table.frame (1), table.frame (1) + N, three.frame (0)) && std::equal (table.frame (2), table.frame (2) + N, three.frame (1)),
                "moving a frame shifts the ones between");
        expect (table.moveFrame (0, 2) && table == three && ! table.moveFrame (1, 1), "and moving it back restores the order");
        expect (table.removeFrame (1) && table.numFrames() == 2 && std::equal (table.frame (1), table.frame (1) + N, three.frame (2)), "a frame can be removed");
        TableDraft single;
        expect (! single.removeFrame (0) && single.numFrames() == 1, "but not the last one");

        expect (table.morph (16, false) && table.numFrames() == 16 && std::equal (table.frame (0), table.frame (0) + N, three.frame (0)),
                "a table of two frames can be spread over sixteen, the first staying what it was");
        float worst = 0.0f;
        for (int i = 0; i < N; ++i) worst = juce::jmax (worst, std::abs (table.frame (15)[i] - three.frame (2)[i]));
        expect (worst < 1.0e-4f, "and the last");
        expect (! table.morph (16, false), "asking for the number of frames there already are does nothing");
        TableDraft full = three;
        expect (full.morph (10000, true) && full.numFrames() == TableDraft::kMaxFrames && ! full.duplicateFrame (0), "a table is never more than 256 frames");

        // ---- the table that comes out
        const auto built = three.build ("Three");
        expect (built != nullptr && built->numFrames() == 3 && built->name() == "Three", "a draft builds into a wavetable with its frames");
        TableDraft quiet;
        quiet.setShape (0, cno::wave::Shape::Silence);
        quiet.draw (0, 0.0f, 0.2f, 0.5f, 0.2f);
        quiet.draw (0, 0.5f, -0.2f, 1.0f, -0.2f);
        float builtPeak = 0.0f;
        const auto loud = quiet.build ("Quiet");
        for (int i = 0; i < N; ++i) builtPeak = juce::jmax (builtPeak, std::abs (loud->sourceFrame (0)[i]));
        expect (near (builtPeak, 1.0f, 0.01f), "what was drawn small comes out at full level");
        expect (TableDraft (*built) == TableDraft (*TableDraft (*built).build ("Again")), "opening a built table and building it again changes nothing");

        // from a table of ours
        const auto factory = Library::instance().factoryTable ("Basic Shapes");
        expect (factory != nullptr && factory->numFrames() > 1, "the factory table to start from is there");
        if (factory != nullptr && factory->numFrames() > 1)
        {
            const TableDraft opened (*factory);
            const int lastFrame = factory->numFrames() - 1;
            expect (opened.numFrames() == factory->numFrames()
                     && std::equal (opened.frame (1), opened.frame (1) + N, factory->sourceFrame (1))
                     && std::equal (opened.frame (lastFrame), opened.frame (lastFrame) + N, factory->sourceFrame (lastFrame)),
                    "a draft made from a factory table has its frames");
        }

        // ---- as a file
        const juce::File file = Library::wavetableDir().getChildFile ("Three Shapes.wav");
        expect (three.writeWav (file).isEmpty() && file.existsAsFile() && file.getSize() == 12 + 24 + 44 + 8 + 3 * N * 4, "a draft saves as a WAV file in the wavetable folder");
        juce::String error;
        const auto readBack = Library::instance().tableFromFile (file, error);
        expect (readBack != nullptr && readBack->numFrames() == 3, "which loads again as a wavetable of three frames (" + error + ")");
        if (readBack != nullptr && readBack->numFrames() == 3)
        {
            float difference = 0.0f;
            for (int i = 0; i < 3 * N; ++i)
                difference = juce::jmax (difference, std::abs (readBack->sourceData()[(size_t) i] - built->sourceData()[(size_t) i]));
            expect (difference < 1.0e-4f, "with the same frames as the table built from the draft");
        }
        expect (single.writeWav (file).isEmpty() && file.getSize() == 12 + 24 + 44 + 8 + N * 4, "saving over a file replaces it");
        const auto one = Library::instance().tableFromFile (file, error);
        expect (one != nullptr && one->numFrames() == 1, "a single frame reads back as a single frame");
        expect (three.writeWav (file.getChildFile ("under a file.wav")).isNotEmpty(), "a place that cannot be written to is reported");
    }

    std::cout << checks << " checks of undo, MIDI learn and the wavetable model, " << problems << " failed." << std::endl;
    return problems == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------
// The editor itself, worked with a scripted mouse and keyboard on a window that is not there:
// what its buttons, its drawing and its keys do is checked against the processor underneath.
// (Nothing here opens a menu, a file chooser or another program: those are real windows.)
template <typename Fn>
void eachVisible (juce::Component& c, Fn&& fn)
{
    if (! c.isVisible())
        return;
    fn (c);
    for (auto* child : c.getChildren())
        eachVisible (*child, fn);
}

juce::Component* withId (juce::Component& root, const juce::String& id)
{
    juce::Component* found = nullptr;
    eachVisible (root, [&] (juce::Component& c) { if (found == nullptr && c.getComponentID() == id) found = &c; });
    return found;
}

juce::Button* buttonSaying (juce::Component& root, const juce::String& text)
{
    juce::Button* found = nullptr;
    eachVisible (root, [&] (juce::Component& c)
    {
        if (found == nullptr)
            if (auto* b = dynamic_cast<juce::Button*> (&c))
                if (b->getButtonText() == text)
                    found = b;
    });
    return found;
}

ParamControl* controlFor (juce::Component& root, int paramId)
{
    ParamControl* found = nullptr;
    eachVisible (root, [&] (juce::Component& c)
    {
        if (found == nullptr)
            if (auto* p = dynamic_cast<ParamControl*> (&c))
                if (p->paramId() == paramId)
                    found = p;
    });
    return found;
}

juce::uint64 fingerprint (const cno::WavetablePtr& table)
{
    juce::uint64 h = 1469598103934665603ull;
    if (table != nullptr)
        for (const float x : table->sourceData())
        {
            juce::uint32 bits = 0;
            std::memcpy (&bits, &x, sizeof (bits));
            h = (h ^ bits) * 1099511628211ull;
        }
    return h;
}

int interfaceChecks (const juce::StringArray&)
{
    const juce::String rootPath = juce::SystemStats::getEnvironmentVariable ("CNOIDAL_USER_DIR", {});
    if (rootPath.isEmpty() || Library::userRoot() != juce::File (rootPath))
    {
        std::cout << "Set CNOIDAL_USER_DIR to an empty scratch folder first: this test writes settings and files." << std::endl;
        return 2;
    }
    if (juce::File (rootPath).getNumberOfChildFiles (juce::File::findFilesAndDirectories) > 0)
    {
        std::cout << rootPath << " is not empty; refusing to use it." << std::endl;
        return 2;
    }

    int problems = 0, checks = 0;
    const auto expect = [&] (bool ok, const juce::String& what)
    {
        ++checks;
        if (! ok)
        {
            ++problems;
            std::cout << "FAIL " << what << std::endl;
        }
    };
    const auto near = [] (float a, float b, float tolerance = 1.0e-3f) { return std::abs (a - b) <= tolerance; };
    const auto finish = [&]
    {
        std::cout << checks << " checks of the interface, " << problems << " failed." << std::endl;
        return problems == 0 ? 0 : 1;
    };

    const int command = juce::ModifierKeys::commandModifier, shift = juce::ModifierKeys::shiftModifier;
    const juce::KeyPress undoKey ('z', command, 0), redoKey ('z', command | shift, 0);
    const int master = cno::pid::MasterVolume, cutoff = cno::filterParam (0, cno::FltP::Cutoff);

    Host host;
    auto& proc = host.proc;
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        auto* cnoidal = dynamic_cast<CnoidalEditor*> (editor.get());
        if (cnoidal == nullptr)
            return 1;
        editor->setSize (kEditorWidth, kEditorHeight);
        Stage stage (*editor, false);
        auto* peer = stage.getPeer();
        expect (dynamic_cast<NoWindow*> (peer) != nullptr && editor->isShowing(), "the editor is up, on a window that is not there");
        if (peer == nullptr)
            return finish();

        // ---- a scripted mouse and keyboard
        const juce::ModifierKeys none, left (juce::ModifierKeys::leftButtonModifier);
        const auto settle = [&] (int ms = 70) { host.run (2); pump (ms); };
        const auto send = [&] (juce::Point<float> p, juce::ModifierKeys mods)
        {
            peer->handleMouseEvent (juce::MouseInputSource::InputSourceType::mouse, p, mods, 0.0f, 0.0f, juce::Time::currentTimeMillis());
            pump (12);
        };
        const auto click = [&] (juce::Point<float> p) { send (p, none); send (p, left); send (p, none); settle(); };
        const auto drag = [&] (juce::Point<float> a, juce::Point<float> b)
        {
            send (a, none);
            send (a, left);
            for (int i = 1; i <= 8; ++i)
                send (a + (b - a) * ((float) i / 8.0f), left);
            send (b, none);
            settle();
        };
        const auto press = [&] (const juce::KeyPress& key) { peer->handleKeyPress (key); settle(); };
        const auto type = [&] (const juce::String& text)
        {
            for (const auto c : text)
            {
                peer->handleKeyPress (juce::KeyPress ((int) c, juce::ModifierKeys(), c));
                pump (5);
            }
            settle();
        };
        const auto at = [&] (juce::Component& c, float x01 = 0.5f, float y01 = 0.5f)
        {
            return stage.getLocalPoint (&c, juce::Point<float> ((float) c.getWidth() * x01, (float) c.getHeight() * y01));
        };
        const auto waitFor = [&] (const std::function<bool()>& done, int timeoutMs = 4000)
        {
            for (int waited = 0; waited < timeoutMs; waited += 20)
            {
                if (done())
                    return true;
                host.run (1);
                pump (20);
            }
            return done();
        };
        const auto heard = [&] { return proc.previewedTable (0); };
        // What is heard follows the drawing a moment later (it is built in the background). This
        // waits until it has caught up, and says what it is then.
        const auto heardNow = [&]
        {
            waitFor ([&]
            {
                auto* e = withId (stage, "wavetableEditor");
                return e != nullptr && (bool) e->getProperties()["listeningIsCurrent"] && proc.previewedTable (0) != nullptr;
            });
            return fingerprint (proc.previewedTable (0));
        };
        const auto editorOpen = [&] { return withId (stage, "wavetableEditor") != nullptr; };
        const auto closed = [&] { return ! editorOpen() && heard() == nullptr; };

        // =====================================================================================
        // Undo and redo in the top bar
        // =====================================================================================
        auto* knob = controlFor (stage, master);
        auto* undoButton = dynamic_cast<juce::Button*> (withId (stage, "undo"));
        auto* redoButton = dynamic_cast<juce::Button*> (withId (stage, "redo"));
        expect (knob != nullptr && undoButton != nullptr && redoButton != nullptr, "the master knob and the undo and redo buttons are on the panel");
        if (knob == nullptr || undoButton == nullptr || redoButton == nullptr)
            return finish();

        settle (120);
        expect (! undoButton->isEnabled() && ! redoButton->isEnabled() && undoButton->getTooltip() == "Nothing to undo", "with nothing done yet, both are greyed out");

        const float start = proc.value (master);
        drag (at (*knob), at (*knob) + juce::Point<float> (0.0f, 30.0f));
        const float first = proc.value (master);
        expect (! near (first, start) && near (knob->value(), first), "dragging a knob moves its parameter");
        expect (proc.undoName() == juce::String (cno::paramInfo (master).name), "and the whole drag is one step (" + proc.undoName() + ")");
        drag (at (*knob), at (*knob) + juce::Point<float> (0.0f, 30.0f));
        const float second = proc.value (master);
        settle (120);
        expect (! near (second, first) && undoButton->isEnabled() && ! redoButton->isEnabled() && undoButton->getTooltip().startsWith ("Undo: "),
                "the undo button wakes up and says what it would take back");

        click (at (*undoButton));
        expect (near (proc.value (master), first), "a second drag is a step of its own: undo takes back only that one");
        click (at (*undoButton));
        settle (120);
        expect (near (proc.value (master), start) && near (knob->value(), start) && ! undoButton->isEnabled() && redoButton->isEnabled(),
                "undo again and the knob is where it started; now there is something to redo");
        click (at (*redoButton));
        click (at (*redoButton));
        settle (120);
        expect (near (proc.value (master), second) && ! redoButton->isEnabled(), "redo twice brings both drags back");
        click (at (*undoButton));
        click (at (*undoButton));

        // =====================================================================================
        // MIDI learn, as the panel shows it
        // =====================================================================================
        if (auto* cutoffKnob = controlFor (stage, cutoff))
        {
            expect (! cutoffKnob->getTooltip().contains ("MIDI controller"), "a knob that follows no controller does not claim to");
            proc.learnController (cutoff);
            settle (120);
            host.controller (21, 100);
            host.run (1);
            expect (waitFor ([&] { return ControllerMap::shared().controllerFor (cutoff) == 21; }), "the controller that moves while a knob is learning is assigned to it");
            settle (120);
            expect (cutoffKnob->getTooltip().contains ("MIDI controller 21"), "and the knob says so (" + cutoffKnob->getTooltip() + ")");
            host.controller (21, 127);
            host.run (1);
            expect (waitFor ([&] { return near (cutoffKnob->value(), cno::paramInfo (cutoff).max, 1.0f); }), "the knob on the panel follows the controller");
            expect (waitFor ([&] { return proc.undoName() == juce::String (cno::paramInfo (cutoff).name); }), "and once the controller rests, its move is a step that can be undone");
            ControllerMap::shared().forgetAll();
            settle (120);
            expect (! cutoffKnob->getTooltip().contains ("MIDI controller"), "and stops saying so when the controller is forgotten");
        }
        else
            expect (false, "the filter cutoff knob is on the panel");

        // =====================================================================================
        // The wavetable editor
        // =====================================================================================
        const juce::String ownTable = proc.patch().osc[0].table;
        const auto own = proc.resources() != nullptr ? proc.resources()->table[0] : nullptr;
        // a collapsed row keeps its EDIT button for when it is opened: open Osc A's row first
        expect (buttonSaying (stage, "EDIT") == nullptr || proc.uiOpenOsc.load() >= 0, "a collapsed oscillator row shows only its main controls");
        if (proc.uiOpenOsc.load() != 0)
            if (auto* more = withId (stage, "oscMoreA"))
                click (at (*more));
        expect (proc.uiOpenOsc.load() == 0, "the chevron opens an oscillator's row");
        auto* editButton = buttonSaying (stage, "EDIT");
        expect (editButton != nullptr && own != nullptr && ! editorOpen(), "a wavetable oscillator has an EDIT button");
        if (editButton == nullptr || own == nullptr)
            return finish();
        const juce::String undoBefore = proc.undoName();

        click (at (*editButton));
        expect (editorOpen(), "EDIT opens the wavetable editor");
        auto* wt = withId (stage, "wavetableEditor");
        auto* wave = withId (stage, "wavetableWave");
        auto* bars = withId (stage, "wavetableBars");
        auto* hear = withId (stage, "wavetableHear");
        auto* nameBox = dynamic_cast<juce::TextEditor*> (withId (stage, "wavetableName"));
        auto* wtUndo = dynamic_cast<juce::Button*> (withId (stage, "wavetableUndo"));
        auto* wtRedo = dynamic_cast<juce::Button*> (withId (stage, "wavetableRedo"));
        expect (wt != nullptr && wave != nullptr && bars != nullptr && hear != nullptr && nameBox != nullptr && wtUndo != nullptr && wtRedo != nullptr,
                "with its drawing, its bars, its name and its own undo");
        if (wt == nullptr || wave == nullptr || bars == nullptr || hear == nullptr || nameBox == nullptr || wtUndo == nullptr || wtRedo == nullptr)
            return finish();

        const juce::String factoryName = ownTable.fromFirstOccurrenceOf (":", false, false);
        expect (nameBox->getText() == factoryName + " (edited)", "a factory table is given a name of its own (" + nameBox->getText() + ")");

        // ---- listening
        expect (waitFor ([&] { return heard() != nullptr; }) && heard()->numFrames() == 1, "the oscillator is given the frame that is being edited to play");
        const auto frameOne = heardNow();
        click (at (*hear, 0.75f));
        expect (waitFor ([&] { const auto t = heard(); return t != nullptr && t->numFrames() == own->numFrames(); }), "WHOLE TABLE lets it play every frame");
        const auto wholeTable = heardNow();
        click (at (*hear, 0.25f));
        expect (waitFor ([&] { return fingerprint (heard()) == frameOne; }), "and THIS FRAME goes back to the one");

        // ---- drawing, and taking it back
        expect (! wtUndo->isEnabled() && ! wtRedo->isEnabled(), "nothing has been drawn, so there is nothing to take back");
        drag (at (*wave, 0.2f, 0.3f), at (*wave, 0.6f, 0.7f));
        expect (waitFor ([&] { return heard() != nullptr && fingerprint (heard()) != frameOne; }), "drawing in the wave changes what is heard");
        const auto drawn = heardNow();
        expect (drawn != frameOne && wtUndo->isEnabled() && ! wtRedo->isEnabled(), "and the stroke can be taken back");
        expect (proc.patch().osc[0].table == ownTable && proc.patch().userTables.empty() && proc.undoName() == undoBefore,
                "the sound itself is not touched while the editor is open");

        press (undoKey);
        expect (waitFor ([&] { return fingerprint (heard()) == frameOne; }) && ! wtUndo->isEnabled() && wtRedo->isEnabled(), "Command-Z takes the whole stroke back");
        press (redoKey);
        expect (waitFor ([&] { return fingerprint (heard()) == drawn; }) && wtUndo->isEnabled() && ! wtRedo->isEnabled(), "Shift-Command-Z draws it again");
        click (at (*wtUndo));
        expect (waitFor ([&] { return fingerprint (heard()) == frameOne; }), "the editor's undo button does the same");
        click (at (*wtRedo));
        expect (waitFor ([&] { return fingerprint (heard()) == drawn; }), "and its redo button");
        click (at (*wtUndo));

        // ---- frames
        press (juce::KeyPress (juce::KeyPress::rightKey));
        expect (waitFor ([&] { return heard() != nullptr && fingerprint (heard()) != frameOne; }), "the right arrow key moves to the next frame");
        press (juce::KeyPress (juce::KeyPress::leftKey));
        expect (waitFor ([&] { return fingerprint (heard()) == frameOne; }), "and the left arrow key back");

        click (at (*hear, 0.75f));
        expect (waitFor ([&] { return fingerprint (heard()) == wholeTable; }), "(the whole table again, as it was)");
        auto* duplicate = buttonSaying (*wt, "DUPLICATE");
        auto* remove = buttonSaying (*wt, "DELETE");
        expect (duplicate != nullptr && remove != nullptr, "there are buttons to add and to take away frames");
        if (duplicate != nullptr && remove != nullptr)
        {
            const int frames = own->numFrames();
            click (at (*duplicate));
            expect (waitFor ([&] { const auto t = heard(); return t != nullptr && t->numFrames() == frames + 1; }), "DUPLICATE adds a frame");
            click (at (*remove));
            expect (waitFor ([&] { return fingerprint (heard()) == wholeTable; }), "DELETE takes it away again, and the table is what it was");
            press (undoKey);
            expect (waitFor ([&] { const auto t = heard(); return t != nullptr && t->numFrames() == frames + 1; }), "each of the two is a step");
            press (undoKey);
            expect (waitFor ([&] { return fingerprint (heard()) == wholeTable; }) && ! wtUndo->isEnabled(), "back to the table as it was opened");
        }

        // ---- the name, and whose Command-Z it is
        click (at (*nameBox));
        type ("Test Table");
        expect (nameBox->getText() == "Test Table", "the name can be typed over (" + nameBox->getText() + ")");
        drag (at (*wave, 0.3f, 0.6f), at (*wave, 0.5f, 0.2f));
        expect (waitFor ([&] { return heard() != nullptr && fingerprint (heard()) != wholeTable; }), "(a stroke after the typing)");
        press (undoKey);
        expect (waitFor ([&] { return fingerprint (heard()) == wholeTable; }) && nameBox->getText() == "Test Table",
                "after drawing, Command-Z takes back the stroke and leaves the name alone");
        press (redoKey);
        expect (waitFor ([&] { return heard() != nullptr && fingerprint (heard()) != wholeTable; }), "(the stroke again)");
        const auto finished = heardNow();

        // ---- a file of it
        auto* save = buttonSaying (*wt, "SAVE AS FILE");
        const juce::File file = Library::wavetableDir().getChildFile ("Test Table.wav");
        expect (save != nullptr && ! file.exists(), "there is a button to save the table as a file");
        if (save != nullptr)
        {
            click (at (*save));
            expect (file.existsAsFile(), "SAVE AS FILE writes it into the wavetable folder");
            juce::String error;
            const auto back = Library::instance().tableFromFile (file, error);
            expect (back != nullptr && back->numFrames() == own->numFrames() && fingerprint (back) == finished,
                    "and the file reads back as the same table" + (error.isNotEmpty() ? " (" + error + ")" : juce::String()));
            const auto written = file.getLastModificationTime();
            click (at (*save));
            expect (save->getButtonText() == "REPLACE FILE?" && file.getLastModificationTime() == written, "a file that is already there is asked about first");
            click (at (*save));
            expect (save->getButtonText() == "SAVE AS FILE" && file.existsAsFile(), "and replaced on the second press");
        }

        // ---- cancelling
        auto* cancel = buttonSaying (*wt, "CANCEL");
        auto* apply = buttonSaying (*wt, "APPLY");
        expect (cancel != nullptr && apply != nullptr, "there are CANCEL and APPLY buttons");
        if (cancel == nullptr || apply == nullptr)
            return finish();
        click (at (*cancel));
        expect (editorOpen() && cancel->getButtonText() == "DISCARD?", "CANCEL asks before it throws a drawing away");
        drag (at (*wave, 0.7f, 0.4f), at (*wave, 0.8f, 0.6f));
        expect (cancel->getButtonText() == "CANCEL", "and forgets the question when the drawing goes on");
        expect (waitFor ([&] { return heard() != nullptr && fingerprint (heard()) != finished; }), "(what is heard has followed)");
        const auto applied = heardNow();

        // ---- applying
        click (at (*apply));
        expect (waitFor (closed), "APPLY closes the editor, and the listening ends");
        wt = wave = bars = hear = nullptr;      // (gone)
        nameBox = nullptr;
        wtUndo = wtRedo = nullptr;
        {
            const Patch now = proc.patch();
            const auto res = proc.resources();
            expect (now.osc[0].table == "user:Test Table" && now.userTables.count ("Test Table") == 1, "the oscillator plays the new table, and the sound carries it");
            expect (res != nullptr && res->table[0] != nullptr && fingerprint (res->table[0]) == applied, "exactly as it was heard in the editor");
            expect (proc.undoName() == "Osc A Wavetable", "as one step (" + proc.undoName() + ")");
        }
        click (at (*undoButton));
        expect (proc.patch().osc[0].table == ownTable && proc.patch().userTables.empty() && proc.resources()->table[0] == own,
                "undo in the top bar gives the oscillator its old table back");
        click (at (*redoButton));
        expect (proc.patch().osc[0].table == "user:Test Table" && fingerprint (proc.resources()->table[0]) == applied, "and redo the new one");

        // ---- opening a table of one's own, and Escape
        click (at (*editButton));
        nameBox = dynamic_cast<juce::TextEditor*> (withId (stage, "wavetableName"));
        expect (editorOpen() && nameBox != nullptr && nameBox->getText() == "Test Table", "a table of your own opens under its own name");
        press (juce::KeyPress (juce::KeyPress::escapeKey));
        expect (waitFor (closed), "Escape closes an editor in which nothing was changed, at once");

        click (at (*editButton));
        wave = withId (stage, "wavetableWave");
        expect (editorOpen() && wave != nullptr, "(open again)");
        if (wave != nullptr)
        {
            drag (at (*wave, 0.2f, 0.2f), at (*wave, 0.4f, 0.8f));
            press (juce::KeyPress (juce::KeyPress::escapeKey));
            auto* cancelNow = buttonSaying (stage, "DISCARD?");
            expect (editorOpen() && cancelNow != nullptr, "with a drawing in it, Escape asks first");
            press (juce::KeyPress (juce::KeyPress::escapeKey));
            expect (waitFor (closed), "and closes on the second press");
            expect (proc.patch().osc[0].table == "user:Test Table" && fingerprint (proc.resources()->table[0]) == applied && proc.undoName() == "Osc A Wavetable",
                    "a drawing that was thrown away has changed nothing");
        }

        // ---- a new table from nothing
        cnoidal->showWavetableEditor (0, true);
        settle();
        wt = withId (stage, "wavetableEditor");
        wave = withId (stage, "wavetableWave");
        bars = withId (stage, "wavetableBars");
        nameBox = dynamic_cast<juce::TextEditor*> (withId (stage, "wavetableName"));
        wtUndo = dynamic_cast<juce::Button*> (withId (stage, "wavetableUndo"));
        wtRedo = dynamic_cast<juce::Button*> (withId (stage, "wavetableRedo"));
        expect (wt != nullptr && wave != nullptr && bars != nullptr && nameBox != nullptr && wtUndo != nullptr && wtRedo != nullptr
                 && nameBox->getText() == "My Wavetable", "a new table starts under the name My Wavetable");
        if (wt != nullptr && wave != nullptr && bars != nullptr && wtUndo != nullptr && wtRedo != nullptr)
        {
            expect (waitFor ([&] { return heard() != nullptr; }) && heard()->numFrames() == 1, "as a single frame");
            const auto sine = heardNow();
            drag (at (*bars, 0.05f, 0.8f), at (*bars, 0.5f, 0.3f));
            expect (waitFor ([&] { return heard() != nullptr && fingerprint (heard()) != sine; }), "dragging over the bars sets the harmonics");
            const auto barred = heardNow();
            click (at (*wtUndo));
            expect (waitFor ([&] { return fingerprint (heard()) == sine; }) && wtRedo->isEnabled(), "which is one step as well");
            if (auto* sineButton = buttonSaying (*wt, "SINE"))
            {
                click (at (*sineButton));
                expect (wtRedo->isEnabled() && ! wtUndo->isEnabled(), "a button that changes nothing leaves no step, and does not take away what can be redone");
            }
            click (at (*wtRedo));
            expect (waitFor ([&] { return fingerprint (heard()) == barred; }), "so it can still be redone");
            if (auto* saw = buttonSaying (*wt, "SAW"))
            {
                click (at (*saw));
                expect (waitFor ([&] { const auto h = fingerprint (heard()); return h != barred && h != sine; }) && ! wtRedo->isEnabled(), "a shape button replaces the frame");
            }
        }
        // (the window goes while the editor is open and its table is still being listened to)
    }
    expect (proc.previewedTable (0) == nullptr, "closing the window ends the listening too");
    expect (proc.patch().osc[0].table == "user:Test Table", "and leaves the sound as it was");

    return finish();
}

// =============================================================================================
// Text to sound (development prototype). A model running on this computer turns a typed
// description into changes to a sound: see Source/Assist. scripts/ai-server.sh starts the model.
// =============================================================================================
// How long a note of this sound has to be held before it has fully arrived, in seconds, when that
// is longer than the bank's usual phrase holds one (4 s); otherwise 0. A riser with an eight second
// attack is still at half level after four, so levelling it on the usual phrase would set it far
// too loud. Counted: the amp envelope, and every other envelope that a route puts to use.
double slowStart (const assist::Sound& sound)
{
    using namespace cno;
    double longest = 0.0;
    for (int e = 0; e < kNumEnvs; ++e)
    {
        bool used = e == 0;
        for (int i = 0; i < sound.patch.matrix.count; ++i)
            used = used || sound.patch.matrix.c[i].source == ModSrc::Env1 + e || sound.patch.matrix.c[i].via == ModSrc::Env1 + e;
        if (used)
            longest = juce::jmax (longest, (double) sound.values[envParam (e, EnvP::Delay)] + (double) sound.values[envParam (e, EnvP::Attack)]
                                             + (double) sound.values[envParam (e, EnvP::Hold)]);
    }
    return longest > 3.5 ? juce::jmin (longest + 0.5, 30.0) : 0.0;
}

// Plays a sound the way the factory bank is levelled and surveyed: its master volume is set to
// the bank's loudness target, then one held note is measured.
assist::Heard hear (Host& host, assist::Sound& sound)
{
    assist::Heard h;
    if (host.proc.applyState (sound.toVar(), true).isNotEmpty())
        return h;
    h.played = true;

    host.proc.setValue (cno::pid::MasterVolume, 0.0f);
    host.proc.setValue (cno::pid::LimiterOn, 0.0f);
    const Audition a = audition (host, sound.patch.category, slowStart (sound));
    h.finite = a.finite;
    h.silent = ! a.finite || a.loud < 1.0e-4f;
    if (h.silent)
        return h;

    const float targetLoud = juce::Decibels::decibelsToGain (kTargetLoudness);
    const float targetPeak = juce::Decibels::decibelsToGain (kTargetPeak);
    const float wanted = juce::Decibels::gainToDecibels (juce::jmin (targetLoud / a.loud, targetPeak / a.peak));
    const float master = std::round (juce::jlimit (-24.0f, cno::paramInfo (cno::pid::MasterVolume).max, wanted) * 10.0f) / 10.0f;
    sound.values[cno::pid::MasterVolume] = master;
    h.loudDb = juce::Decibels::gainToDecibels (a.loud) + master;
    h.peakDb = juce::Decibels::gainToDecibels (a.peak) + master;

    if (host.proc.applyState (sound.toVar(), true).isNotEmpty())
    {
        h.played = false;
        return h;
    }
    const Measured m = measureNote (host, sound.patch.category, -1);
    h.speakMs = m.speak * 1000.0;
    h.tailSeconds = m.tail;
    h.centreHz = m.centre;
    h.pitchOffset = m.offset;
    h.clarity = m.clarity;
    return h;
}

// The factory bank as sounds a conversation can start from.
std::vector<assist::CatalogEntry> factoryCatalog (CnoidalProcessor& proc)
{
    std::vector<assist::CatalogEntry> entries;
    for (const auto& info : proc.presets.presets())
    {
        if (! info.factory) continue;
        juce::String error;
        assist::Sound sound;
        if (assist::Sound::fromVar (proc.presets.load (info, error), sound, error))
            entries.push_back ({ info.name, info.category, sound.patch.notes, sound });
    }
    return entries;
}

// A few seconds of the sound now loaded, played the way its category usually is, for listening to.
// `held` (seconds, from slowStart) plays one long note or chord instead, for a sound that needs it.
void playDemo (Host& host, const juce::String& category, std::vector<float>& l, std::vector<float>& r, double held = 0.0)
{
    const bool low = category == "Bass" || category == "Drums";
    const bool mono = low || category == "Lead" || category == "FX";
    const bool sustained = category == "Pad" || category == "Strings" || category == "Texture" || category == "Vocal" || category == "Brass"
                        || category == "Arp" || category == "Sequence" || category == "FX";
    const int root = low ? 36 : (category == "Lead" || category == "Bells" || category == "Pluck" ? 60 : 48);
    const auto blocks = [] (double seconds) { return (int) (seconds * kRate / kBlock); };
    const auto play = [&] (std::initializer_list<int> notes, double down, double gap)
    {
        for (int n : notes) host.noteOn (root + n, 0.8f);
        host.run (blocks (down), &l, &r);
        for (int n : notes) host.noteOff (root + n);
        host.run (blocks (gap), &l, &r);
    };

    host.proc.reset();
    host.run (8);
    if (held > 0.0)
    {
        if (mono) play ({ 0 }, held, 0.0);
        else      play ({ 0, 7, 12, 16 }, held, 0.0);
    }
    else if (sustained)
    {
        if (mono) { play ({ 0 }, 2.0, 0.3); play ({ 7 }, 2.0, 0.0); }
        else      { play ({ 0, 7, 12, 16 }, 4.0, 0.0); }
    }
    else
    {
        for (int n : { 0, 3, 7, 12 }) play ({ n }, 0.32, 0.08);
        if (mono) play ({ 0 }, 0.9, 0.0);
        else      play ({ 0, 7, 12, 16 }, 0.9, 0.0);
    }
    host.run (blocks (2.5), &l, &r);
}

// Everything one text-to-sound session needs: the synth to play results on, the model, and the
// folder its sounds are written to.
struct Studio
{
    explicit Studio (const juce::StringArray& args)
        : client (option (args, "--server", assist::LocalServerClient::defaultUrl())),
          designer (client, factoryCatalog (host.proc), [this] (assist::Sound& s) { return hear (host, s); })
    {
        const juce::String out = option (args, "--out");
        folder = out.isNotEmpty() ? juce::File::getCurrentWorkingDirectory().getChildFile (out)
                                  : Library::userRoot().getChildFile ("AI Sessions").getChildFile (juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H.%M.%S"));
    }

    // Writes the sound as a preset and as a short audio file. Returns the preset; `audio` gets the other.
    juce::File write (const assist::Sound& sound, juce::File& audio)
    {
        folder.createDirectory();
        const juce::String stem = juce::String (++written).paddedLeft ('0', 2) + " " + PresetManager::legalName (sound.patch.name);
        const juce::File preset = folder.getChildFile (stem + PresetManager::fileExtension());
        preset.replaceWithText (juce::JSON::toString (sound.toVar(), false));

        std::vector<float> l, r;
        audio = folder.getChildFile (stem + ".wav");
        if (host.proc.applyState (sound.toVar(), true).isEmpty())
        {
            playDemo (host, sound.patch.category, l, r, slowStart (sound));
            writeWav (audio, l, r);
        }
        return preset;
    }

    Host host;
    assist::LocalServerClient client;
    assist::SoundDesigner designer;
    juce::File folder;
    int written = 0;
};

// Dots while the model writes, so a wait of a minute does not look like a hang.
struct ProgressDots
{
    void operator() (const juce::String& newStage, const juce::String& text)
    {
        if (newStage != stage)
        {
            end();
            stage = newStage;
            std::cout << (stage == "start" ? "Choosing a starting point " : (stage == "write" ? "Writing the sound " : "Repairing ")) << std::flush;
        }
        for (; shown + 60 <= text.length(); shown += 60)
            std::cout << "." << std::flush;
    }

    void end()
    {
        if (stage.isNotEmpty()) std::cout << std::endl;
        stage.clear();
        shown = 0;
    }

    juce::String stage;
    int shown = 0;
};

void printTurn (const assist::Turn& turn, const assist::Sound& sound)
{
    if (turn.startedFrom.isNotEmpty())
        std::cout << "Started from: " << turn.startedFrom << std::endl;
    std::cout << "Sound: " << sound.patch.name << " (" << sound.patch.category << ")" << std::endl
              << "Plan:  " << turn.report.plan << std::endl
              << "Notes: " << sound.patch.notes << std::endl
              << "Changed " << turn.report.changes.size() << ":" << std::endl;
    for (const auto& c : turn.report.changes)
        std::cout << "  " << c << std::endl;
    if (! turn.report.dropped.isEmpty())
    {
        std::cout << "Could not use:" << std::endl;
        for (const auto& d : turn.report.dropped) std::cout << "  " << d << std::endl;
    }
    std::cout << "Measured: " << turn.heard.asText() << std::endl;
    if (turn.heard.played && ! turn.heard.silent)
        std::cout << "Level: " << juce::String (turn.heard.loudDb, 1) << " dB, peaks at " << juce::String (turn.heard.peakDb, 1) << " dB" << std::endl;
    if (! turn.problems.isEmpty())
    {
        std::cout << "Still wrong after " << turn.repairs << " repair(s):" << std::endl;
        for (const auto& p : turn.problems) std::cout << "  " << p << std::endl;
    }
    else if (turn.repairs > 0)
    {
        std::cout << "Repaired " << turn.repairs << " time(s). It was sent back for:" << std::endl;
        for (const auto& p : turn.repaired) std::cout << "  " << p << std::endl;
    }
    std::cout << "Took " << juce::String (turn.seconds, 1) << " s: " << turn.calls << " model call(s) lasting " << juce::String (turn.modelSeconds, 1)
              << " s; read " << turn.promptTokens << " tokens, reused " << turn.cachedTokens << ", wrote " << turn.replyTokens << std::endl;
}

bool modelIsReady (Studio& studio)
{
    juce::String detail;
    const bool ready = studio.client.isReady (detail);
    std::cout << detail << std::endl;
    return ready;
}

// The model reads the reference once and the server keeps it, so every request after is quick to start.
bool readReference (Studio& studio)
{
    std::cout << "The model is reading Cnoidal's reference (once per server start; later runs reuse it) ... " << std::flush;
    const assist::ModelReply warm = studio.designer.warmUp();
    std::cout << (warm.ok ? juce::String (warm.seconds, 1) + " s (" + juce::String (warm.promptTokens) + " tokens read, " + juce::String (warm.cachedTokens) + " reused)"
                          : "failed: " + warm.error) << std::endl;
    return warm.ok;
}

// CnoidalTool ask "<description>" [--from "<preset>"] [--out <folder>] [--server <url>]
int ask (const juce::StringArray& args)
{
    if (args.size() < 2 || args[1].startsWith ("--"))
    {
        std::cout << "usage: CnoidalTool ask \"<description>\" [--from \"<preset>\"] [--out <folder>] [--server <url>]" << std::endl;
        return 2;
    }

    Studio studio (args);
    if (! modelIsReady (studio))
        return 1;

    if (const juce::String from = option (args, "--from"); from.isNotEmpty())
    {
        const int index = studio.host.proc.presets.indexOf (from, {});
        juce::String error;
        assist::Sound sound;
        if (index < 0 || ! assist::Sound::fromVar (studio.host.proc.presets.load (studio.host.proc.presets.presets().getReference (index), error), sound, error))
        {
            std::cout << "No preset called " << from << std::endl;
            return 1;
        }
        studio.designer.startFrom (sound);
    }

    ProgressDots dots;
    const assist::Turn turn = studio.designer.ask (args[1], std::ref (dots));
    dots.end();
    if (! turn.ok)
    {
        std::cout << "Failed: " << turn.error << std::endl;
        return 1;
    }

    printTurn (turn, studio.designer.sound());
    juce::File audio;
    const juce::File preset = studio.write (studio.designer.sound(), audio);
    std::cout << "Preset: " << preset.getFullPathName() << std::endl << "Audio:  " << audio.getFullPathName() << std::endl;
    return turn.problems.isEmpty() ? 0 : 3;
}

// CnoidalTool chat [--out <folder>] [--server <url>]
int chat (const juce::StringArray& args)
{
    Studio studio (args);
    if (! modelIsReady (studio) || ! readReference (studio))
        return 1;

    std::cout << std::endl << "Describe a sound, then keep typing to change it." << std::endl
              << "/new starts another sound, /undo takes back the last change, /show lists the current sound, /play plays it," << std::endl
              << "/save files it in your presets under AI, /quit ends. Sounds are written to " << studio.folder.getFullPathName() << std::endl;

    juce::File lastAudio;
    std::string typed;
    for (;;)
    {
        std::cout << std::endl << (studio.designer.hasSound() ? studio.designer.sound().patch.name + " > " : juce::String ("new sound > ")) << std::flush;
        if (! std::getline (std::cin, typed))
            break;
        const juce::String line = juce::String::fromUTF8 (typed.c_str()).trim();
        if (line.isEmpty())
            continue;

        if (line == "/quit" || line == "/exit")
            break;
        if (line == "/new")
        {
            studio.designer.startNew();
            continue;
        }
        if (line == "/undo")
        {
            std::cout << (studio.designer.undo() ? "Back to " + studio.designer.sound().patch.name : juce::String ("Nothing to take back.")) << std::endl;
            continue;
        }
        if (line == "/show" || line == "/play" || line == "/save")
        {
            if (! studio.designer.hasSound())
            {
                std::cout << "There is no sound yet." << std::endl;
            }
            else if (line == "/show")
            {
                std::cout << assist::describe (studio.designer.sound()) << "measured: " << studio.designer.heard().asText() << std::endl;
            }
            else if (line == "/play")
            {
                juce::ChildProcess player;
                if (lastAudio.existsAsFile() && player.start (juce::StringArray { "/usr/bin/afplay", lastAudio.getFullPathName() }))
                    player.waitForProcessToFinish (30000);
                else
                    std::cout << "Could not play " << lastAudio.getFullPathName() << std::endl;
            }
            else
            {
                juce::String error;
                const assist::Sound& sound = studio.designer.sound();
                const juce::File file = studio.host.proc.presets.save (sound.patch.name, "AI", sound.toVar(), error);
                std::cout << (error.isEmpty() ? "Saved as " + file.getFullPathName() : "Could not save: " + error) << std::endl;
            }
            continue;
        }
        if (line.startsWith ("/"))
        {
            std::cout << "Commands: /new /undo /show /play /save /quit" << std::endl;
            continue;
        }

        ProgressDots dots;
        const assist::Turn turn = studio.designer.ask (line, std::ref (dots));
        dots.end();
        if (! turn.ok)
        {
            std::cout << "Failed: " << turn.error << std::endl;
            continue;
        }
        printTurn (turn, studio.designer.sound());
        const juce::File preset = studio.write (studio.designer.sound(), lastAudio);
        std::cout << "Preset: " << preset.getFileName() << "   Audio: " << lastAudio.getFileName() << "   (/play to hear it)" << std::endl;
    }
    return 0;
}

juce::String htmlText (const juce::String& text)
{
    return text.replace ("&", "&amp;").replace ("<", "&lt;").replace (">", "&gt;").replace ("\"", "&quot;");
}

// CnoidalTool ask-batch <descriptions file> <out folder> [--server <url>]
// One description per line. A line that starts with > changes the sound of the line before it.
// Writes every preset and audio file, a table of timings and measurements, and a page to listen from.
int askBatch (const juce::StringArray& args)
{
    if (args.size() < 3)
    {
        std::cout << "usage: CnoidalTool ask-batch <descriptions file> <out folder> [--server <url>]" << std::endl;
        return 2;
    }
    const juce::File list = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    if (! list.existsAsFile())
    {
        std::cout << "No file called " << args[1] << std::endl;
        return 2;
    }

    juce::StringArray studioArgs (args);
    studioArgs.add ("--out");
    studioArgs.add (args[2]);
    Studio studio (studioArgs);
    if (! modelIsReady (studio) || ! readReference (studio))
        return 1;

    juce::String table = "number,kind,request,started from,name,category,seconds,model seconds,calls,repairs,tokens read,tokens reused,tokens written,"
                         "changes,could not use,problems left,loud dB,peak dB,speaks ms,tail s,centre Hz,centre Hz before,speaks ms before,tail s before,sent back for\n";
    juce::String page = "<!doctype html><html><head><meta charset=\"utf-8\"><title>Cnoidal text to sound</title><style>"
                        "body{font:15px/1.45 -apple-system,sans-serif;max-width:980px;margin:32px auto;padding:0 20px;color:#111}"
                        "section{border-top:1px solid #ccc;padding:14px 0}h2{font-size:17px;margin:0 0 4px}"
                        ".follow{margin-left:36px}.small{color:#555;font-size:13px}.bad{color:#b00020}audio{width:100%;margin:8px 0}"
                        "</style></head><body><h1>Cnoidal text to sound</h1><p class=\"small\">Model: " + htmlText (studio.client.name()) + "</p>\n";

    int number = 0, failed = 0, withProblems = 0, fresh = 0, followUps = 0;
    double freshSeconds = 0.0, followSeconds = 0.0;

    for (const auto& raw : juce::StringArray::fromLines (list.loadFileAsString()))
    {
        juce::String line = raw.trim();
        if (line.isEmpty() || line.startsWith ("#"))
            continue;
        const bool follow = line.startsWith (">") && studio.designer.hasSound();
        if (line.startsWith (">")) line = line.substring (1).trim();
        if (! follow) studio.designer.startNew();

        ++number;
        const assist::Heard before = studio.designer.heard();
        std::cout << std::endl << "[" << number << "] " << (follow ? "  then: " : "") << line << std::endl;
        ProgressDots dots;
        const assist::Turn turn = studio.designer.ask (line, std::ref (dots));
        dots.end();

        if (! turn.ok)
        {
            ++failed;
            std::cout << "Failed: " << turn.error << std::endl;
            table << number << "," << (follow ? "follow-up" : "new") << "," << line.quoted() << ",,,,,,,,,,,,,FAILED: " << turn.error.quoted() << "\n";
            page << "<section" << (follow ? " class=\"follow\"" : "") << "><h2>" << number << ". " << htmlText (line) << "</h2><p class=\"bad\">Failed: " << htmlText (turn.error) << "</p></section>\n";
            continue;
        }

        const assist::Sound& sound = studio.designer.sound();
        printTurn (turn, sound);
        juce::File audio;
        studio.write (sound, audio);

        if (follow) { ++followUps; followSeconds += turn.seconds; } else { ++fresh; freshSeconds += turn.seconds; }
        if (! turn.problems.isEmpty()) ++withProblems;

        table << number << "," << (follow ? "follow-up" : "new") << "," << line.quoted() << "," << turn.startedFrom.quoted() << "," << sound.patch.name.quoted() << ","
              << sound.patch.category << "," << juce::String (turn.seconds, 1) << "," << juce::String (turn.modelSeconds, 1) << "," << turn.calls << "," << turn.repairs << ","
              << turn.promptTokens << "," << turn.cachedTokens << "," << turn.replyTokens << "," << turn.report.changes.size() << "," << turn.report.dropped.size() << ","
              << turn.problems.joinIntoString ("; ").quoted() << "," << juce::String (turn.heard.loudDb, 1) << "," << juce::String (turn.heard.peakDb, 1) << ","
              << juce::String (juce::roundToInt (turn.heard.speakMs)) << "," << juce::String (turn.heard.tailSeconds, 1) << "," << juce::String (juce::roundToInt (turn.heard.centreHz)) << ","
              << (follow ? juce::String (juce::roundToInt (before.centreHz)) : juce::String()) << "," << (follow ? juce::String (juce::roundToInt (before.speakMs)) : juce::String()) << ","
              << (follow ? juce::String (before.tailSeconds, 1) : juce::String()) << "," << turn.repaired.joinIntoString ("; ").quoted() << "\n";

        page << "<section" << (follow ? " class=\"follow\"" : "") << "><h2>" << number << ". " << htmlText (line) << "</h2>"
             << "<div><b>" << htmlText (sound.patch.name) << "</b> (" << htmlText (sound.patch.category) << ")"
             << (turn.startedFrom.isNotEmpty() ? ", started from " + htmlText (turn.startedFrom) : juce::String()) << "</div>"
             << "<audio controls preload=\"none\" src=\"" << juce::URL::addEscapeChars (audio.getFileName(), false) << "\"></audio>"
             << "<div>" << htmlText (turn.report.plan) << "</div>"
             << "<div class=\"small\">" << htmlText (sound.patch.notes) << "</div>"
             << "<div class=\"small\">" << turn.report.changes.size() << " changes, " << juce::String (juce::roundToInt (turn.seconds)) << " s"
             << (turn.repairs > 0 ? ", repaired " + juce::String (turn.repairs) + " time(s)" : juce::String()) << ". Measured: " << htmlText (turn.heard.asText()) << "</div>";
        if (follow)
            page << "<div class=\"small\">Before this change: energy centre " << juce::String (juce::roundToInt (before.centreHz)) << " Hz, speaks in " << juce::String (juce::roundToInt (before.speakMs))
                 << " ms, rings " << juce::String (before.tailSeconds, 1) << " s.</div>";
        if (! turn.repaired.isEmpty())
            page << "<div class=\"small\">Sent back for: " << htmlText (turn.repaired.joinIntoString ("; ")) << "</div>";
        if (! turn.problems.isEmpty())
            page << "<div class=\"bad\">Still wrong: " << htmlText (turn.problems.joinIntoString ("; ")) << "</div>";
        if (! turn.report.dropped.isEmpty())
            page << "<div class=\"small\">Could not use: " << htmlText (turn.report.dropped.joinIntoString ("; ")) << "</div>";
        page << "</section>\n";
    }

    page << "</body></html>\n";
    studio.folder.createDirectory();
    studio.folder.getChildFile ("results.csv").replaceWithText (table);
    studio.folder.getChildFile ("index.html").replaceWithText (page);

    std::cout << std::endl << number << " requests: " << failed << " failed, " << withProblems << " finished with problems left." << std::endl;
    if (fresh > 0)     std::cout << "New sounds: " << juce::String (freshSeconds / fresh, 1) << " s each on average (" << fresh << ")." << std::endl;
    if (followUps > 0) std::cout << "Follow-ups: " << juce::String (followSeconds / followUps, 1) << " s each on average (" << followUps << ")." << std::endl;
    std::cout << "Results in " << studio.folder.getFullPathName() << " (index.html to listen, results.csv for the numbers)." << std::endl;
    return failed == 0 ? 0 : 1;
}

// CnoidalTool assist-show reference|grammar|system|describe "<preset>"
// Prints what the model is given, for reading and for checking the grammar with other tools.
int assistShow (const juce::StringArray& args)
{
    const juce::String what = args[1];
    if (what == "reference") { std::cout << assist::referenceText() << std::endl; return 0; }
    if (what == "grammar")   { std::cout << assist::replyGrammar() << std::flush; return 0; }

    Host host;
    if (what == "system")
    {
        assist::ScriptedClient nobody;
        std::cout << assist::SoundDesigner (nobody, factoryCatalog (host.proc), {}).systemText() << std::endl;
        return 0;
    }
    if (what == "describe" || what == "reply")
    {
        const int index = host.proc.presets.indexOf (args[2], {});
        juce::String error;
        assist::Sound sound;
        if (index < 0 || ! assist::Sound::fromVar (host.proc.presets.load (host.proc.presets.presets().getReference (index), error), sound, error))
        {
            std::cout << "No preset called " << args[2] << std::endl;
            return 1;
        }
        if (what == "describe") std::cout << assist::describe (sound) << std::flush;
        else                    std::cout << juce::JSON::toString (assist::differenceAsReply (assist::Sound(), sound), true) << std::endl;
        return 0;
    }
    std::cout << "usage: CnoidalTool assist-show reference|grammar|system|describe \"<preset>\"|reply \"<preset>\"" << std::endl;
    return 2;
}

// ---- a reader for the small part of GBNF that the setting names are written in -----------------
// Quoted text, groups, choices and rule names: enough for the test to ask the grammar itself
// which settings it admits, instead of trusting the code that wrote it.
struct GrammarExpr
{
    enum class Kind { Text, Rule, Seq, Alt };
    Kind kind = Kind::Seq;
    juce::String text;                                                   // Text: the characters. Rule: the rule's name
    std::vector<GrammarExpr> parts;
};

struct GrammarReader
{
    explicit GrammarReader (const juce::String& source) : src (source) {}

    juce::juce_wchar peek()
    {
        while (pos < src.length() && src[pos] == ' ') ++pos;
        return pos < src.length() ? src[pos] : 0;
    }

    GrammarExpr alt()
    {
        GrammarExpr a;
        a.kind = GrammarExpr::Kind::Alt;
        a.parts.push_back (seq());
        while (peek() == '|') { ++pos; a.parts.push_back (seq()); }
        return a.parts.size() == 1 ? a.parts.front() : a;
    }

    GrammarExpr seq()
    {
        GrammarExpr s;
        for (;;)
        {
            const auto c = peek();
            if (c == 0 || c == '|' || c == ')') break;
            GrammarExpr item;
            if (c == '"')
            {
                item.kind = GrammarExpr::Kind::Text;
                for (++pos; pos < src.length() && src[pos] != '"'; ++pos)
                {
                    if (src[pos] == '\\') ++pos;
                    item.text << juce::String::charToString (src[pos]);
                }
                ++pos;
            }
            else if (c == '(')
            {
                ++pos;
                item = alt();
                if (peek() == ')') ++pos;
            }
            else
            {
                item.kind = GrammarExpr::Kind::Rule;
                while (pos < src.length() && (juce::CharacterFunctions::isLetterOrDigit (src[pos]) || src[pos] == '-'))
                    item.text << juce::String::charToString (src[pos++]);
                if (item.text.isEmpty()) { ++pos; continue; }             // something this reader does not know: skip it
            }
            s.parts.push_back (item);
        }
        return s;
    }

    const juce::String& src;
    int pos = 0;
};

// Whether `input` from `at` reads as `e`; what follows is handed to `rest`. A rule name stands
// for a value: the input spells it as <name> (ws reads as nothing).
bool reads (const GrammarExpr& e, const juce::String& input, int at, const std::function<bool (int)>& rest);

bool readsFrom (const GrammarExpr& e, size_t part, const juce::String& input, int at, const std::function<bool (int)>& rest)
{
    if (part == e.parts.size())
        return rest (at);
    return reads (e.parts[part], input, at, [&] (int next) { return readsFrom (e, part + 1, input, next, rest); });
}

bool reads (const GrammarExpr& e, const juce::String& input, int at, const std::function<bool (int)>& rest)
{
    switch (e.kind)
    {
        case GrammarExpr::Kind::Text:
            return input.substring (at, at + e.text.length()) == e.text && rest (at + e.text.length());
        case GrammarExpr::Kind::Rule:
        {
            if (e.text == "ws") return rest (at);
            const juce::String mark = "<" + e.text + ">";
            return input.substring (at, at + mark.length()) == mark && rest (at + mark.length());
        }
        case GrammarExpr::Kind::Alt:
            for (const auto& p : e.parts)
                if (reads (p, input, at, rest)) return true;
            return false;
        case GrammarExpr::Kind::Seq:
            break;
    }
    return readsFrom (e, 0, input, at, rest);
}

juce::String grammarRule (const juce::String& grammar, const juce::String& name)
{
    for (const auto& line : juce::StringArray::fromLines (grammar))
        if (line.startsWith (name + " ::= "))
            return line.fromFirstOccurrenceOf (" ::= ", false, false);
    return {};
}

// CnoidalTool assist-check
// The text-to-sound code checked without a model: what the grammar admits, that a reply can
// express every factory sound, and a whole conversation run on prepared replies.
int assistCheck (const juce::StringArray& args)
{
    const bool verbose = args.contains ("--verbose");
    int problems = 0, checks = 0;
    const auto expect = [&] (bool ok, const juce::String& what)
    {
        ++checks;
        if (! ok)
        {
            ++problems;
            std::cout << "FAIL " << what << std::endl;
        }
        else if (verbose)
        {
            std::cout << "ok   " << what << std::endl;
        }
    };

    const auto near = [] (float a, float b, float tolerance = 1.0e-3f) { return std::abs (a - b) <= tolerance; };

    Host host;
    const auto catalog = factoryCatalog (host.proc);
    expect (catalog.size() > 100, "the factory sounds load as starting points");

    const auto& table = cno::paramTable();
    static const juce::StringArray hidden { "master_volume", "master_tune", "limiter_on", "oversample", "mpe_on", "mpe_bend", "macro1", "macro2", "macro3", "macro4" };

    // ---- the grammar admits every setting the model is offered, with a value of the right kind, and nothing else
    {
        const juce::String grammar = assist::replyGrammar();
        const juce::String settingRule = grammarRule (grammar, "setting"), routeRule = grammarRule (grammar, "route");
        expect (settingRule.isNotEmpty() && routeRule.isNotEmpty() && grammarRule (grammar, "root").isNotEmpty(), "the grammar has its main rules");

        GrammarReader reader (settingRule);
        const GrammarExpr setting = reader.alt();
        const auto admits = [&setting] (const juce::String& text)
        {
            return reads (setting, text, 0, [&text] (int end) { return end == text.length(); });
        };

        int offered = 0, missing = 0, wrongKind = 0, badChoices = 0;
        for (const auto& p : table)
        {
            const juce::String id (p.id);
            if (hidden.contains (id))
            {
                expect (! admits ("\"" + id + "\":<num>") && ! admits ("\"" + id + "\":<bool>") && ! admits ("\"" + id + "\":<int>"), id + " is not offered to the model");
                continue;
            }
            ++offered;
            if (p.type != cno::PType::Choice)
            {
                const char* kind = p.type == cno::PType::Bool ? "bool" : (p.type == cno::PType::Int ? "int" : "num");
                if (! admits ("\"" + id + "\":<" + kind + ">")) ++missing;
                for (const char* other : { "bool", "int", "num" })
                    if (juce::String (other) != kind && admits ("\"" + id + "\":<" + other + ">")) ++wrongKind;
                continue;
            }
            juce::String rule;
            for (int n = 0; n < 40 && rule.isEmpty(); ++n)
                if (admits ("\"" + id + "\":<ch" + juce::String (n) + ">")) rule = grammarRule (grammar, "ch" + juce::String (n));
            if (rule.isEmpty()) { ++missing; continue; }
            int listed = 0;
            for (const auto& c : p.choices)
                if (rule.contains ("\"\\\"" + juce::String (c) + "\\\"\"")) ++listed;
            if (listed != (int) p.choices.size() || juce::StringArray::fromTokens (rule, "|", "\"").size() != (int) p.choices.size()) ++badChoices;
        }
        expect (offered == cno::kNumParams - hidden.size(), "every setting but the hidden ten is offered");
        expect (missing == 0, "the grammar admits every offered setting (" + juce::String (missing) + " missing)");
        expect (wrongKind == 0, "and only with a value of its own kind");
        expect (badChoices == 0, "and a choice only with its own names");
        expect (! admits ("\"flt3_cutoff\":<num>") && ! admits ("\"flt1_cutof\":<num>") && ! admits ("\"flt1_cutoffs\":<num>") && ! admits ("\"\":<num>"),
                "a setting that does not exist is not admitted");

        // modulation destinations: exactly the settings that can be modulated
        const juce::String dstPart = routeRule.fromFirstOccurrenceOf ("\"\\\"dst\\\":\" ws \"\\\"\" ", false, false).upToFirstOccurrenceOf (" \",\" ws \"\\\"amt\\\":\"", false, false);
        GrammarReader dstReader (dstPart);
        const GrammarExpr destination = dstReader.alt();
        int wrongDestinations = 0;
        for (const auto& p : table)
        {
            const juce::String text = juce::String (p.id) + "\"";
            const bool admitted = reads (destination, text, 0, [&text] (int end) { return end == text.length(); });
            if (admitted != (p.isModulatable() && ! hidden.contains (juce::String (p.id)))) ++wrongDestinations;
        }
        expect (dstPart.isNotEmpty() && wrongDestinations == 0, "a route may go to exactly the settings that can be modulated");
    }

    // ---- the reference mentions every offered setting, and the hidden ones not as settings
    {
        const juce::String reference = assist::referenceText();
        int unmentioned = 0;
        for (const auto& p : table)
        {
            juce::String shown (p.id);
            for (const char* family : { "osc", "flt", "env", "lfo" })
                if (shown.startsWith (family) && shown.substring (4, 5) == "_")
                    shown = juce::String (family) + "?" + shown.substring (4);
            if (! hidden.contains (juce::String (p.id)) && ! reference.contains ("  " + shown + (p.isModulatable() ? " ~:" : ":"))) ++unmentioned;
        }
        expect (unmentioned == 0, "the reference lists every offered setting (" + juce::String (unmentioned) + " missing)");
        expect (! reference.contains ("  master_volume") && ! reference.contains ("  mpe_on"), "and leaves out the hidden ones");
        expect (reference.contains ("Analog Saw") && reference.contains ("Choir Aah") && reference.contains ("\"1/8 D\"") && reference.contains ("\"Ladder LP24\""),
                "with the wavetables, samples, note lengths and filter types by name");
    }

    // ---- a reply can express every factory sound: its difference from a blank sound, applied to a blank sound, is that sound again
    {
        int different = 0, unusable = 0, drawnShapes = 0;
        juce::String firstProblem;
        for (const auto& entry : catalog)
        {
            const assist::Sound blank;
            assist::Sound rebuilt;
            assist::ApplyReport report;
            juce::String error;
            if (! assist::applyReply (juce::JSON::toString (assist::differenceAsReply (blank, entry.sound), true), rebuilt, report, error) || ! report.dropped.isEmpty())
            {
                ++unusable;
                if (firstProblem.isEmpty()) firstProblem = entry.name + ": " + error + report.dropped.joinIntoString ("; ");
                continue;
            }

            bool same = rebuilt.patch.name == entry.sound.patch.name && rebuilt.patch.category == entry.sound.patch.category && rebuilt.patch.notes == entry.sound.patch.notes;
            juce::String where = same ? juce::String() : juce::String ("its name, category or notes");
            for (int i = 0; i < cno::kNumParams && same; ++i)
                if (std::abs (table[(size_t) i].toNorm (rebuilt.values[i]) - table[(size_t) i].toNorm (entry.sound.values[i])) > 1.0e-6f)
                    { same = false; where = juce::String (table[(size_t) i].id); }
            if (same && rebuilt.patch.matrix.count != entry.sound.patch.matrix.count) { same = false; where = "the number of routes"; }
            for (int i = 0; i < entry.sound.patch.matrix.count && same; ++i)
            {
                const auto& c = entry.sound.patch.matrix.c[i];
                const int j = rebuilt.patch.matrix.find (c.source, c.dest);
                if (j < 0 || std::abs (rebuilt.patch.matrix.c[j].amount - c.amount) > 1.0e-6f || rebuilt.patch.matrix.c[j].bipolar != c.bipolar || rebuilt.patch.matrix.c[j].via != c.via)
                    { same = false; where = "a route to " + juce::String (table[(size_t) c.dest].id); }
            }
            for (int o = 0; o < cno::kNumOscs && same; ++o)
                if (rebuilt.patch.osc[o].table != entry.sound.patch.osc[o].table || rebuilt.patch.osc[o].sample != entry.sound.patch.osc[o].sample)
                    { same = false; where = "an oscillator's wavetable or sample"; }
            for (int m = 0; m < cno::kNumMacros && same; ++m)
                if (rebuilt.patch.macroName[m] != entry.sound.patch.macroName[m]) { same = false; where = "a macro name"; }

            // an LFO shape drawn by hand has no name a reply could use: those are counted, not compared
            for (int l = 0; l < cno::kNumLfos; ++l)
            {
                const auto& a = rebuilt.patch.lfos.shape[l];
                const auto& b = entry.sound.patch.lfos.shape[l];
                bool equal = a.numPoints == b.numPoints;
                for (int k = 0; k < a.numPoints && equal; ++k)
                    equal = std::abs (a.x[k] - b.x[k]) < 1.0e-5f && std::abs (a.y[k] - b.y[k]) < 1.0e-5f && std::abs (a.curve[k] - b.curve[k]) < 1.0e-5f;
                if (! equal) ++drawnShapes;
            }

            if (! same)
            {
                ++different;
                if (firstProblem.isEmpty()) firstProblem = entry.name + ": " + where;
            }
        }
        expect (unusable == 0 && different == 0, "every factory sound can be written as a reply and comes back the same"
                                                    + (firstProblem.isEmpty() ? juce::String() : " (" + juce::String (unusable + different) + " do not, first " + firstProblem + ")"));
        std::cout << "(" << drawnShapes << " LFO shapes in the bank are drawn by hand and cannot be named in a reply)" << std::endl;

        const juce::String described = assist::describe (catalog.front().sound);
        expect (described.contains ("name: " + catalog.front().name) && described.contains ("difference from a blank sound: {") && ! described.contains ("master_volume"),
                "a sound is described by its name and its difference from a blank one, without its level");
    }

    // ---- a conversation on prepared replies: a new sound with slips in it, their repair, a follow-up, undo
    {
        assist::ScriptedClient script;
        script.replies = {
            "{\"start\": \"Init\"}",
            // the model's first try: one value out of range, a setting and a choice that do not exist, a route into a
            // filter that is off, a macro with a name but no route
            "{\"plan\": \"A soft pad.\", \"name\": \"Test Pad\", \"category\": \"Pad\", \"notes\": \"A test. M1 cutoff.\", "
            "\"set\": {\"env1_attack\": 0.5, \"flt1_on\": true, \"flt1_cutoff\": 90000, \"flt9_cutoff\": 100, \"flt1_type\": \"Low Pass\", \"reverb_on\": true}, "
            "\"tables\": {\"A\": \"Analog Saw\", \"B\": \"No Such Table\"}, "
            "\"lfo_shapes\": {\"1\": \"sine\"}, "
            "\"mod\": [{\"src\": \"lfo1\", \"dst\": \"flt2_cutoff\", \"amt\": 0.2, \"bi\": true}, {\"src\": \"env2\", \"dst\": \"voice_mode\", \"amt\": 0.5}], "
            "\"macros\": {\"1\": \"cutoff\"}}",
            // the repair
            "{\"plan\": \"Fixed.\", \"name\": \"Test Pad\", \"category\": \"Pad\", \"notes\": \"A test. M1 cutoff.\", \"set\": {\"flt1_cutoff\": 900}, "
            "\"mod\": [{\"src\": \"lfo1\", \"dst\": \"flt2_cutoff\", \"amt\": 0}, {\"src\": \"macro1\", \"dst\": \"flt1_cutoff\", \"amt\": 0.3}]}",
            // a follow-up that switches every source off, and its repair
            "{\"plan\": \"Darker.\", \"name\": \"Test Pad\", \"category\": \"Pad\", \"notes\": \"A test. M1 cutoff.\", \"set\": {\"oscA_on\": false, \"flt1_cutoff\": 400}}",
            "{\"plan\": \"Back on.\", \"name\": \"Test Pad\", \"category\": \"Pad\", \"notes\": \"A test. M1 cutoff.\", \"set\": {\"oscA_on\": true}}" };

        assist::SoundDesigner designer (script, catalog, [&host] (assist::Sound& s) { return hear (host, s); });
        const assist::Turn first = designer.ask ("a soft pad");

        expect (first.ok && first.startedFrom == "Init" && first.calls == 3 && first.repairs == 1, "a new sound: a starting point, a reply, one repair");
        expect (first.problems.isEmpty(), "after the repair nothing is wrong" + (first.problems.isEmpty() ? juce::String() : " (" + first.problems.joinIntoString ("; ") + ")"));
        expect (first.report.dropped.joinIntoString ("\n").contains ("flt9_cutoff") && first.report.dropped.joinIntoString ("\n").contains ("Low Pass")
                    && first.report.dropped.joinIntoString ("\n").contains ("No Such Table") && first.report.dropped.joinIntoString ("\n").contains ("voice_mode")
                    && first.report.dropped.joinIntoString ("\n").contains ("90000"),
                "what the reply got wrong is reported: a setting, a choice, a wavetable and a route that do not exist, a value out of range");
        if (designer.hasSound())
        {
            const assist::Sound& s = designer.sound();
            expect (s.patch.name == "Test Pad" && s.patch.category == "Pad" && s.patch.osc[0].table == "factory:Analog Saw" && s.patch.osc[1].table == "factory:Basic Shapes",
                    "the name, category and wavetable are taken, the unknown wavetable is not");
            expect (near (s.values[cno::envParam (0, cno::EnvP::Attack)], 0.5f, 1.0e-3f) && s.values[cno::filterParam (0, cno::FltP::On)] > 0.5f
                        && near (s.values[cno::filterParam (0, cno::FltP::Cutoff)], 900.0f, 0.5f) && s.values[cno::pid::ReverbOn] > 0.5f,
                    "the settings are applied, and the repair's value replaces the one out of range");
            expect (s.patch.matrix.count == 1 && s.patch.matrix.find (cno::ModSrc::Macro1, cno::filterParam (0, cno::FltP::Cutoff)) == 0 && s.patch.macroName[0] == "CUTOFF",
                    "the route into the filter that is off is gone, the macro has its route and its name in capitals");
            expect (s.patch.lfos.shape[0].numPoints == cno::LfoShape::sine().numPoints && s.patch.lfos.shape[1].numPoints == cno::LfoShape::triangle().numPoints,
                    "LFO 1 has the shape that was named");
        }
        expect (first.heard.played && ! first.heard.silent && first.heard.finite && first.heard.loudDb > -30.0f && first.heard.peakDb < -2.5f,
                "the sound plays, and its level is set like the factory bank's (" + juce::String (first.heard.loudDb, 1) + " dB, peaks " + juce::String (first.heard.peakDb, 1) + " dB)");
        expect (first.heard.speakMs > 100.0, "its half second of attack shows in the measurement (" + juce::String (juce::roundToInt (first.heard.speakMs)) + " ms)");

        expect (first.repaired.joinIntoString ("\n").contains ("flt2_cutoff is modulated but that filter is off"), "what a repair was asked to put right is kept for the report");

        if (script.seen.size() >= 3)
        {
            expect (script.seen[0].messages.front().text == script.seen[1].messages.front().text && script.seen[1].messages.front().text == script.seen[2].messages.front().text,
                    "every request begins with the same reference text, so a model server can reuse it");
            expect (script.seen[0].grammar.contains ("start") && script.seen[1].grammar == assist::replyGrammar(), "each request carries the grammar its reply must follow");
            expect (script.seen[1].messages.back().text.contains ("a soft pad") && script.seen[1].messages.back().text.contains ("difference from a blank sound"),
                    "the request for the sound holds the musician's words and the current sound");
            expect (script.seen[2].messages.back().text.contains ("flt2_cutoff is modulated but that filter is off")
                        && script.seen[2].messages.back().text.contains ("macro 1 has a name but does nothing"),
                    "the repair request says what the factory bank's rules found");
        }

        const float cutoffBefore = designer.hasSound() ? designer.sound().values[cno::filterParam (0, cno::FltP::Cutoff)] : 0.0f;
        const assist::Turn second = designer.ask ("darker");
        expect (second.ok && second.startedFrom.isEmpty() && second.calls == 2 && second.repairs == 1 && second.problems.isEmpty(),
                "a follow-up changes the same sound; one that goes silent is sent back and repaired");
        if (script.seen.size() >= 5)
        {
            expect (script.seen[3].messages.back().text.contains ("\"darker\"") && script.seen[3].messages.back().text.contains ("- a soft pad")
                        && script.seen[3].messages.back().text.contains ("\"flt1_cutoff\": 900") && script.seen[3].messages.back().text.contains ("measured when played"),
                    "the follow-up request holds the new words, the earlier ones, the sound as it stands and its measurements");
            expect (script.seen[4].messages.back().text.contains ("no oscillator, sub or noise is switched on") && script.seen[4].messages.back().text.contains ("silent"),
                    "the silent sound's repair request says why");
        }
        expect (designer.hasSound() && near (designer.sound().values[cno::filterParam (0, cno::FltP::Cutoff)], 400.0f, 0.5f)
                    && second.heard.centreHz < first.heard.centreHz,
                "darker lowers the cutoff and the measured energy centre (" + juce::String (juce::roundToInt (first.heard.centreHz)) + " to " + juce::String (juce::roundToInt (second.heard.centreHz)) + " Hz)");

        expect (designer.undo() && near (designer.sound().values[cno::filterParam (0, cno::FltP::Cutoff)], cutoffBefore, 0.5f) && ! designer.undo(),
                "undo goes back to the sound before the last request, and no further");

        // a reply that was cut off, three times: the turn fails and the sound stays as it was
        script.replies.push_back ("{\"plan\": \"Half a rep");
        script.replies.push_back ("{\"plan\": \"Half a rep");
        script.replies.push_back ("{\"plan\": \"Half a rep");
        const assist::Turn broken = designer.ask ("something else");
        expect (! broken.ok && broken.error.isNotEmpty() && designer.hasSound() && near (designer.sound().values[cno::filterParam (0, cno::FltP::Cutoff)], cutoffBefore, 0.5f),
                "a reply that cannot be read fails the request and leaves the sound alone");

        const assist::Turn none = designer.ask ("and again");
        expect (! none.ok && none.error.isNotEmpty(), "a model that does not answer fails the request with a reason");
    }

    // ---- a sound that takes longer to arrive than the bank's phrase holds a note is levelled on a longer one
    {
        const auto riser = std::find_if (catalog.begin(), catalog.end(), [] (const assist::CatalogEntry& e) { return e.name == "Riser"; });
        expect (riser != catalog.end(), "the factory bank has the Riser this check starts from");
        if (riser != catalog.end())
        {
            assist::Sound slow = riser->sound;
            slow.values[cno::envParam (0, cno::EnvP::Attack)] = 8.0f;                  // the amp envelope: eight seconds to full level
            const assist::Heard heard = hear (host, slow);

            // played for its whole rise, the way it is meant to be used
            float loudest = 0.0f, peak = 0.0f;
            if (heard.played && host.proc.applyState (slow.toVar(), true).isEmpty())
            {
                host.proc.setValue (cno::pid::LimiterOn, 0.0f);
                std::vector<float> l, r;
                host.proc.reset();
                host.run (8);
                host.noteOn (48, 0.8f);
                host.run ((int) (9.0 * kRate / kBlock), &l, &r);
                host.noteOff (48);
                host.run ((int) (1.0 * kRate / kBlock), &l, &r);

                const size_t window = (size_t) (0.4 * kRate);
                double best = 0.0;
                for (size_t start = 0; start + window <= l.size(); start += window / 4)
                {
                    double sum = 0.0;
                    for (size_t i = start; i < start + window; ++i)
                        sum += 0.5 * ((double) l[i] * l[i] + (double) r[i] * r[i]);
                    best = juce::jmax (best, sum / (double) window);
                }
                loudest = juce::Decibels::gainToDecibels ((float) std::sqrt (best));
                peak = juce::Decibels::gainToDecibels (measure (l, r).peak);
            }
            expect (slowStart (slow) > 8.0 && slowStart (catalog.front().sound) == 0.0 && heard.played && ! heard.silent
                        && loudest < kTargetLoudness + 1.0f && loudest > kTargetLoudness - 8.0f && peak < kTargetPeak + 0.5f,
                    "a riser with an eight second attack, held to its top, sits at the bank's level (" + juce::String (loudest, 1) + " dB, peaks "
                        + juce::String (peak, 1) + " dB)");
        }
    }

    std::cout << checks << " checks, " << problems << " problem(s)" << std::endl;
    return problems == 0 ? 0 : 1;
}

} // namespace

int main (int argc, char* argv[])
{
    const juce::ScopedJuceInitialiser_GUI gui;
    juce::StringArray args;
    for (int i = 1; i < argc; ++i)
        args.add (juce::String::fromUTF8 (argv[i]));

    const juce::String command = args[0];
    if (command == "snapshot") return snapshot (args);
    if (command == "menu")     return menuSample (args);
    if (command == "render")   return render (args);
    if (command == "presets")  return writePresets (args);
    if (command == "check")    return check (args);
    if (command == "state")    return stateRoundTrip (args);
    if (command == "user")     return userPresets (args);
    if (command == "edits")    return edits (args);
    if (command == "ui")       return interfaceChecks (args);
    if (command == "sample")   return sampleInfo (args);
    if (command == "repeat")   return repeatable (args);
    if (command == "survey")   return survey (args);
    if (command == "icon")     return appIcon (args);
    if (command == "ask")          return ask (args);
    if (command == "chat")         return chat (args);
    if (command == "ask-batch")    return askBatch (args);
    if (command == "assist-check") return assistCheck (args);
    if (command == "assist-show")  return assistShow (args);

    std::cout << "usage: CnoidalTool snapshot|render|presets|check|state|user|edits|ui|repeat|survey|icon|ask|chat|ask-batch|assist-check|assist-show ..." << std::endl;
    return 2;
}
