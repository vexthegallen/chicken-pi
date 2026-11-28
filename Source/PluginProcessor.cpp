#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <BinaryData.h>
#include <cmath>

ChickenPieProcessor::ChickenPieProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    cur = settingsFor (Undecided);
    loadSong();
}

void ChickenPieProcessor::loadSong()
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();

    auto stream = std::make_unique<juce::MemoryInputStream> (BinaryData::song_flac,
                                                             (size_t) BinaryData::song_flacSize,
                                                             false);
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (std::move (stream)));
    if (reader == nullptr)
        return;

    const int len = (int) reader->lengthInSamples;
    song.setSize (2, len);
    reader->read (&song, 0, len, 0, true, true);
    if (reader->numChannels == 1)
        song.copyFrom (1, 0, song, 0, 0, len);
    songRate = reader->sampleRate;
}

// The "good" and "bad" sound of the plugin lives here.
ChickenPieProcessor::Settings ChickenPieProcessor::settingsFor (int c)
{
    //                 lowDb highDb lpHz     crush drive width reverb rate  wobble glitch
    if (c == Yes) return { +6.f, +4.f, 20000.f, 0.f,  1.6f, 1.35f, 0.18f, 1.04f, 0.f, 0.f };  // fat, bright, wide, a bit faster
    if (c == No)  return { -8.f, -10.f, 900.f,  0.85f, 1.0f, 0.4f,  0.f,   0.80f, 0.035f, 1.f }; // muffled, crunchy, mono-ish, slow + wobbly
    return               {  0.f,  0.f, 20000.f, 0.f,  1.0f, 1.0f,  0.f,   1.0f,  0.f, 0.f };
}

void ChickenPieProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    hostRate = sampleRate;
    songScratch.setSize (2, samplesPerBlock);
    reverb.setSampleRate (sampleRate);
    reverb.reset();
    for (int ch = 0; ch < 2; ++ch)
    {
        lowShelf[ch].reset(); highShelf[ch].reset(); lowpass[ch].reset();
        holdCounter[ch] = 0; heldSample[ch] = 0.f;
    }
}

bool ChickenPieProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && l.getMainInputChannelSet()  == juce::AudioChannelSet::stereo();
}

void ChickenPieProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || n == 0)
        return;

    // ---- is the host playing? ---------------------------------------------------
    bool hostPlaying = false;
    if (auto* ph = getPlayHead())
        if (auto info = ph->getPosition())
            hostPlaying = info->getIsPlaying();

    // Standalone has no transport, so the song plays there as well
    const float gainTarget = (hostPlaying || song.getNumSamples() == 0) ? 0.0f : 1.0f;

    // ---- smooth effect settings towards the current choice -------------------------
    const Settings t = settingsFor (choice.load());
    auto glide = [] (float& a, float b, float k = 0.12f) { a += (b - a) * k; };
    glide (cur.lowShelfDb, t.lowShelfDb); glide (cur.highShelfDb, t.highShelfDb);
    glide (cur.crush, t.crush);           glide (cur.drive, t.drive);
    glide (cur.width, t.width);           glide (cur.reverbWet, t.reverbWet);
    glide (cur.rate, t.rate, 0.03f);      glide (cur.wobble, t.wobble);  glide (cur.glitch, t.glitch);
    // filter cutoff glides in log space so it sweeps naturally
    cur.lowpassHz = std::exp (std::log (cur.lowpassHz) + (std::log (t.lowpassHz) - std::log (cur.lowpassHz)) * 0.12f);

    const double sr = hostRate;
    for (int ch = 0; ch < 2; ++ch)
    {
        lowShelf[ch].setCoefficients  (juce::IIRCoefficients::makeLowShelf  (sr, 120.0,  0.7, juce::Decibels::decibelsToGain (cur.lowShelfDb)));
        highShelf[ch].setCoefficients (juce::IIRCoefficients::makeHighShelf (sr, 5000.0, 0.7, juce::Decibels::decibelsToGain (cur.highShelfDb)));
        lowpass[ch].setCoefficients   (juce::IIRCoefficients::makeLowPass   (sr, juce::jlimit (200.0, sr * 0.45, (double) cur.lowpassHz), 0.9));
    }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    // ---- built-in song (only audible while nothing is playing) ----------------------
    const int songLen = song.getNumSamples();
    if (songLen > 0 && (songGain > 0.0f || gainTarget > 0.0f))
    {
        const float* sL = song.getReadPointer (0);
        const float* sR = song.getReadPointer (1);
        const double baseStep = songRate / sr;
        const float ramp = 1.0f / (0.03f * (float) sr);      // 30 ms fade

        for (int i = 0; i < n; ++i)
        {
            if (songGain < gainTarget)      songGain = juce::jmin (gainTarget, songGain + ramp);
            else if (songGain > gainTarget) songGain = juce::jmax (gainTarget, songGain - ramp);

            // tape-style speed: rate changes pitch AND tempo; wobble = wow/flutter
            lfoPhase += juce::MathConstants<double>::twoPi * 0.45 / sr;
            if (lfoPhase > juce::MathConstants<double>::twoPi) lfoPhase -= juce::MathConstants<double>::twoPi;
            const double step = baseStep * (cur.rate * (1.0 + cur.wobble * std::sin (lfoPhase)));

            const int   i0 = (int) songPos;
            const int   i1 = (i0 + 1) % songLen;
            const float f  = (float) (songPos - i0);
            L[i] += songGain * (sL[i0] + (sL[i1] - sL[i0]) * f);
            R[i] += songGain * (sR[i0] + (sR[i1] - sR[i0]) * f);

            songPos += step;
            if (songPos >= songLen) songPos -= songLen;       // loop
        }
    }
    songIsPlaying.store (songGain > 0.0f);

    // ---- effect chain on everything that leaves the plugin ------------------------
    const int   holdN   = 1 + (int) std::round (cur.crush * 7.0f);                    // sample-rate reduction
    const float levels  = std::pow (2.0f, 16.0f - cur.crush * 11.0f);                 // 16 bit -> 5 bit
    const float driveN  = 1.0f / std::tanh (cur.drive);
    float* chans[2] = { L, R };

    for (int ch = 0; ch < 2; ++ch)
    {
        float* d = chans[ch];
        for (int i = 0; i < n; ++i)
        {
            float x = lowShelf[ch].processSingleSampleRaw (d[i]);
            x = highShelf[ch].processSingleSampleRaw (x);
            x = lowpass[ch].processSingleSampleRaw (x);

            if (cur.drive > 1.001f)                       // warm saturation (the "good" crunch)
                x = std::tanh (x * cur.drive) * driveN;

            if (cur.crush > 0.01f)                        // bitcrusher (the "bad" crunch)
            {
                if (++holdCounter[ch] >= holdN) holdCounter[ch] = 0;
                if (holdCounter[ch] == 0)
                    heldSample[ch] = std::round (juce::jlimit (-1.f, 1.f, x) * levels) / levels;
                x = x + (heldSample[ch] - x) * juce::jmin (1.0f, cur.crush * 1.2f);
            }
            d[i] = x;
        }
    }

    // stereo width (mid/side)
    for (int i = 0; i < n; ++i)
    {
        const float m = 0.5f * (L[i] + R[i]);
        const float s = 0.5f * (L[i] - R[i]) * cur.width;
        L[i] = m + s;  R[i] = m - s;
    }

    // reverb tail for the good option
    juce::Reverb::Parameters rp;
    rp.roomSize = 0.55f; rp.damping = 0.45f; rp.width = 1.0f;
    rp.wetLevel = cur.reverbWet; rp.dryLevel = 1.0f - 0.3f * cur.reverbWet; rp.freezeMode = 0.f;
    reverb.setParameters (rp);
    reverb.processStereo (L, R, n);

    // random dropouts / stutter on everything (the "bad" option), also hits the host's audio
    if (cur.glitch > 0.02f || gateGain < 0.999f)
    {
        for (int i = 0; i < n; ++i)
        {
            if (--gateLeft <= 0)
            {
                gateOpen = ! gateOpen;
                gateLeft = (int) (sr * (gateOpen ? 0.15 + 0.35 * rng.nextFloat()    // open 150-500 ms
                                                 : 0.04 + 0.10 * rng.nextFloat())); // dropped 40-140 ms
            }
            const float tgt = (gateOpen || cur.glitch < 0.02f) ? 1.0f : 1.0f - 0.95f * cur.glitch;
            gateGain += (tgt - gateGain) * 0.01f;
            L[i] *= gateGain;  R[i] *= gateGain;
        }
    }

    // keep things civil
    const float out = (choice.load() == Yes) ? 0.85f : 1.0f;
    for (int i = 0; i < n; ++i)
    {
        L[i] = juce::jlimit (-1.f, 1.f, L[i] * out);
        R[i] = juce::jlimit (-1.f, 1.f, R[i] * out);
    }
}

juce::AudioProcessorEditor* ChickenPieProcessor::createEditor() { return new ChickenPieEditor (*this); }

void ChickenPieProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream (destData, true).writeInt (choice.load());
}

void ChickenPieProcessor::setStateInformation (const void* data, int size)
{
    if (size >= 4)
        choice.store (juce::jlimit (0, 2, juce::MemoryInputStream (data, (size_t) size, false).readInt()));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChickenPieProcessor(); }
