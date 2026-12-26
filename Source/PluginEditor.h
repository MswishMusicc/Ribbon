#pragma once
#include "PluginProcessor.h"
class RibbonsEditor final : public juce::AudioProcessorEditor
{
public:
    explicit RibbonsEditor (RibbonsProcessor&);
    ~RibbonsEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    struct Look; struct Panel;
    RibbonsProcessor& proc; std::unique_ptr<Look> look; std::unique_ptr<Panel> panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RibbonsEditor)
};
