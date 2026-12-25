#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "LyricsEngine.h"

class LyricsProcessor : public juce::AudioProcessor
{
public:
    LyricsProcessor();
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Lyrics Map"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // dati salvati nel progetto (si toccano solo dal thread dell'interfaccia)
    juce::String lyrics;
    std::vector<int> overrides;   // battute scelte per sezione (0 = automatico)
    int firstBar = 1;             // battuta da cui parte il brano

    // posizione letta dal programma (scritta dal thread audio)
    std::atomic<double> ppq { 0.0 };
    std::atomic<double> bpm { 120.0 };
    std::atomic<int> tsNum { 4 }, tsDen { 4 };
    std::atomic<bool> playing { false }, hasPos { false };
};
