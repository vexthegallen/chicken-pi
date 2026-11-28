#pragma once
#include "PluginProcessor.h"

class ChickenPieEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ChickenPieEditor (ChickenPieProcessor&);
    ~ChickenPieEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { repaint(); }
    void pick (int which);
    void styleButtons();

    ChickenPieProcessor& proc;
    juce::TextButton yesButton { "YES, chicken pie" };
    juce::TextButton noButton  { "NO chicken pie" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChickenPieEditor)
};
