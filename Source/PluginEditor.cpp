#include "PluginEditor.h"

namespace
{
    const juce::Colour pieRed    { 0xffd7191f };
    const juce::Colour pieYellow { 0xffffc629 };
    const juce::Colour crust     { 0xffd9964a };
}

ChickenPieEditor::ChickenPieEditor (ChickenPieProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setSize (460, 340);

    for (auto* b : { &yesButton, &noButton })
    {
        addAndMakeVisible (b);
        b->setClickingTogglesState (false);
    }
    yesButton.onClick = [this] { pick (ChickenPieProcessor::Yes); };
    noButton.onClick  = [this] { pick (ChickenPieProcessor::No);  };

    styleButtons();
    startTimerHz (10);
}

void ChickenPieEditor::pick (int which)
{
    // clicking the active choice again goes back to the neutral song
    proc.choice.store (proc.choice.load() == which ? (int) ChickenPieProcessor::Undecided : which);
    styleButtons();
    repaint();
}

void ChickenPieEditor::styleButtons()
{
    const int c = proc.choice.load();
    auto paintBtn = [] (juce::TextButton& b, juce::Colour base, bool active)
    {
        b.setColour (juce::TextButton::buttonColourId,   active ? base : base.withAlpha (0.35f));
        b.setColour (juce::TextButton::textColourOffId,  juce::Colours::white);
        b.setColour (juce::ComboBox::outlineColourId,    active ? pieYellow : juce::Colours::transparentBlack);
    };
    paintBtn (yesButton, juce::Colour (0xff1f9d3a), c == ChickenPieProcessor::Yes);
    paintBtn (noButton,  pieRed.darker (0.4f),      c == ChickenPieProcessor::No);
}

void ChickenPieEditor::paint (juce::Graphics& g)
{
    g.fillAll (pieRed);

    auto area = getLocalBounds().toFloat();
    g.setColour (pieYellow);
    g.fillRect (area.removeFromTop (10.f));

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (30.f, juce::Font::bold));
    g.drawText ("CHICKEN PIE", 0, 22, getWidth(), 40, juce::Justification::centred);

    g.setColour (pieYellow);
    g.setFont (juce::FontOptions (20.f));
    g.drawText ("Do you want chicken pie?", 0, 66, getWidth(), 28, juce::Justification::centred);

    // a little pie
    const float cx = getWidth() * 0.5f, cy = 145.f;
    g.setColour (crust);
    g.fillEllipse (cx - 46.f, cy - 26.f, 92.f, 52.f);
    g.setColour (crust.brighter (0.3f));
    g.fillEllipse (cx - 38.f, cy - 30.f, 76.f, 40.f);
    g.setColour (crust.darker (0.4f));
    for (int i = -2; i <= 2; ++i)
        g.drawLine (cx + i * 12.f - 4.f, cy - 22.f, cx + i * 12.f + 4.f, cy - 8.f, 2.f);

    const int c = proc.choice.load();
    juce::String status = c == ChickenPieProcessor::Yes ? "Yes: fatter, brighter, wider. Good pie."
                        : c == ChickenPieProcessor::No  ? "No: muffled, crunchy, slow. Bad pie."
                                                        : "Make a choice...";
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (16.f));
    g.drawText (status, 0, 190, getWidth(), 24, juce::Justification::centred);

    g.setColour (juce::Colours::white.withAlpha (0.7f));
    g.setFont (juce::FontOptions (13.f));
    g.drawText (proc.songIsPlaying.load() ? "Playing the song (host is stopped)"
                                          : "Host is playing: song paused, audio passes through",
                0, 312, getWidth(), 20, juce::Justification::centred);
}

void ChickenPieEditor::resized()
{
    auto row = getLocalBounds().reduced (30, 0).withTrimmedTop (228).withHeight (62);
    const int w = (row.getWidth() - 16) / 2;
    yesButton.setBounds (row.removeFromLeft (w));
    row.removeFromLeft (16);
    noButton.setBounds (row);
}
