// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Patch.h"

#include "Engine/Scala.h"

#include "SafeJson.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace cnoidal
{

namespace
{
    juce::var object()
    {
        return juce::var (new juce::DynamicObject());
    }

    void set (juce::var& obj, const char* key, const juce::var& value)
    {
        obj.getDynamicObject()->setProperty (key, value);
    }

    // A float as the shortest decimal that reads back as exactly the same float, so preset files
    // show 0.3 rather than 0.30000001192092896.
    double tidy (float v)
    {
        if (! std::isfinite (v)) return 0.0;
        char buf[40];
        for (int precision = 1; precision <= 9; ++precision)
        {
            std::snprintf (buf, sizeof (buf), "%.*g", precision, (double) v);
            if (juce::exactlyEqual ((float) std::strtod (buf, nullptr), v)) break;
        }
        return std::strtod (buf, nullptr);
    }

    bool same (const cno::SeqPattern& a, const cno::SeqPattern& b) noexcept
    {
        for (int i = 0; i < cno::kMaxSeqSteps; ++i)
            if (! juce::exactlyEqual (a.value[i], b.value[i]) || ! juce::exactlyEqual (a.chance[i], b.chance[i]) || a.slide[i] != b.slide[i])
                return false;
        return true;
    }

    // The text of a value that should be text; any other kind of value gives `otherwise`. A number
    // is not turned into text: JUCE's way of writing one out is undefined for a number that is
    // not one, which a sound handed over as values can hold where a name or an effect belongs
    // (and "nan" was then the sound's name).
    juce::String textOf (const juce::var& v, const char* otherwise = "")
    {
        return v.isString() ? v.toString() : juce::String (otherwise);
    }

    // Wavetable frames as base64 of 16-bit little-endian samples.
    juce::String encodeTable (const cno::Wavetable& table)
    {
        const auto& src = table.sourceData();
        juce::MemoryBlock block (src.size() * 2);
        auto* out = static_cast<juce::uint8*> (block.getData());
        for (size_t i = 0; i < src.size(); ++i)
        {
            const int v = juce::jlimit (-32767, 32767, juce::roundToInt (src[i] * 32767.0f));
            out[2 * i] = (juce::uint8) (v & 0xff);
            out[2 * i + 1] = (juce::uint8) ((v >> 8) & 0xff);
        }
        return juce::Base64::toBase64 (block.getData(), block.getSize());
    }

    cno::WavetablePtr decodeTable (const juce::String& name, int numFrames, const juce::String& base64)
    {
        juce::MemoryOutputStream stream;
        if (! juce::Base64::convertFromBase64 (stream, base64))
            return {};
        numFrames = juce::jlimit (1, cno::Wavetable::kMaxFrames, numFrames);
        const size_t needed = (size_t) numFrames * cno::Wavetable::kFrameSize;
        if (stream.getDataSize() < needed * 2)
            return {};

        std::vector<float> frames (needed);
        const auto* in = static_cast<const juce::uint8*> (stream.getData());
        for (size_t i = 0; i < needed; ++i)
        {
            const int v = (int) (juce::int16) (juce::uint16) (in[2 * i] | (in[2 * i + 1] << 8));
            frames[i] = (float) v / 32767.0f;
        }
        return cno::Wavetable::fromFrames (name.toStdString(), frames.data(), numFrames, cno::Wavetable::Normalize::None);
    }
}

// ---------------------------------------------------------------------------------------------
juce::var Patch::toVar (const float* values) const
{
    juce::var root = object();
    set (root, "cnoidal", kFormatVersion);
    set (root, "name", name);
    set (root, "author", author);
    set (root, "category", category);
    if (notes.isNotEmpty()) set (root, "notes", notes);
    if (pack.isNotEmpty()) set (root, "pack", pack);
    if (! tags.isEmpty())
    {
        juce::Array<juce::var> words;
        for (const auto& t : tags) words.add (t);
        set (root, "tags", words);
    }

    // parameters: numbers, except choices (stored by name, so the lists can grow) and switches
    juce::var params = object();
    const auto& table = cno::paramTable();
    for (int i = 0; i < cno::kNumParams; ++i)
    {
        const auto& info = table[(size_t) i];
        const float v = values[i];
        juce::var value;
        switch (info.type)
        {
            case cno::PType::Choice: value = juce::String (info.choices[(size_t) juce::jlimit (0, (int) info.choices.size() - 1, juce::roundToInt (v))]); break;
            case cno::PType::Bool:   value = v > 0.5f; break;
            case cno::PType::Int:    value = juce::roundToInt (v); break;
            case cno::PType::Float:  value = tidy (v); break;
        }
        params.getDynamicObject()->setProperty (juce::Identifier (info.id), value);
    }
    set (root, "params", params);

    juce::Array<juce::var> mods;
    for (int i = 0; i < matrix.count; ++i)
    {
        const auto& c = matrix.c[i];
        if (c.dest < 0 || c.dest >= cno::kNumParams || c.source <= cno::ModSrc::None) continue;
        juce::var m = object();
        set (m, "src", cno::modSourceId (c.source));
        set (m, "dst", juce::String (table[(size_t) c.dest].id));
        set (m, "amt", tidy (c.amount));
        if (c.bipolar) set (m, "bi", true);
        if (c.via != cno::ModSrc::None) set (m, "via", cno::modSourceId (c.via));
        mods.add (m);
    }
    set (root, "mod", mods);

    juce::Array<juce::var> lfoList;
    for (const auto& shape : lfos.shape)
    {
        juce::Array<juce::var> points;
        for (int p = 0; p < shape.numPoints; ++p)
        {
            juce::Array<juce::var> point;
            point.add (tidy (shape.x[p])); point.add (tidy (shape.y[p])); point.add (tidy (shape.curve[p]));
            points.add (point);
        }
        lfoList.add (points);
    }
    set (root, "lfo", lfoList);

    // step sequencer patterns: written only when one differs from the default, so presets that
    // do not use them stay as they were
    bool seqDefault = true;
    for (const auto& pattern : lfos.seq)
        seqDefault = seqDefault && same (pattern, cno::SeqPattern());
    if (! seqDefault)
    {
        juce::Array<juce::var> seqList;
        for (const auto& pattern : lfos.seq)
        {
            juce::var q = object();
            juce::Array<juce::var> stepValues, chances, slides;
            bool anyChance = false, anySlide = false;
            for (int i = 0; i < cno::kMaxSeqSteps; ++i)
            {
                stepValues.add (tidy (pattern.value[i]));
                chances.add (tidy (pattern.chance[i]));
                anyChance = anyChance || pattern.chance[i] < 1.0f;
                if (pattern.slide[i]) { slides.add (i + 1); anySlide = true; }
            }
            set (q, "v", stepValues);
            if (anyChance) set (q, "c", chances);
            if (anySlide)  set (q, "s", slides);
            seqList.add (q);
        }
        set (root, "seq", seqList);
    }

    juce::Array<juce::var> rack;
    for (int i = 0; i < fxRack.count; ++i) rack.add (cno::fxId (fxRack.slot[i]));
    set (root, "rack", rack);

    // For builds before the rack (1.2 and earlier), which run every effect that is on in the order
    // "fx" gives: the order the sound had there, with the places of the rack's members taken by
    // them in the rack's order (a sound loaded from those builds writes the order it was given).
    {
        uint8_t legacyMembers[cno::kFxLegacy];
        int numMembers = 0;
        for (int i = 0; i < fxRack.count; ++i)
            if (fxRack.slot[i] < cno::kFxLegacy) legacyMembers[numMembers++] = fxRack.slot[i];
        juce::Array<juce::var> order;
        int next = 0;
        for (int i = 0; i < cno::kFxLegacy; ++i)
        {
            const int fx = fxLegacy[i];
            order.add (cno::fxId (fxRack.contains (fx) && next < numMembers ? legacyMembers[next++] : fx));
        }
        set (root, "fx", order);
    }

    juce::Array<juce::var> oscList;
    for (const auto& o : osc)
    {
        juce::var v = object();
        set (v, "table", o.table);
        set (v, "sample", o.sample);
        oscList.add (v);
    }
    set (root, "osc", oscList);

    juce::Array<juce::var> macros;
    for (const auto& m : macroName) macros.add (m);
    set (root, "macros", macros);

    // only the imported tables this patch actually uses travel with it
    juce::var tables = object();
    bool anyTables = false;
    for (const auto& o : osc)
    {
        if (! o.table.startsWith ("user:")) continue;
        const juce::String key = o.table.substring (5);
        const auto it = userTables.find (key);
        if (it == userTables.end() || it->second == nullptr || tables.hasProperty (juce::Identifier (key))) continue;
        juce::var t = object();
        set (t, "frames", it->second->numFrames());
        set (t, "data", encodeTable (*it->second));
        tables.getDynamicObject()->setProperty (juce::Identifier (key), t);
        anyTables = true;
    }
    if (anyTables) set (root, "tables", tables);

    // a sound that plays in another tuning carries it (older versions play it in twelve equal
    // steps, and say the file holds a part they do not know)
    if (! tuning.isUsual())
    {
        juce::var t = object();
        if (tuning.scl.isNotEmpty()) { set (t, "scale", tuning.scl); set (t, "scaleName", tuning.sclName); }
        if (tuning.kbm.isNotEmpty()) { set (t, "map", tuning.kbm); set (t, "mapName", tuning.kbmName); }
        set (root, "tuning", t);
    }

    return root;
}

SoundTuning SoundTuning::fromVar (const juce::var& t)
{
    SoundTuning tuning;
    if (! t.isObject())
        return tuning;
    const auto text = [&t] (const char* key)
    {
        const juce::var& v = t[key];
        return v.isString() && v.toString().getNumBytesAsUTF8() <= (size_t) kMaxTextBytes ? v.toString() : juce::String();
    };
    const auto name = [&t] (const char* key, const char* fallback)
    {
        const juce::String n = t[key].isString() ? t[key].toString().trim().substring (0, kMaxNameLength) : juce::String();
        return n.isNotEmpty() ? n : juce::String (fallback);
    };
    tuning.scl = text ("scale");
    tuning.kbm = text ("map");
    if (tuning.scl.isNotEmpty()) tuning.sclName = name ("scaleName", "Scale");
    if (tuning.kbm.isNotEmpty()) tuning.kbmName = name ("mapName", "Mapping");
    return tuning;
}

juce::String SoundTuning::problem() const
{
    cno::Tuning made;
    return toEngine (made);
}

juce::String SoundTuning::toEngine (cno::Tuning& out) const
{
    cno::Scale scale;
    cno::KeyMap map = cno::KeyMap::standard();
    std::string error;
    if (scl.isEmpty())
        for (int i = 1; i <= 12; ++i) scale.cents.push_back (100.0 * i);
    else if (! cno::parseScale (scl.toStdString(), scale, error))
        return juce::String::fromUTF8 (error.c_str());
    if (kbm.isNotEmpty() && ! cno::parseKeyMap (kbm.toStdString(), map, error))
        return juce::String::fromUTF8 (error.c_str());
    cno::Tuning made;
    if (! cno::makeTuning (scale, map, made, error))
        return juce::String::fromUTF8 (error.c_str());
    out = made;
    return {};
}

// ---------------------------------------------------------------------------------------------
cno::FxRack Patch::rackFromOrder (const uint8_t* order, int n, const float* values)
{
    const auto& table = cno::paramTable();
    const cno::FxRack standard;
    int rank[cno::Fx::Count] {};
    for (int fx = 0; fx < cno::Fx::Count; ++fx)
    {
        const int on = cno::fxOnParam (fx);
        bool tweaked = false;
        for (int id = on + 1; id < on + cno::fxParamCount (fx); ++id)
            tweaked = tweaked || ! juce::exactlyEqual (values[id], table[(size_t) id].def);
        rank[fx] = values[on] > 0.5f ? 3 : (tweaked ? 2 : (standard.contains (fx) ? 1 : 0));
    }
    return cno::FxRack::choose (order, n, rank);
}

// ---------------------------------------------------------------------------------------------
bool Patch::fromVar (const juce::var& data, Patch& patch, float* values, juce::String& error)
{
    // a preset written before the synth was renamed carries the old name as its mark, and loads all the same
    const char* mark = data.isObject() && data.hasProperty ("cnoidal") ? "cnoidal" : "soliton";

    if (! data.isObject() || ! data.hasProperty (mark))
    {
        error = "This is not a Cnoidal preset.";
        return false;
    }
    if (needsNewerReader (data))
    {
        error = "This preset was made with a newer version of Cnoidal. Update Cnoidal to load it.";
        return false;
    }

    patch = Patch();
    const auto& table = cno::paramTable();
    for (int i = 0; i < cno::kNumParams; ++i)
        values[i] = table[(size_t) i].def;

    // Held to what the window's boxes take. Text of any length was read: a name of 100,000
    // characters (three kilobytes, in a packed state) cost the window seconds each time it was
    // drawn, and notes of that length as long again when it opened.
    patch.name = textOf (data["name"], "Untitled").substring (0, kMaxNameLength);
    patch.author = textOf (data["author"]).substring (0, kMaxNameLength);
    patch.category = textOf (data["category"], "User").substring (0, kMaxNameLength);
    patch.notes = textOf (data["notes"]).substring (0, kMaxNotesLength);
    if (const juce::var& p = data["pack"]; p.isString())
        patch.pack = p.toString().substring (0, 64);
    if (auto* words = data["tags"].getArray())
        for (const auto& w : *words)
            if (w.isString() && w.toString().isNotEmpty() && w.toString().length() <= kMaxTagLength && patch.tags.size() < kMaxTags)
                patch.tags.addIfNotAlreadyThere (w.toString());

    if (auto* params = data["params"].getDynamicObject())
    {
        for (const auto& prop : params->getProperties())
        {
            const int id = cno::findParam (prop.name.toString().toStdString());
            if (id < 0) continue;
            const auto& info = table[(size_t) id];
            const juce::var& v = prop.value;
            float value = info.def;

            if (v.isString())
            {
                const std::string text = v.toString().toStdString();
                bool matched = false;
                for (size_t c = 0; c < info.choices.size(); ++c)
                    if (info.choices[c] == text) { value = (float) c; matched = true; break; }
                if (! matched) info.parse (text, value);
            }
            else if (v.isBool())  value = (bool) v ? 1.0f : 0.0f;
            else if (v.isInt() || v.isInt64() || v.isDouble()) value = (float) (double) v;

            // held to the range, and a step of a stepped parameter; any other value is kept as it
            // was saved (through its position on the knob and back, it moved by a hair each time)
            if (std::isfinite (value))
                values[id] = info.isDiscrete() ? info.toValue (info.toNorm (value)) : juce::jlimit (info.min, info.max, value);
        }
    }

    if (auto* mods = data["mod"].getArray())
    {
        for (const auto& m : *mods)
        {
            const int source = cno::modSourceFromId (textOf (m["src"]).toStdString());
            const int dest = cno::findParam (textOf (m["dst"]).toStdString());
            if (source <= cno::ModSrc::None || dest < 0 || ! table[(size_t) dest].isModulatable()) continue;
            const juce::var amt = m.getProperty ("amt", 0.0);
            if (! isFiniteNumber (amt)) continue;                         // "nan" and its like: no route at all
            const float amount = (float) numberFrom (amt, 0.0, -1.0, 1.0);
            const int via = cno::modSourceFromId (textOf (m["via"], "none").toStdString());
            patch.matrix.add (source, dest, amount, (bool) m.getProperty ("bi", false), via);
        }
    }

    if (auto* lfoList = data["lfo"].getArray())
    {
        for (int l = 0; l < juce::jmin (cno::kNumLfos, lfoList->size()); ++l)
        {
            auto* points = lfoList->getReference (l).getArray();
            if (points == nullptr || points->size() < 2) continue;
            cno::LfoShape shape;
            float lastX = 0.0f;
            for (const auto& p : *points)
            {
                auto* xyz = p.getArray();
                if (xyz == nullptr || xyz->size() < 2) continue;
                if (! isFiniteNumber (xyz->getReference (0)) || ! isFiniteNumber (xyz->getReference (1))
                    || (xyz->size() > 2 && ! isFiniteNumber (xyz->getReference (2))))
                    continue;                                             // a point that is not a place is left out
                const float x = (float) numberFrom (xyz->getReference (0), 0.0, (double) lastX, 1.0);
                const float y = (float) numberFrom (xyz->getReference (1), 0.0, 0.0, 1.0);
                const float c = xyz->size() > 2 ? (float) numberFrom (xyz->getReference (2), 0.0, -1.0, 1.0) : 0.0f;
                shape.add (x, y, c);
                lastX = x;
            }
            if (shape.numPoints >= 2) patch.lfos.shape[l] = shape;
        }
    }

    if (auto* seqList = data["seq"].getArray())
    {
        for (int q = 0; q < juce::jmin (cno::kNumSeqs, seqList->size()); ++q)
        {
            const juce::var& entry = seqList->getReference (q);
            cno::SeqPattern pattern = cno::SeqPattern::blank();
            // through numberFrom / intFrom: "nan" read as a number passes any range check, and a
            // number beyond an int's range is undefined to convert straight to one
            if (auto* stepValues = entry["v"].getArray())
                for (int i = 0; i < juce::jmin (cno::kMaxSeqSteps, stepValues->size()); ++i)
                    pattern.value[i] = (float) numberFrom (stepValues->getReference (i), (double) pattern.value[i], -1.0, 1.0);
            if (auto* chances = entry["c"].getArray())
                for (int i = 0; i < juce::jmin (cno::kMaxSeqSteps, chances->size()); ++i)
                    pattern.chance[i] = (float) numberFrom (chances->getReference (i), (double) pattern.chance[i], 0.0, 1.0);
            if (auto* slides = entry["s"].getArray())
                for (const auto& step : *slides)
                    if (const int k = intFrom (step, 0, 0, cno::kMaxSeqSteps); k >= 1)
                        pattern.slide[k - 1] = true;
            patch.lfos.seq[q] = pattern;
        }
    }

    // the eleven effects' order of 1.0 to 1.2 (any left out where they always were)
    uint8_t order[cno::Fx::Count];
    int n = 0;
    {
        bool used[cno::Fx::Count] {};
        if (auto* list = data["fx"].getArray())
            for (const auto& item : *list)
            {
                const int fx = cno::fxFromId (textOf (item).toStdString());
                if (fx >= 0 && fx < cno::kFxLegacy && ! used[fx]) { order[n++] = (uint8_t) fx; used[fx] = true; }
            }
        for (int u = 0; u < cno::Fx::Count; ++u)
            if (const int fx = cno::fxUsualOrder()[u]; fx < cno::kFxLegacy && ! used[fx]) { order[n++] = (uint8_t) fx; used[fx] = true; }
        std::copy (order, order + cno::kFxLegacy, patch.fxLegacy);
    }

    if (auto* rack = data["rack"].getArray())
    {
        // as saved, but for effects this build does not know and any listed twice or past the eighth
        cno::FxRack r = cno::FxRack::empty();
        for (const auto& item : *rack)
        {
            const int fx = cno::fxFromId (textOf (item).toStdString());
            if (fx >= 0 && ! r.contains (fx) && r.count < cno::kRackSlots) r.slot[r.count++] = (uint8_t) fx;
        }
        patch.fxRack = r;
    }
    else
    {
        // From before the rack, when all eleven effects were always there, in that order.
        patch.fxRack = rackFromOrder (order, n, values);
    }
    // an effect that is switched on is in the rack (while there is room)
    patch.fxRack = cno::FxRack::holdingOn (patch.fxRack, values);

    if (auto* oscList = data["osc"].getArray())
    {
        for (int o = 0; o < juce::jmin (cno::kNumOscs, oscList->size()); ++o)
        {
            const auto& v = oscList->getReference (o);
            // (one longer than any wavetable's name or any path in the samples folder names nothing: the usual one plays)
            const juce::String t = textOf (v["table"]), s = textOf (v["sample"]);
            if (t.isNotEmpty() && t.length() <= kMaxSourceLength) patch.osc[o].table = t;
            if (s.isNotEmpty() && s.length() <= kMaxSourceLength) patch.osc[o].sample = s;
        }
    }

    if (auto* macros = data["macros"].getArray())
        for (int m = 0; m < juce::jmin (cno::kNumMacros, macros->size()); ++m)
            if (const juce::String name = textOf (macros->getReference (m)); name.isNotEmpty())
                patch.macroName[m] = name.substring (0, 24);

    // Only the tables an oscillator plays are unpacked. Any other would be dropped again straight
    // away, and a file can carry hundreds of them, each a megabyte to unpack and to build.
    if (auto* tables = data["tables"].getDynamicObject())
    {
        for (const auto& prop : tables->getProperties())
        {
            const juce::String tableName = prop.name.toString();
            bool used = false;
            for (const auto& o : patch.osc) used = used || o.table == "user:" + tableName;
            if (! used) continue;

            auto t = decodeTable (tableName, intFrom (prop.value.getProperty ("frames", 1), 1, 0, cno::Wavetable::kMaxFrames),
                                  textOf (prop.value["data"]));
            if (t != nullptr) patch.userTables[tableName] = t;
        }
    }

    // the tuning, when the texts are of a sane size (whether they parse is the player's to find
    // out: one that does not is let go, and the keys play as usual)
    patch.tuning = SoundTuning::fromVar (data["tuning"]);

    return true;
}

// ---------------------------------------------------------------------------------------------
bool Patch::tableFrame (const juce::var& data, const juce::String& tableName, const std::function<int (int)>& pick, float* frame)
{
    auto* tables = data["tables"].getDynamicObject();
    if (tables == nullptr)
        return false;
    for (const auto& prop : tables->getProperties())
    {
        if (prop.name.toString() != tableName)
            continue;

        // As decodeTable reads it: base64, four characters for each three bytes, of 16-bit samples.
        // The data must be long enough for all its frames, as there; only the one frame's
        // characters are decoded.
        const int numFrames = juce::jlimit (1, cno::Wavetable::kMaxFrames, intFrom (prop.value.getProperty ("frames", 1), 1, 0, cno::Wavetable::kMaxFrames));
        const juce::String base64 = textOf (prop.value["data"]);
        const char* text = base64.toRawUTF8();
        const size_t chars = std::strlen (text);
        const size_t padding = chars >= 2 && text[chars - 1] == '=' ? (text[chars - 2] == '=' ? 2 : 1) : 0;
        const size_t frameBytes = (size_t) cno::Wavetable::kFrameSize * 2;
        if (chars % 4 != 0 || chars / 4 * 3 - padding < (size_t) numFrames * frameBytes)
            return false;

        const size_t first = (size_t) juce::jlimit (0, numFrames - 1, pick (numFrames)) * frameBytes;
        const size_t fromGroup = first / 3, toGroup = (first + frameBytes + 2) / 3;
        juce::MemoryOutputStream bytes;
        if (! juce::Base64::convertFromBase64 (bytes, juce::String::fromUTF8 (text + fromGroup * 4, (int) ((toGroup - fromGroup) * 4))))
            return false;
        const size_t skip = first - fromGroup * 3;
        if (bytes.getDataSize() < skip + frameBytes)
            return false;
        const auto* in = static_cast<const juce::uint8*> (bytes.getData()) + skip;
        for (size_t i = 0; i < (size_t) cno::Wavetable::kFrameSize; ++i)
            frame[i] = (float) (juce::int16) (juce::uint16) (in[2 * i] | (in[2 * i + 1] << 8)) / 32767.0f;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------------------------
bool Patch::needsNewerReader (const juce::var& data)
{
    if (! data.isObject())
        return false;
    const char* mark = data.hasProperty ("cnoidal") ? "cnoidal" : "soliton";
    return intFrom (data[mark], 0, 0, 1000000) > kFormatVersion
        || intFrom (data["reader"], 0, 0, 1000000) > kFormatVersion;
}

juce::StringArray Patch::unknownParts (const juce::var& data)
{
    juce::StringArray unknown;
    auto* root = data.getDynamicObject();
    if (root == nullptr)
        return unknown;

    // every key this version or an earlier one has written ("soliton": the mark before the
    // rename; "session": what a host's copy adds, which holds only this window's place)
    static const juce::StringArray knownKeys { "cnoidal", "soliton", "reader", "name", "author", "category", "notes",
                                                "pack", "tags", "params", "mod", "lfo", "seq", "fx", "rack", "osc",
                                                "macros", "tables", "session", "tuning" };
    for (const auto& prop : root->getProperties())
        if (! knownKeys.contains (prop.name.toString()))
            unknown.add ("\"" + prop.name.toString() + "\"");

    const auto& table = cno::paramTable();
    if (auto* params = data["params"].getDynamicObject())
    {
        for (const auto& prop : params->getProperties())
        {
            const int id = cno::findParam (prop.name.toString().toStdString());
            if (id < 0)
            {
                unknown.add ("parameter " + prop.name.toString());
                continue;
            }
            // a choice by a name this version does not have (one added later): fromVar plays the
            // usual choice in its place
            const auto& info = table[(size_t) id];
            if (info.type == cno::PType::Choice && prop.value.isString())
            {
                const std::string text = prop.value.toString().toStdString();
                float ignored = 0.0f;
                if (std::find (info.choices.begin(), info.choices.end(), text) == info.choices.end() && ! info.parse (text, ignored))
                    unknown.add (prop.name.toString() + " \"" + prop.value.toString() + "\"");
            }
        }
    }

    const auto sourceKnown = [] (const juce::var& v, bool emptyIsNone)
    {
        const juce::String id = textOf (v);
        return (emptyIsNone && id.isEmpty()) || id == "none" || cno::modSourceFromId (id.toStdString()) > cno::ModSrc::None;
    };
    if (auto* mods = data["mod"].getArray())
        for (const auto& m : *mods)
        {
            if (! sourceKnown (m["src"], false))
                unknown.add ("modulation source " + textOf (m["src"]));
            if (! sourceKnown (m["via"], true))
                unknown.add ("modulation source " + textOf (m["via"]));
            if (cno::findParam (textOf (m["dst"]).toStdString()) < 0)
                unknown.add ("modulation target " + textOf (m["dst"]));
        }

    if (auto* order = data["fx"].getArray())
        for (const auto& item : *order)
        {
            const juce::String id = textOf (item);
            bool found = false;
            for (int fx = 0; fx < cno::Fx::Count && ! found; ++fx)
                found = id == cno::fxId (fx);
            if (! found)
                unknown.add ("effect " + id);
        }

    // more of something than this version has (a later one with more oscillators, LFOs, steps or macros)
    const auto longer = [&unknown] (const juce::var& list, int room, const char* what)
    {
        if (auto* a = list.getArray(); a != nullptr && a->size() > room)
            unknown.add (juce::String (a->size()) + " " + what);
    };
    longer (data["osc"], cno::kNumOscs, "oscillators");
    longer (data["lfo"], cno::kNumLfos, "LFOs");
    longer (data["seq"], cno::kNumSeqs, "sequencers");
    longer (data["macros"], cno::kNumMacros, "macros");

    // The rack, as the sound plays it (fromVar skips an effect it does not have, and any past its
    // last slot). Only the older "fx" list was looked at: a new effect in the rack alone was
    // dropped without a word, and saving the project or the preset here lost it.
    if (auto* rack = data["rack"].getArray())
        for (const auto& item : *rack)
            if (cno::fxFromId (textOf (item).toStdString()) < 0)
                unknown.add ("effect " + textOf (item) + " in the rack");
    longer (data["rack"], cno::kRackSlots, "effect slots");
    if (auto* seqList = data["seq"].getArray())
        for (const auto& entry : *seqList)
            for (const char* key : { "v", "c" })
                longer (entry[key], cno::kMaxSeqSteps, "steps");

    return unknown;
}

// ---------------------------------------------------------------------------------------------
namespace
{
    bool same (const cno::ModMatrix& a, const cno::ModMatrix& b) noexcept
    {
        if (a.count != b.count) return false;
        for (int i = 0; i < a.count; ++i)
        {
            const auto& x = a.c[i];
            const auto& y = b.c[i];
            if (x.source != y.source || x.via != y.via || x.dest != y.dest || x.bipolar != y.bipolar || ! juce::exactlyEqual (x.amount, y.amount))
                return false;
        }
        return true;
    }

    bool same (const cno::LfoShape& a, const cno::LfoShape& b) noexcept
    {
        if (a.numPoints != b.numPoints) return false;
        for (int i = 0; i < a.numPoints; ++i)
            if (! juce::exactlyEqual (a.x[i], b.x[i]) || ! juce::exactlyEqual (a.y[i], b.y[i]) || ! juce::exactlyEqual (a.curve[i], b.curve[i]))
                return false;
        return true;
    }

    bool same (const cno::FxRack& a, const cno::FxRack& b) noexcept { return a == b; }
}

bool Patch::sameAs (const Patch& o) const noexcept
{
    if (name != o.name || author != o.author || category != o.category || notes != o.notes || pack != o.pack || tags != o.tags)
        return false;
    if (! same (matrix, o.matrix) || ! same (fxRack, o.fxRack) || userTables != o.userTables)
        return false;
    for (int l = 0; l < cno::kNumLfos; ++l)
        if (! same (lfos.shape[l], o.lfos.shape[l])) return false;
    for (int q = 0; q < cno::kNumSeqs; ++q)
        if (! same (lfos.seq[q], o.lfos.seq[q])) return false;
    for (int i = 0; i < cno::kNumOscs; ++i)
        if (osc[i].table != o.osc[i].table || osc[i].sample != o.osc[i].sample) return false;
    for (int m = 0; m < cno::kNumMacros; ++m)
        if (macroName[m] != o.macroName[m]) return false;
    return tuning == o.tuning;
}

void Patch::applyDifference (const Patch& from, const Patch& to, Patch& target)
{
    if (from.name != to.name)           target.name = to.name;
    if (from.author != to.author)       target.author = to.author;
    if (from.category != to.category)   target.category = to.category;
    if (from.notes != to.notes)         target.notes = to.notes;
    if (from.pack != to.pack)           target.pack = to.pack;
    if (from.tags != to.tags)           target.tags = to.tags;
    if (! same (from.matrix, to.matrix))    target.matrix = to.matrix;
    if (! same (from.fxRack, to.fxRack))
    {
        target.fxRack = to.fxRack;
        std::copy (to.fxLegacy, to.fxLegacy + cno::kFxLegacy, target.fxLegacy);
    }

    for (int l = 0; l < cno::kNumLfos; ++l)
        if (! same (from.lfos.shape[l], to.lfos.shape[l]))
            target.lfos.shape[l] = to.lfos.shape[l];
    for (int q = 0; q < cno::kNumSeqs; ++q)
        if (! same (from.lfos.seq[q], to.lfos.seq[q]))
            target.lfos.seq[q] = to.lfos.seq[q];

    for (int i = 0; i < cno::kNumOscs; ++i)
    {
        if (from.osc[i].table != to.osc[i].table)    target.osc[i].table = to.osc[i].table;
        if (from.osc[i].sample != to.osc[i].sample)  target.osc[i].sample = to.osc[i].sample;
    }

    for (int m = 0; m < cno::kNumMacros; ++m)
        if (from.macroName[m] != to.macroName[m])
            target.macroName[m] = to.macroName[m];

    if (from.tuning != to.tuning) target.tuning = to.tuning;

    // imported wavetables, name by name
    for (const auto& entry : from.userTables)
        if (to.userTables.count (entry.first) == 0)
            target.userTables.erase (entry.first);
    for (const auto& entry : to.userTables)
    {
        const auto was = from.userTables.find (entry.first);
        if (was == from.userTables.end() || was->second != entry.second)
            target.userTables[entry.first] = entry.second;
    }
}

} // namespace cnoidal
