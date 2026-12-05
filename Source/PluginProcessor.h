#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Downloader.h"

class YTImporterAudioProcessor : public juce::AudioProcessor
{
public:
    YTImporterAudioProcessor();
    ~YTImporterAudioProcessor() override = default;

    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "YT Importer"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}

    Downloader downloader; // lives here so downloads keep going if the window is closed

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(YTImporterAudioProcessor)
};
