#include "TestKit.h"
#include "Processor.h"
using namespace pc;

std::unique_ptr<PluginBase> createPlugin() { return std::make_unique<CompressorProcessor>(); }
std::vector<tk::Settings> transparentSettings()
{
    return { { { "threshold", 0.f } }, { { "threshold", 0.f }, { "lookOn", 1.f } }, { { "threshold", 0.f }, { "os", 1.f } }, { { "threshold", 0.f }, { "os", 2.f }, { "lookOn", 1.f } } };
}
sig::Stereo showcaseSignal (double sr, double s) { return sig::mix (sr, s, 0.7); }
void showcase (PluginBase& p) { tk::set (p, { { "threshold", -24.f }, { "ratio", 4.f }, { "attack", 5.f }, { "release", 110.f }, { "output", 4.f }, { "style", 5.f } }); }

static const juce::StringArray styles { "Clean", "Classic", "Opto", "Vocal", "Master", "Bus", "Punch", "Pump" };

/** Steady-state gain in dB for a sine at the given level. */
static double steadyGain (CompressorProcessor& p, double levelDb, double f, double sr)
{
    const auto n = (int) (sr * 3);
    const auto in = tk::both (sig::sine (f, dbToGain (levelDb), sr, n));
    const auto out = tk::render (p, in, sr).out;
    const auto from = (int) (sr * 2.5), len = (int) (sr * 0.4);
    return gainToDb (std::abs (sig::tone (out.l, f, sr, from + p.getLatencySamples(), len)) / dbToGain (levelDb));
}

TEST ("Static curve: gain reduction against theory")
{
    // slow release: the detector then rides the crest of the tone, as the static law assumes
    for (int s = 0; s < styles.size(); ++s)
        for (auto ratio : { 2.f, 4.f, 20.f })
        {
            double worst = 0;
            for (auto level : { -40.0, -24.0, -20.0, -12.0, -3.0 })
            {
                CompressorProcessor p;
                tk::set (p, { { "style", (float) s }, { "threshold", -20.f }, { "ratio", ratio }, { "knee", 6.f }, { "attack", 1.f }, { "release", 300.f } });
                worst = std::max (worst, std::abs (steadyGain (p, level, 1000, 48000) - p.staticGain (level)));
            }
            tk::below (styles[s] + ", ratio " + juce::String (ratio, 0) + ":1: largest deviation, five levels", worst, s == 0 || s == 4 ? 0.1 : 0.5, "dB");
        }
}

TEST ("Static curve holds across the spectrum")
{
    for (auto f : { 40.0, 250.0, 1000.0, 4000.0, 12000.0 })
        for (auto sr : { 44100.0, 192000.0 })
        {
            CompressorProcessor p;
            tk::set (p, { { "threshold", -20.f }, { "ratio", 4.f }, { "knee", 0.f }, { "release", 300.f }, { "attack", 1.f } });
            tk::near (juce::String (f, 0) + " Hz at " + juce::String (sr / 1000, 1) + " kHz: gain for -8 dBFS in", steadyGain (p, -8, f, sr), -9.0, 0.2, "dB");
        }
}

TEST ("Attack and release times")
{
    // the 1 kHz carrier jumps from -40 to -10 dBFS and back; ratio inf, threshold -20: target reduction 10 dB
    for (auto sr : { 48000.0, 96000.0 })
        for (auto attack : { 1.f, 10.f, 50.f })
        {
            CompressorProcessor p;
            tk::set (p, { { "style", 6.f }, { "threshold", -20.f }, { "ratio", 100.f }, { "knee", 0.f }, { "attack", attack }, { "release", 200.f } });
            const auto n = (int) sr * 2, on = (int) sr / 2, off = (int) sr;
            sig::Mono x ((size_t) n);
            // a constant level isolates the ballistics from carrier ripple
            for (int i = 0; i < n; ++i) x[(size_t) i] = dbToGain (i >= on && i < off ? -10.0 : -40.0);
            const auto out = tk::render (p, tk::both (x), sr).out.l;
            auto gainAt = [&] (int i) { return gainToDb (out[(size_t) i] / x[(size_t) i]); };
            int a = on; while (gainAt (a) > -10.0 * 0.632) ++a;
            int r = off; while (gainAt (r) < -10.0 * 0.368) ++r;
            const auto tag = juce::String (sr / 1000, 0) + " kHz, attack " + juce::String (attack, 0) + " ms: ";
            tk::near (tag + "time to 63 %", (a - on) * 1000 / sr, attack, attack * 0.03 + 0.05, "ms");
            tk::near (tag + "release to 37 % (200 ms x 0.7 for Punch, plus detector fall)", (r - off) * 1000 / sr, 141, 4, "ms");
        }
}

TEST ("Lookahead catches transients")
{
    for (auto look : { 0.f, 5.f })
    {
        CompressorProcessor p;
        tk::set (p, { { "threshold", -20.f }, { "ratio", 100.f }, { "knee", 0.f }, { "attack", 1.f }, { "release", 200.f }, { "lookOn", 1.f }, { "look", look } });
        const auto n = 48000;
        auto x = sig::sine (2000, 0.5, 48000, n);
        for (int i = 0; i < n / 2; ++i) x[(size_t) i] *= 0.01;
        const auto out = tk::render (p, tk::both (x), 48000).out;
        const auto peak = gainToDb (sig::peak (out.l));
        if (look > 0) tk::below ("Overshoot above threshold with 5 ms lookahead, 1 ms attack", peak + 20, 0.5, "dB");
        else          tk::within ("Overshoot without lookahead (for comparison)", peak + 20, 5, 14, "dB");
    }
}

TEST ("Distortion on sustained tones")
{
    constexpr int size = 1 << 15;
    for (auto [f, limit] : std::initializer_list<std::pair<double, double>> { { 50, -50 }, { 200, -60 }, { 1000, -70 }, { 5000, -80 } })
    {
        CompressorProcessor p;
        tk::set (p, { { "threshold", -24.f }, { "ratio", 4.f }, { "attack", 10.f }, { "release", 200.f } });
        const auto tone = sig::onBin (f, 48000, size);
        const auto out = tk::render (p, tk::both (sig::sine (tone, 0.5, 48000, size + 96000)), 48000).out;
        tk::below ("Clean, about 13 dB reduction, " + juce::String (f, 0) + " Hz: THD+N", sig::residualDb (sig::spectrum (out.l, 96000, size), { juce::roundToInt (tone * size / 48000) }), limit, "dB");
    }
}

TEST ("Oversampling reduces aliasing from fast gain changes")
{
    // A 15 kHz tone driven with 5 us attack: the gain ripple mirrors products back below 15 kHz.
    double alias[3] {};
    constexpr int size = 1 << 15;
    for (int os = 0; os < 3; ++os)
    {
        CompressorProcessor p;
        tk::set (p, { { "style", 6.f }, { "threshold", -30.f }, { "ratio", 20.f }, { "attack", 0.005f }, { "release", 5.f }, { "os", (float) os } });
        const auto f = sig::onBin (15010, 48000, size);
        const auto spec = sig::spectrum (tk::render (p, tk::both (sig::sine (f, 0.5, 48000, size + 48000)), 48000).out.l, 48000, size);
        alias[os] = sig::residualDb (spec, { juce::roundToInt (f * size / 48000) });
        tk::info (juce::String (os == 0 ? "Off" : os == 1 ? "2x" : "4x") + ": everything but the tone", juce::String (alias[os], 1) + " dB");
    }
    tk::below ("4x relative to off", alias[2] - alias[0], -20, "dB");
}

TEST ("Oversampling filters: passband and phase")
{
    for (int os = 1; os <= 2; ++os)
        for (auto sr : { 44100.0, 96000.0 })
        {
            CompressorProcessor p;
            tk::set (p, { { "threshold", 0.f }, { "os", (float) os } });
            double mag = 0, phase = 0;
            for (auto f : { 30.0, 1000.0, 10000.0, 18000.0 })
            {
                const auto h = tk::response (p, f, sr, 0.01);
                mag = std::max (mag, std::abs (gainToDb (std::abs (h)))); phase = std::max (phase, std::abs (std::arg (h)) * 180 / pi);
            }
            const auto tag = juce::String (1 << os) + "x, " + juce::String (sr / 1000, 1) + " kHz, 30 Hz - 18 kHz: ";
            tk::below (tag + "magnitude ripple", mag, 0.01, "dB");
            tk::below (tag + "phase after latency", phase, 0.1, "deg");
        }
}

TEST ("Sidechain, link and mix")
{
    const auto quiet = tk::both (sig::sine (500, 0.05, 48000, 96000)), loud = tk::both (sig::sine (100, 0.7, 48000, 96000));
    CompressorProcessor p;
    tk::set (p, { { "threshold", -30.f }, { "ratio", 10.f }, { "external", 1.f } });
    const auto ducked = tk::render (p, quiet, 48000, { 512 }, &loud).out;
    tk::below ("Quiet input ducked by a loud external key", gainToDb (sig::rms (ducked.l, 48000) / sig::rms (quiet.l, 48000)), -15, "dB");
    const auto alone = tk::render (p, quiet, 48000).out;
    tk::near ("Same without a key connected: falls back to the input", gainToDb (sig::rms (alone.l, 48000) / sig::rms (quiet.l, 48000)), p.staticGain (gainToDb (0.05)), 0.3, "dB");

    sig::Stereo uneven { sig::sine (500, 0.5, 48000, 96000), sig::sine (500, 0.02, 48000, 96000) };
    for (auto link : { 0.f, 100.f })
    {
        CompressorProcessor q;
        tk::set (q, { { "threshold", -24.f }, { "ratio", 4.f }, { "link", link } });
        const auto out = tk::render (q, uneven, 48000).out;
        const auto l = gainToDb (sig::rms (out.l, 48000) / sig::rms (uneven.l, 48000)), r = gainToDb (sig::rms (out.r, 48000) / sig::rms (uneven.r, 48000));
        if (link > 50) tk::near ("Linked: gain difference between channels", l - r, 0, 0.01, "dB");
        else           tk::near ("Unlinked: quiet channel is left alone", r, 0, 0.05, "dB");
    }
    CompressorProcessor dry;
    tk::set (dry, { { "threshold", -40.f }, { "ratio", 20.f }, { "mix", 0.f } });
    const auto out = tk::render (dry, uneven, 48000).out;
    double d = 0; for (size_t i = 0; i < out.l.size(); ++i) d = std::max (d, std::abs (out.l[i] - uneven.l[i]));
    tk::below ("Mix at 0 %: difference to the input", d, 1e-12);
}
