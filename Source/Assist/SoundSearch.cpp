// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "SoundSearch.h"

#include "LocalHttp.h"
#include "SoundSpec.h"
#include "CnoidalAssets.h"
#include "Plugin/SafeJson.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

namespace cnoidal::assist
{

namespace
{
// A half-precision number (IEEE 754 binary16) as a float.
float fromHalf (uint16_t h) noexcept
{
    const uint32_t sign = (uint32_t) (h & 0x8000u) << 16;
    const uint32_t exponent = (h >> 10) & 0x1fu;
    uint32_t mantissa = h & 0x3ffu;
    uint32_t bits;
    if (exponent == 0)
    {
        if (mantissa == 0) bits = sign;
        else
        {
            int e = -1;
            do { ++e; mantissa <<= 1; } while ((mantissa & 0x400u) == 0);
            bits = sign | ((uint32_t) (127 - 15 - e) << 23) | ((mantissa & 0x3ffu) << 13);
        }
    }
    else if (exponent == 31) bits = sign | 0x7f800000u | (mantissa << 13);
    else bits = sign | ((exponent + 127 - 15) << 23) | (mantissa << 13);
    float f;
    std::memcpy (&f, &bits, sizeof f);
    return f;
}

struct Reader
{
    const uint8_t* p;
    size_t left;
    bool ok = true;

    bool take (void* out, size_t bytes)
    {
        if (! ok || bytes > left) { ok = false; return false; }
        std::memcpy (out, p, bytes);
        p += bytes;
        left -= bytes;
        return true;
    }

    uint32_t u32()
    {
        uint8_t b[4] {};
        take (b, 4);
        return (uint32_t) b[0] | ((uint32_t) b[1] << 8) | ((uint32_t) b[2] << 16) | ((uint32_t) b[3] << 24);
    }

    juce::String text (uint32_t most = 4096)
    {
        const uint32_t n = u32();
        if (! ok || n > most || n > left) { ok = false; return {}; }
        const juce::String s = juce::String::fromUTF8 ((const char*) p, (int) n);
        p += n;
        left -= n;
        return s;
    }

    // An array: its type (0 float32, 1 float16), its length, which must be `expected`, its numbers.
    std::vector<float> numbers (size_t expected)
    {
        const uint32_t type = u32(), n = u32();
        if (! ok || n != expected || type > 1) { ok = false; return {}; }
        const size_t bytes = (size_t) n * (type == 1 ? 2 : 4);
        if (bytes > left) { ok = false; return {}; }
        std::vector<float> v ((size_t) n);
        for (size_t i = 0; i < n; ++i)
        {
            if (type == 1)
                v[i] = fromHalf ((uint16_t) (p[2 * i] | (p[2 * i + 1] << 8)));
            else
            {
                uint32_t bits = (uint32_t) p[4 * i] | ((uint32_t) p[4 * i + 1] << 8) | ((uint32_t) p[4 * i + 2] << 16) | ((uint32_t) p[4 * i + 3] << 24);
                std::memcpy (&v[i], &bits, 4);
            }
            if (! std::isfinite (v[i])) { ok = false; return {}; }
        }
        p += bytes;
        left -= bytes;
        return v;
    }
};

// out = W x + b, W given row by row (rows x cols)
void affine (const std::vector<float>& W, const std::vector<float>& b, const float* x, size_t rows, size_t cols, float* out) noexcept
{
    for (size_t r = 0; r < rows; ++r)
    {
        const float* w = W.data() + r * cols;
        double sum = b[r];
        for (size_t c = 0; c < cols; ++c) sum += (double) w[c] * x[c];
        out[r] = (float) sum;
    }
}

bool makeUnit (std::vector<float>& v) noexcept
{
    double length = 0.0;
    for (float x : v) length += (double) x * x;
    if (! (length > 0.0) || ! std::isfinite (length)) return false;
    const float scale = (float) (1.0 / std::sqrt (length));
    for (auto& x : v) x *= scale;
    return true;
}
} // namespace

// =============================================================================================
std::unique_ptr<SoundMap> SoundMap::fromData (const void* data, size_t size, juce::String& error)
{
    Reader in { (const uint8_t*) data, size };
    char magic[8] {};
    if (data == nullptr || ! in.take (magic, 8) || std::memcmp (magic, "CNCLAPB1", 8) != 0)
    {
        error = "not a sound map";
        return nullptr;
    }
    const uint32_t version = in.u32();
    std::unique_ptr<SoundMap> m (new SoundMap());
    m->textN = (int) in.u32();
    m->n = (int) in.u32();
    const uint32_t count = in.u32();
    if (! in.ok || version != 1 || m->textN <= 0 || m->textN > 4096 || m->n <= 0 || m->n > 4096 || count > 100000)
    {
        error = "a sound map of another version or shape";
        return nullptr;
    }
    m->modelName = in.text();
    const size_t t = (size_t) m->textN, w = (size_t) m->n;
    m->poolerW = in.numbers (t * t);  m->poolerB = in.numbers (t);
    m->proj1W = in.numbers (w * t);   m->proj1B = in.numbers (w);
    m->proj2W = in.numbers (w * w);   m->proj2B = in.numbers (w);
    m->adapterW = in.numbers (w * w); m->adapterB = in.numbers (w);
    m->vectors.reserve ((size_t) count * w);
    for (uint32_t i = 0; i < count && in.ok; ++i)
    {
        m->names.add (in.text (256));
        m->fingerprints.add (in.text (64));
        const auto v = in.numbers (w);
        m->vectors.insert (m->vectors.end(), v.begin(), v.end());
    }
    if (! in.ok || in.left != 0)
    {
        error = "a damaged sound map";
        return nullptr;
    }
    return m;
}

std::shared_ptr<const SoundMap> SoundMap::factory()
{
    static const std::shared_ptr<const SoundMap> map = []
    {
        juce::String error;
        return std::shared_ptr<const SoundMap> (fromData (CnoidalAssets::clapbank_bin, (size_t) CnoidalAssets::clapbank_binSize, error));
    }();
    return map;
}

std::vector<float> SoundMap::requestVector (const std::vector<float>& firstToken) const
{
    if ((int) firstToken.size() != textN || textN == 0)
        return {};
    const size_t t = (size_t) textN, w = (size_t) n;
    std::vector<float> pooled (t), h (w), v (w), a (w);
    affine (poolerW, poolerB, firstToken.data(), t, t, pooled.data());
    for (auto& x : pooled) x = std::tanh (x);
    affine (proj1W, proj1B, pooled.data(), w, t, h.data());
    for (auto& x : h) x = juce::jmax (0.0f, x);
    affine (proj2W, proj2B, h.data(), w, w, v.data());
    if (! makeUnit (v)) return {};
    affine (adapterW, adapterB, v.data(), w, w, a.data());         // the adapter: v + W v + b
    for (size_t i = 0; i < w; ++i) a[i] += v[i];
    if (! makeUnit (a)) return {};
    return a;
}

const float* SoundMap::soundVector (const juce::String& name, const juce::String& fingerprint) const
{
    const int i = names.indexOf (name);
    if (i < 0 || fingerprints[i] != fingerprint)
        return nullptr;
    return vectors.data() + (size_t) i * (size_t) n;
}

juce::String soundFingerprint (const Sound& sound)
{
    Sound s = sound;
    s.patch.name = s.patch.author = s.patch.category = s.patch.notes = s.patch.pack = {};
    s.patch.tags.clear();
    for (auto& m : s.patch.macroName) m = {};
    return juce::String::toHexString ((juce::int64) juce::JSON::toString (s.toVar(), true).hashCode64());
}

std::vector<float> firstTokenOf (int port, const juce::String& key, const juce::String& text, int totalMs, juce::String* error)
{
    const auto fail = [error] (const juce::String& why)
    {
        if (error != nullptr) *error = why;
        return std::vector<float>();
    };
    juce::Array<juce::var> input;
    input.add (text);
    auto* body = new juce::DynamicObject();
    body->setProperty ("input", input);
    body->setProperty ("encoding_format", "float");
    body->setProperty ("embd_normalize", -1);                       // as it is: CLAP's head comes after

    LocalHttp::Limits limits;
    limits.connectMs = juce::jmin (1000, totalMs);
    limits.quietMs = totalMs;
    limits.totalMs = totalMs;
    limits.bodyBytes = 4 * 1024 * 1024;
    LocalHttp http (port, limits);
    juce::StringArray headers { "Content-Type: application/json" };
    if (key.isNotEmpty()) headers.add ("Authorization: Bearer " + key);
    juce::String answerText;
    if (! http.send ("POST", "/v1/embeddings", headers, juce::JSON::toString (juce::var (body), true)))
        return fail ("No answer from the sound search on port " + juce::String (port) + ": " + http.describe());
    if (! http.readAll (answerText))
        return fail ("The sound search's answer could not be read: " + http.describe());
    if (http.status() != 200)
        return fail ("The sound search refused the request (" + juce::String (http.status()) + "): " + answerText.substring (0, 300));

    juce::var answer;
    if (parseJson (answerText, answer, limits.bodyBytes).failed())
        return fail ("The sound search's answer is not JSON.");
    const auto* data = answer["data"].getArray();
    const auto* numbers = data != nullptr && data->size() == 1 ? (*data)[0]["embedding"].getArray() : nullptr;
    if (numbers == nullptr || numbers->isEmpty() || numbers->size() > 8192)
        return fail ("The sound search's answer is not one vector.");
    std::vector<float> v;
    v.reserve ((size_t) numbers->size());
    for (const auto& x : *numbers)
    {
        const float f = (float) (double) x;
        if (! std::isfinite (f)) return fail ("The sound search's answer holds something that is not a number.");
        v.push_back (f);
    }
    return v;
}

// =============================================================================================
namespace blend
{
juce::StringArray namedTypes (const juce::String& request, const juce::StringArray& categories)
{
    // Only what a request says plainly (reports/ask-clap-hybrid/scripts/hybrid.py, TYPE_WORDS).
    static const std::vector<std::pair<const char*, const char*>> table {
        { "Bass", "bass basses bassline sub subs 808s" },           { "Pad", "pad pads" },
        { "Pluck", "pluck plucks plucked plucky" },                 { "Keys", "keys piano rhodes organ clav" },
        { "Chords", "chord chords stab stabs" },                    { "Lead", "lead leads" },
        { "Bells", "bell bells mallet mallets chime chimes" },
        { "Drums", "drum drums kick snare hat hats hihat perc percussion clap" },
        { "Texture", "texture textures ambience atmosphere drone" }, { "Vocal", "vocal vocals voice voices choir vox" },
        { "FX", "fx riser sweep impact whoosh" },                    { "Arp", "arp arpeggio arpeggiated" },
        { "Strings", "strings" },                                    { "Brass", "brass" } };
    juce::StringArray said;
    juce::String word;
    const juce::String lower = request.toLowerCase() + " ";
    for (auto c : lower)
    {
        if (juce::CharacterFunctions::isLetterOrDigit (c) || c == '&' || c == '\'') word << juce::String::charToString (c);
        else if (word.isNotEmpty()) { said.add (word); word.clear(); }
    }
    juce::StringArray found;
    for (const auto& [category, words] : table)
    {
        if (! categories.contains (category)) continue;
        for (const auto& w : juce::StringArray::fromTokens (words, " ", ""))
            if (said.contains (w)) { found.add (category); break; }
    }
    return found;
}

std::vector<size_t> fuse (const std::vector<size_t>& a, const std::vector<size_t>& b, size_t items, std::vector<double>* score, double k)
{
    std::vector<double> s (items, 0.0);
    std::vector<int> firstSeen (items, -1);
    int seen = 0;
    for (const auto* order : { &a, &b })
        for (size_t r = 0; r < order->size(); ++r)
        {
            const size_t i = (*order)[r];
            if (i >= items) continue;
            s[i] += 1.0 / (k + (double) (r + 1));
            if (firstSeen[i] < 0) firstSeen[i] = seen++;
        }
    std::vector<size_t> out;
    for (size_t i = 0; i < items; ++i)
        if (firstSeen[i] >= 0) out.push_back (i);
    std::stable_sort (out.begin(), out.end(), [&] (size_t x, size_t y)
    {
        if (s[x] > s[y]) return true;           // higher first; equal scores keep the order first seen
        if (s[y] > s[x]) return false;
        return firstSeen[x] < firstSeen[y];
    });
    if (score != nullptr) *score = std::move (s);
    return out;
}

std::vector<size_t> spread (const std::vector<size_t>& order, const std::vector<double>& score,
                            const std::function<float (size_t, size_t)>& alike, std::vector<size_t> kept, int n, double lambda, int depth)
{
    std::vector<size_t> candidates;
    for (size_t i : order)
    {
        if ((int) candidates.size() >= depth) break;
        if (std::find (kept.begin(), kept.end(), i) == kept.end()) candidates.push_back (i);
    }
    std::vector<size_t> chosen;
    if (candidates.empty() || n <= 0)
        return chosen;
    double lo = 1.0e300, hi = -1.0e300;
    for (size_t i : candidates)
    {
        const double s = i < score.size() ? score[i] : 0.0;
        lo = juce::jmin (lo, s);
        hi = juce::jmax (hi, s);
    }
    std::vector<bool> used (candidates.size(), false);
    while ((int) chosen.size() < n && chosen.size() < candidates.size())
    {
        int best = -1;
        double bestValue = -1.0e300;
        for (size_t j = 0; j < candidates.size(); ++j)
        {
            if (used[j]) continue;
            const double s = candidates[j] < score.size() ? score[candidates[j]] : 0.0;
            const double relevance = hi > lo ? (s - lo) / (hi - lo) : 1.0;
            double redundancy = 0.0;
            if (alike && ! kept.empty())
            {
                redundancy = -1.0e300;
                for (size_t k : kept) redundancy = juce::jmax (redundancy, (double) alike (candidates[j], k));
            }
            const double value = alike ? lambda * relevance - (1.0 - lambda) * redundancy : -(double) j;
            if (value > bestValue) { bestValue = value; best = (int) j; }
        }
        if (best < 0) break;
        used[(size_t) best] = true;
        chosen.push_back (candidates[(size_t) best]);
        kept.push_back (candidates[(size_t) best]);
    }
    return chosen;
}
} // namespace blend

} // namespace cnoidal::assist
