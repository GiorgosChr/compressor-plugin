#pragma once
#include "Processor.h"

class CompressorEditor : public pc::EditorBase
{
public:
    explicit CompressorEditor (CompressorProcessor&);

private:
    void layoutBody (juce::Rectangle<int>) override;
    void layoutFooter (juce::Rectangle<int>) override;
    void refresh() override;

    pc::HistoryView history;
    pc::TransferView transfer;
    pc::Segments style;
    pc::Knob threshold, ratio, knee, range, attack, release, hold, look, link, lowCut, highCut, mix, output;
    pc::Toggle autoRelease, lookOn, external, listen, autoGain;
    pc::Choice oversampling;
};
