#include "Editor.h"
using namespace pc;

CompressorEditor::CompressorEditor (CompressorProcessor& p)
    : EditorBase (p, 1000, 640, 860, 540),
      history (p, "threshold"), transfer (p, [&p] (double l) { return p.staticGain (l); }), style (p, "style"),
      threshold (p, "threshold", "Threshold"), ratio (p, "ratio", "Ratio"), knee (p, "knee", "Knee"), range (p, "range", "Range"),
      attack (p, "attack", "Attack"), release (p, "release", "Release"), hold (p, "hold", "Hold"), look (p, "look", "Lookahead"),
      link (p, "link", "Stereo link"), lowCut (p, "lowCut", "SC low cut"), highCut (p, "highCut", "SC high cut"), mix (p, "mix", "Mix"), output (p, "output", "Output"),
      autoRelease (p, "auto", "Auto release"), lookOn (p, "lookOn", "Lookahead"), external (p, "external", "External SC"), listen (p, "listen", "Listen SC"), autoGain (p, "autoGain", "Auto gain"),
      oversampling (p, "os")
{
    for (auto* c : std::initializer_list<juce::Component*> { &history, &transfer, &style, &threshold, &ratio, &knee, &range, &attack, &release, &hold, &look, &link,
             &lowCut, &highCut, &mix, &output, &autoRelease, &lookOn, &external, &listen, &autoGain, &oversampling })
        addAndMakeVisible (c);
    history.setTooltip ("Input (grey), output (amber) and gain reduction (red). Drag the dashed line to set the threshold.");
    autoGain.setTooltip ("Adds half the reduction a full-scale signal would receive");
    lookOn.setTooltip ("Lets the detector see up to 20 ms ahead. Adds 20 ms of latency.");
    open();
}

void CompressorEditor::refresh()
{
    look.setEnabled (lookOn.getToggleState());
    history.refresh();
    transfer.refresh();
}

void CompressorEditor::layoutBody (juce::Rectangle<int> r)
{
    auto lower = r.removeFromBottom (100);
    r.removeFromBottom (6);
    auto upper = r.removeFromBottom (118);
    r.removeFromBottom (8);
    style.setBounds (r.removeFromBottom (28));
    r.removeFromBottom (8);
    transfer.setBounds (r.removeFromRight (std::min (r.getHeight(), r.getWidth() / 3)));
    r.removeFromRight (8);
    history.setBounds (r);
    layoutRow (upper, { &threshold, &ratio, &knee, &attack, &release, &output });
    auto toggles = lower.removeFromRight (120);
    lower.removeFromRight (10);
    layoutRow (lower, { &range, &hold, &look, &link, &lowCut, &highCut, &mix });
    const auto h = toggles.getHeight() / 5;
    for (auto* c : std::initializer_list<juce::Component*> { &autoRelease, &lookOn, &autoGain, &external, &listen }) c->setBounds (toggles.removeFromTop (h).reduced (0, 1));
}

void CompressorEditor::layoutFooter (juce::Rectangle<int> r) { oversampling.setBounds (r.removeFromLeft (160)); }
