#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// A box you can drag the finished WAV out of and drop onto FL Studio's playlist / channel rack.
class DragBox : public juce::Component
{
public:
    void setFile(const juce::File& f) { file = f; repaint(); }

    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        const bool ready = file.existsAsFile();
        g.setColour(ready ? juce::Colour(0xff2e7d32) : juce::Colour(0xff2a2a33));
        g.fillRoundedRectangle(r, 10.0f);
        g.setColour(ready ? juce::Colours::white : juce::Colours::grey);
        g.drawRoundedRectangle(r, 10.0f, 1.5f);

        g.setFont(juce::Font(juce::FontOptions(17.0f, juce::Font::bold)));
        g.drawText(ready ? "DRAG THIS INTO FL STUDIO" : "Your audio will appear here",
                   getLocalBounds().withTrimmedBottom(ready ? 22 : 0),
                   juce::Justification::centred);
        if (ready)
        {
            g.setFont(juce::Font(juce::FontOptions(13.0f)));
            g.drawText(file.getFileName(), getLocalBounds().withTrimmedTop(32).reduced(8, 0),
                       juce::Justification::centred);
        }
        setMouseCursor(ready ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (!file.existsAsFile() || dragging || e.getDistanceFromDragStart() < 6) return;
        dragging = true;
        juce::StringArray files;
        files.add(file.getFullPathName());
        juce::DragAndDropContainer::performExternalDragDropOfFiles(files, false, this, [this] { dragging = false; });
        dragging = false;
    }

    void mouseUp(const juce::MouseEvent&) override { dragging = false; }

private:
    juce::File file;
    bool dragging = false;
};

class YTImporterAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit YTImporterAudioProcessorEditor(YTImporterAudioProcessor&);
    ~YTImporterAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void startDownload();

    YTImporterAudioProcessor& audioProcessor;

    double progressValue = -1.0;
    juce::TextEditor urlBox;
    juce::TextButton pasteButton { "Paste" };
    juce::TextButton downloadButton { "Download as WAV" };
    juce::TextButton cancelButton { "Cancel" };
    juce::TextButton openFolderButton { "Open folder" };
    juce::TextButton updateButton { "Update yt-dlp" };
    juce::ProgressBar progressBar { progressValue };
    juce::Label statusLabel;
    DragBox dragBox;
    juce::File shownFile;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(YTImporterAudioProcessorEditor)
};
