#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>

class ChickenPieProcessor : public juce::AudioProcessor
{
public:
    enum Choice { Undecided = 0, Yes = 1, No = 2 };

    ChickenPieProcessor();
    ~ChickenPieProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Chicken Pie"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Shared with the editor
    std::atomic<int>  choice { Undecided };
    std::atomic<bool> songIsPlaying { false };   // true while the built-in song is audible

private:
    struct Settings
    {
        float lowShelfDb, highShelfDb, lowpassHz, crush, drive, width, reverbWet, rate, wobble, glitch;
    };
    static Settings settingsFor (int choice);

    // song
    juce::AudioBuffer<float> song;
    double songRate = 44100.0;
    double songPos  = 0.0;
    float  songGain = 0.0f;          // ramps 0..1 so start/stop never clicks
    juce::AudioBuffer<float> songScratch;

    // effect chain state (smoothed towards the target each block)
    Settings cur;
    juce::IIRFilter lowShelf[2], highShelf[2], lowpass[2];
    float heldSample[2] { 0.f, 0.f };
    int   holdCounter[2] { 0, 0 };
    juce::Reverb reverb;
    double lfoPhase = 0.0;
    juce::Random rng;
    bool  gateOpen = true;
    int   gateLeft = 0;
    float gateGain = 1.0f;
    double hostRate = 44100.0;

    void loadSong();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChickenPieProcessor)
};
