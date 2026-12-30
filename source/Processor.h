#pragma once
#include <plugin_core/plugin_core.h>

class CompressorProcessor : public pc::PluginBase
{
public:
    static constexpr double lookaheadMs = 20.0;

    CompressorProcessor();
    void prepare (double, int) override;
    void clear() override;
    void render (juce::AudioBuffer<double>&, const juce::AudioBuffer<double>*) override;
    int latency() const override;
    int maxLatency() const override { return (int) (0.001 * lookaheadMs * rate) + 200; }
    juce::AudioProcessorEditor* createEditor() override;

    /** Character plus user parameters, as the detector sees them. */
    pc::DynamicsSettings settings() const;
    /** Static gain in dB including knee, range and make-up; what the transfer curve shows. */
    double staticGain (double levelDb) const;
    double makeup() const;

private:
    pc::ParamRef style, threshold, ratio, knee, range, attack, release, hold, autoRelease, lookOn, look, link,
                 lowCut, highCut, external, listen, output, autoGain, mix, oversampling;
    double rate = 48000;
    pc::Dynamics dynamics;
    pc::EqEngine<2> keyFilter;
    std::array<pc::Delay, 2> delay, keyDelay;
    pc::Oversampler audioOs, keyOs;
    juce::AudioBuffer<double> key;
    pc::Ramp gain, wet;
    int osIndex = -1;
};
