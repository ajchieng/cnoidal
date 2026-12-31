// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - CLAP smoke test. A minimal CLAP host: loads the plug-in binary given on the command
// line, plays a chord through it and checks the audio, the parameter list, and that a setting the host
// moved reaches a second instance through the saved state.
//
//   CnoidalClapSmoke <path to Cnoidal.clap/Contents/MacOS/Cnoidal | Cnoidal.clap>
#include <clap/clap.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

// Opening the plug-in's binary: dlopen on macOS and Linux, LoadLibrary on Windows.
#if defined (_WIN32)
 #define WIN32_LEAN_AND_MEAN
 #define NOMINMAX
 #include <windows.h>
static void* openLibrary (const char* path)               { return (void*) LoadLibraryA (path); }
static void* findSymbol (void* lib, const char* name)     { return (void*) GetProcAddress ((HMODULE) lib, name); }
static const char* lastError()
{
    static char text[64];
    std::snprintf (text, sizeof (text), "Windows error %lu", (unsigned long) GetLastError());
    return text;
}
#else
 #include <dlfcn.h>
static void* openLibrary (const char* path)               { return dlopen (path, RTLD_NOW | RTLD_LOCAL); }
static void* findSymbol (void* lib, const char* name)     { return dlsym (lib, name); }
static const char* lastError()                            { return dlerror(); }
#endif

static const void* hostExt (const clap_host*, const char*) { return nullptr; }
static void nop (const clap_host*) {}

struct Events { std::vector<clap_event_note> notes; std::vector<clap_event_param_value> values; };
static uint32_t inSize (const clap_input_events* l) { auto* e = (Events*) l->ctx; return (uint32_t) (e->notes.size() + e->values.size()); }
static const clap_event_header* inGet (const clap_input_events* l, uint32_t i)
{
    auto* e = (Events*) l->ctx;
    return i < e->notes.size() ? &e->notes[i].header : &e->values[i - e->notes.size()].header;
}
static bool outPush (const clap_output_events*, const clap_event_header*) { return true; }

struct Buffer { std::vector<uint8_t> data; size_t pos = 0; };
static int64_t writeFn (const clap_ostream* s, const void* b, uint64_t n) { auto* buf = (Buffer*) s->ctx; buf->data.insert (buf->data.end(), (const uint8_t*) b, (const uint8_t*) b + n); return (int64_t) n; }
static int64_t readFn (const clap_istream* s, void* b, uint64_t n) { auto* buf = (Buffer*) s->ctx; const size_t take = std::min ((size_t) n, buf->data.size() - buf->pos); std::memcpy (b, buf->data.data() + buf->pos, take); buf->pos += take; return (int64_t) take; }

int main (int argc, char** argv)
{
    if (argc < 2) return 2;
    void* lib = openLibrary (argv[1]);
    if (lib == nullptr) { std::printf ("could not open the plug-in: %s\n", lastError()); return 1; }
    auto* entry = (const clap_plugin_entry*) findSymbol (lib, "clap_entry");
    if (entry == nullptr || ! entry->init (argv[1])) { std::printf ("no entry / init failed\n"); return 1; }
    auto* factory = (const clap_plugin_factory*) entry->get_factory (CLAP_PLUGIN_FACTORY_ID);
    if (factory == nullptr || factory->get_plugin_count (factory) < 1) { std::printf ("no factory\n"); return 1; }
    const clap_plugin_descriptor* desc = factory->get_plugin_descriptor (factory, 0);
    std::printf ("id %s, name %s, vendor %s, version %s, features:", desc->id, desc->name, desc->vendor, desc->version);
    for (const char* const* f = desc->features; f != nullptr && *f != nullptr; ++f) std::printf (" %s", *f);
    std::printf ("\n");

    clap_host host {};
    host.clap_version = CLAP_VERSION; host.name = "smoke"; host.vendor = "test"; host.url = ""; host.version = "1";
    host.get_extension = hostExt; host.request_restart = nop; host.request_process = nop; host.request_callback = nop;

    const clap_plugin* p = factory->create_plugin (factory, &host, desc->id);
    if (p == nullptr || ! p->init (p)) { std::printf ("create / init failed\n"); return 1; }

    auto* params = (const clap_plugin_params*) p->get_extension (p, CLAP_EXT_PARAMS);
    auto* ports = (const clap_plugin_audio_ports*) p->get_extension (p, CLAP_EXT_AUDIO_PORTS);
    auto* notes = (const clap_plugin_note_ports*) p->get_extension (p, CLAP_EXT_NOTE_PORTS);
    auto* state = (const clap_plugin_state*) p->get_extension (p, CLAP_EXT_STATE);
    auto* gui = (const clap_plugin_gui*) p->get_extension (p, CLAP_EXT_GUI);
    const uint32_t numParams = params ? params->count (p) : 0;
    std::printf ("params %u, audio out ports %u, note in ports %u, state %s, gui %s\n", params ? params->count (p) : 0,
                 ports ? ports->count (p, false) : 0, notes ? notes->count (p, true) : 0, state ? "yes" : "no", gui ? "yes" : "no");

    const double sr = 48000.0; const uint32_t block = 256;
    if (! p->activate (p, sr, 32, 4096) || ! p->start_processing (p)) { std::printf ("activate failed\n"); return 1; }

    std::vector<float> l (block), r (block);
    float* chans[2] = { l.data(), r.data() };
    clap_audio_buffer out {}; out.data32 = chans; out.channel_count = 2;
    Events ev; clap_input_events in { &ev, inSize, inGet }; clap_output_events oe { nullptr, outPush };
    clap_process proc {}; proc.frames_count = block; proc.audio_outputs = &out; proc.audio_outputs_count = 1; proc.in_events = &in; proc.out_events = &oe;

    // a setting moved by the host, which the saved state has to carry to another instance
    clap_param_info moved {};
    double movedTo = 0.0;
    for (uint32_t i = 0; params != nullptr && i < numParams; ++i)
    {
        clap_param_info info {};
        if (params->get_info (p, i, &info) && (info.flags & (CLAP_PARAM_IS_STEPPED | CLAP_PARAM_IS_READONLY | CLAP_PARAM_IS_HIDDEN)) == 0
            && info.max_value > info.min_value)
        {
            moved = info;
            movedTo = info.min_value + 0.3 * (info.max_value - info.min_value);
            if (std::abs (movedTo - info.default_value) < 0.01 * (info.max_value - info.min_value))
                movedTo = info.min_value + 0.7 * (info.max_value - info.min_value);
            break;
        }
    }

    double energy = 0.0; float peak = 0.0f; bool finite = true;
    for (int b = 0; b < 400; ++b)
    {
        ev.notes.clear();
        if (b == 4 || b == 200)
            for (int key : { 48, 55, 60, 64 })
            {
                clap_event_note n {}; n.header.size = sizeof (n); n.header.type = b == 4 ? CLAP_EVENT_NOTE_ON : CLAP_EVENT_NOTE_OFF;
                n.header.space_id = CLAP_CORE_EVENT_SPACE_ID; n.note_id = -1; n.port_index = 0; n.channel = 0; n.key = (int16_t) key; n.velocity = 0.8;
                ev.notes.push_back (n);
            }
        std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f);
        proc.steady_time = (int64_t) b * block;
        if (p->process (p, &proc) == CLAP_PROCESS_ERROR) { std::printf ("process error\n"); return 1; }
        for (uint32_t i = 0; i < block; ++i) { if (! std::isfinite (l[i]) || ! std::isfinite (r[i])) finite = false; energy += (double) l[i] * l[i] + (double) r[i] * r[i]; peak = std::max ({ peak, std::fabs (l[i]), std::fabs (r[i]) }); }
    }
    // (moved after the chord, which the level checks below are about)
    if (moved.max_value > moved.min_value)
    {
        ev.notes.clear();
        clap_event_param_value v {}; v.header.size = sizeof (v); v.header.type = CLAP_EVENT_PARAM_VALUE; v.header.space_id = CLAP_CORE_EVENT_SPACE_ID;
        v.param_id = moved.id; v.cookie = moved.cookie; v.note_id = -1; v.port_index = -1; v.channel = -1; v.key = -1; v.value = movedTo;
        ev.values.push_back (v);
        if (p->process (p, &proc) == CLAP_PROCESS_ERROR) { std::printf ("process error\n"); return 1; }
        ev.values.clear();
    }
    std::printf ("rendered 400 blocks: rms %.1f dB, peak %.1f dB, %s\n", 10 * std::log10 (energy / (2.0 * 400 * block) + 1e-20), 20 * std::log10 (peak + 1e-10), finite ? "finite" : "NOT FINITE");

    // The state, saved here and loaded into a second instance: every setting arrives, the moved one included.
    bool stateOk = false;
    double movedNow = 0.0;
    const bool didMove = moved.max_value > moved.min_value && params->get_value (p, moved.id, &movedNow) && std::abs (movedNow - movedTo) < 1.0e-6 * (moved.max_value - moved.min_value);
    if (state != nullptr && didMove)
    {
        Buffer buf; clap_ostream os { &buf, writeFn };
        const bool saved = state->save (p, &os);
        const clap_plugin* q = factory->create_plugin (factory, &host, desc->id);
        const bool made = q != nullptr && q->init (q);
        auto* qState = made ? (const clap_plugin_state*) q->get_extension (q, CLAP_EXT_STATE) : nullptr;
        auto* qParams = made ? (const clap_plugin_params*) q->get_extension (q, CLAP_EXT_PARAMS) : nullptr;
        clap_istream is { &buf, readFn };
        const bool loaded = saved && qState != nullptr && qParams != nullptr && qState->load (q, &is);
        uint32_t differ = 0;
        for (uint32_t i = 0; loaded && i < numParams; ++i)
        {
            clap_param_info info {};
            double a = 0.0, b = 0.0;
            if (! params->get_info (p, i, &info) || ! params->get_value (p, info.id, &a) || ! qParams->get_value (q, info.id, &b)
                || std::abs (a - b) > 1.0e-6 * std::max (1.0, info.max_value - info.min_value))
            {
                if (differ++ < 5) std::printf ("state: %s is %g here and %g in the second instance\n", info.name, a, b);
            }
        }
        std::printf ("state: saved %zu bytes, %s; %s moved to %g; %u of %u settings differ in the second instance\n", buf.data.size(),
                     loaded ? "loaded into a second instance" : "NOT LOADED", moved.name, movedTo, differ, numParams);
        stateOk = loaded && differ == 0;
        if (q != nullptr) q->destroy (q);
    }
    else
        std::printf ("state: %s\n", state == nullptr ? "NO STATE EXTENSION" : "the setting the host moved did not move");

    p->stop_processing (p); p->deactivate (p); p->destroy (p); entry->deinit();
    const bool ok = finite && peak > 0.01f && peak <= 1.0f && stateOk && numParams > 0;
    std::printf (ok ? "CLAP SMOKE TEST PASSED\n" : "CLAP SMOKE TEST FAILED\n");
    return ok ? 0 : 1;
}
