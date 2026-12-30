#include "Processor.h"
#include "Editor.h"
using namespace pc;

namespace
{
/** Behaviour behind each entry of the style menu. */
struct Character { double rmsMs, decayMs, holdMs, kneeAdd, attackScale, releaseScale; bool feedback, autoRelease; };
constexpr Character characters[] {
    //            rms  decay hold knee  atk  rel   fb     auto
    /* Clean   */ { 0,    2,  12,   0,  1.0, 1.0, false, false },
    /* Classic */ { 0,    0,   0,   6,  1.0, 1.0, true,  false },
    /* Opto    */ { 8,    0,   0,  12,  1.8, 1.6, true,  true  },
    /* Vocal   */ { 5,    0,   0,   6,  1.0, 0.8, false, true  },
    /* Master  */ { 0,   20,   5,   9,  1.2, 1.2, false, true  },
    /* Bus     */ { 0,    3,   0,   3,  1.0, 1.0, true,  true  },
    /* Punch   */ { 0,    1,   0,   0,  1.0, 0.7, false, false },
    /* Pump    */ { 0,    1,  12,   3,  0.7, 0.5, false, false },
};

param::Layout layout()
{
    param::Layout l;
    l.add (param::choice ("style", "Style", { "Clean", "Classic", "Opto", "Vocal", "Master", "Bus", "Punch", "Pump" }));
    l.add (param::db ("threshold", "Threshold", -60, 0, -18));
    l.add (param::number ("ratio", "Ratio", param::skewed (1, 100, 4), 4, {}, [] (float v) { return v > 99 ? juce::String ("inf:1") : juce::String (v, v < 10 ? 2 : 1) + ":1"; }));
    l.add (param::db ("knee", "Knee", 0, 48, 9));
    l.add (param::db ("range", "Range", 0, 60, 60));
    l.add (param::ms ("attack", "Attack", 0.005f, 250, 10, 8));
    l.add (param::ms ("release", "Release", 5, 2500, 150, 120));
    l.add (param::ms ("hold", "Hold", 0, 500, 50, 0));
    l.add (param::toggle ("auto", "Auto release", false));
    l.add (param::toggle ("lookOn", "Lookahead on", false));
    l.add (param::ms ("look", "Lookahead", 0, (float) CompressorProcessor::lookaheadMs, 5, 2));
    l.add (param::percent ("link", "Stereo link", 0, 100, 100));
    l.add (param::freq ("lowCut", "Sidechain low cut", 20, 20, 2000));
    l.add (param::freq ("highCut", "Sidechain high cut", 20000, 200, 20000));
    l.add (param::toggle ("external", "External sidechain", false));
    l.add (param::toggle ("listen", "Listen to sidechain", false));
    l.add (param::db ("output", "Output", -36, 36, 0));
    l.add (param::toggle ("autoGain", "Auto gain", false));
    l.add (param::percent ("mix", "Mix", 0, 100, 100));
    l.add (param::choice ("os", "Oversampling", { "Oversampling off", "2x oversampling", "4x oversampling" }));
    return l;
}

std::vector<Preset> presets()
{
    return {
        { "Vocal levelling", { { "style", 3 }, { "threshold", -24 }, { "ratio", 3 }, { "attack", 6 }, { "release", 90 }, { "lowCut", 90 }, { "autoGain", 1 } } },
        { "Drum bus glue",   { { "style", 5 }, { "threshold", -16 }, { "ratio", 4 }, { "attack", 30 }, { "release", 100 }, { "lowCut", 70 }, { "output", 2 } } },
        { "Kick and snare punch", { { "style", 6 }, { "threshold", -20 }, { "ratio", 5 }, { "attack", 22 }, { "release", 70 }, { "output", 4 } } },
        { "Bass control",    { { "style", 2 }, { "threshold", -26 }, { "ratio", 5 }, { "attack", 12 }, { "release", 160 }, { "output", 5 } } },
        { "Master, 1-2 dB",  { { "style", 4 }, { "threshold", -14 }, { "ratio", 1.6f }, { "knee", 18 }, { "attack", 30 }, { "release", 200 }, { "lowCut", 60 }, { "os", 1 } } },
        { "Parallel smash",  { { "style", 1 }, { "threshold", -40 }, { "ratio", 12 }, { "attack", 1 }, { "release", 60 }, { "mix", 35 }, { "output", 3 } } },
        { "Sidechain pump",  { { "style", 7 }, { "threshold", -30 }, { "ratio", 10 }, { "attack", 1 }, { "release", 220 }, { "range", 14 }, { "external", 1 } } },
        { "Tight rhythm guitar", { { "style", 0 }, { "threshold", -22 }, { "ratio", 3 }, { "attack", 14 }, { "release", 80 }, { "lowCut", 120 }, { "output", 2 } } },
    };
}
}

CompressorProcessor::CompressorProcessor()
    : PluginBase ({ "Compressor", 0xffffb340, true, presets() }, layout()),
      style (ref ("style")), threshold (ref ("threshold")), ratio (ref ("ratio")), knee (ref ("knee")), range (ref ("range")),
      attack (ref ("attack")), release (ref ("release")), hold (ref ("hold")), autoRelease (ref ("auto")), lookOn (ref ("lookOn")),
      look (ref ("look")), link (ref ("link")), lowCut (ref ("lowCut")), highCut (ref ("highCut")), external (ref ("external")),
      listen (ref ("listen")), output (ref ("output")), autoGain (ref ("autoGain")), mix (ref ("mix")), oversampling (ref ("os")) {}

DynamicsSettings CompressorProcessor::settings() const
{
    const auto& c = characters[style.index()];
    DynamicsSettings s;
    s.curve = { DynamicsMode::compress, threshold, ratio >= 99.5f ? 1.0e6 : ratio, knee + c.kneeAdd, range };
    s.attackMs = attack * c.attackScale;
    s.releaseMs = release * c.releaseScale;
    s.holdMs = hold + c.holdMs;
    s.rmsMs = c.rmsMs;
    s.decayMs = c.decayMs;
    s.feedback = c.feedback;
    s.autoRelease = c.autoRelease || autoRelease.on();
    s.link = link * 0.01;
    return s;
}

double CompressorProcessor::makeup() const
{
    // half of the reduction a full-scale signal would get: close to loudness-neutral on mixed material
    return output + (autoGain.on() ? -0.5 * settings().curve (0.0) : 0.0);
}

double CompressorProcessor::staticGain (double level) const { return settings().curve (level) + makeup(); }

int CompressorProcessor::latency() const
{
    return (lookOn.on() ? (int) std::lround (lookaheadMs * 0.001 * rate) : 0) + audioOs.latency (oversampling.index());
}

void CompressorProcessor::prepare (double sr, int)
{
    rate = sr;
    audioOs.prepare (2, chunk, 2);
    keyOs.prepare (2, chunk, 2);
    key.setSize (2, chunk);
    keyFilter.prepare (sr);
    for (auto* set : { &delay, &keyDelay }) for (auto& d : *set) d.prepare ((int) (lookaheadMs * 0.001 * sr) + 1);
    gain.prepare (sr);
    wet.prepare (sr);
    gain.snap (dbToGain (makeup()));
    wet.snap (mix * 0.01);
    osIndex = -1;
}

void CompressorProcessor::clear()
{
    dynamics.reset(); keyFilter.reset();
    for (auto* set : { &delay, &keyDelay }) for (auto& d : *set) d.clear();
    audioOs.reset(); keyOs.reset();
}

void CompressorProcessor::render (juce::AudioBuffer<double>& audio, const juce::AudioBuffer<double>* side)
{
    const auto n = audio.getNumSamples(), channels = audio.getNumChannels();
    if (osIndex != oversampling.index())
    {
        osIndex = oversampling.index();
        audioOs.setIndex (osIndex); keyOs.setIndex (osIndex);
        dynamics.prepare (rate * audioOs.factor());
    }

    // detector path: source, filters
    juce::AudioBuffer<double> k (key.getArrayOfWritePointers(), channels, n);
    const auto& source = external.on() && side != nullptr ? *side : audio;
    for (int ch = 0; ch < channels; ++ch) k.copyFrom (ch, 0, source, ch, 0, n);
    EqBand cut;
    cut.on = lowCut > 20.5f;
    cut.spec = { FilterType::lowCut, lowCut, 0, 0.70710678, 2 };
    keyFilter.set (0, cut);
    cut.on = highCut < 19900.0f;
    cut.spec = { FilterType::highCut, highCut, 0, 0.70710678, 2 };
    keyFilter.set (1, cut);
    keyFilter.finishSetup();
    keyFilter.process (k, nullptr);

    // With lookahead the audio waits a fixed 20 ms and the detector waits the remainder.
    if (lookOn.on())
    {
        const auto fixed = (int) std::lround (lookaheadMs * 0.001 * rate), wait = fixed - (int) std::lround (look * 0.001 * rate);
        for (int ch = 0; ch < channels; ++ch)
            for (int i = 0; i < n; ++i)
            {
                audio.setSample (ch, i, delay[(size_t) ch].process (audio.getSample (ch, i), fixed));
                k.setSample (ch, i, keyDelay[(size_t) ch].process (k.getSample (ch, i), wait));
            }
    }

    if (listen.on())
    {
        for (int ch = 0; ch < channels; ++ch) audio.copyFrom (ch, 0, k, ch, 0, n);
        audioOs.process (juce::dsp::AudioBlock<double> (audio), [] (auto&) {});
        return;
    }

    dynamics.set (settings());
    gain.set (dbToGain (makeup()));
    wet.set (mix * 0.01);
    const auto factor = audioOs.factor();
    juce::dsp::AudioBlock<double> audioBlock (audio), keyBlock (k);

    keyOs.process (keyBlock, [&] (juce::dsp::AudioBlock<double>& hiKey)
    {
        audioOs.process (audioBlock, [&] (juce::dsp::AudioBlock<double>& hi)
        {
            double g = 1, w = 1;
            for (int i = 0; i < n * factor; ++i)
            {
                if (i % factor == 0) { g = gain.next(); w = wet.next(); }
                double d[2] {}, db[2] {};
                for (int ch = 0; ch < channels; ++ch) d[ch] = hiKey.getSample (ch, i);
                dynamics.tick (d, channels, db);
                double in = 0, out = 0;
                for (int ch = 0; ch < channels; ++ch)
                {
                    const auto x = hi.getSample (ch, i), y = x * (1.0 + w * (dbToGain (db[ch]) * g - 1.0));
                    hi.setSample (ch, i, y);
                    in = std::max (in, std::abs (x)); out = std::max (out, std::abs (y));
                }
                if (i % factor == 0) scopeTick (in, out, std::min (db[0], channels > 1 ? db[1] : 0.0));
            }
        });
    });
}

juce::AudioProcessorEditor* CompressorProcessor::createEditor() { return new CompressorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CompressorProcessor(); }
