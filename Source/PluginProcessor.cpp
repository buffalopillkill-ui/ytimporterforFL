#include "PluginProcessor.h"
#include "PluginEditor.h"

YTImporterAudioProcessor::YTImporterAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

bool YTImporterAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void YTImporterAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    buffer.clear(); // this plugin is a utility: it makes no sound itself
}

juce::AudioProcessorEditor* YTImporterAudioProcessor::createEditor()
{
    return new YTImporterAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new YTImporterAudioProcessor();
}
