#include "PluginEditor.h"

YTImporterAudioProcessorEditor::YTImporterAudioProcessorEditor(YTImporterAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(600, 360);

    urlBox.setMultiLine(false);
    urlBox.setReturnKeyStartsNewLine(false);
    urlBox.setTextToShowWhenEmpty("Paste a YouTube link here...", juce::Colours::grey);
    urlBox.setFont(juce::Font(juce::FontOptions(16.0f)));
    urlBox.onReturnKey = [this] { startDownload(); };
    addAndMakeVisible(urlBox);

    addAndMakeVisible(pasteButton);
    addAndMakeVisible(downloadButton);
    addAndMakeVisible(cancelButton);
    addAndMakeVisible(openFolderButton);
    addAndMakeVisible(updateButton);
    addAndMakeVisible(progressBar);
    addAndMakeVisible(statusLabel);
    addAndMakeVisible(dragBox);

    statusLabel.setJustificationType(juce::Justification::centredLeft);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    statusLabel.setText("Ready.", juce::dontSendNotification);
    progressBar.setPercentageDisplay(true);

    pasteButton.onClick = [this]
    {
        urlBox.setText(juce::SystemClipboard::getTextFromClipboard().trim(), true);
    };
    downloadButton.onClick = [this] { startDownload(); };
    cancelButton.onClick = [this] { audioProcessor.downloader.cancel(); };
    openFolderButton.onClick = []
    {
        auto dir = Downloader::outputDir();
        dir.createDirectory();
        dir.revealToUser();
    };
    updateButton.onClick = [this] { audioProcessor.downloader.startUpdate(); };

    // show a result that finished while the window was closed
    shownFile = audioProcessor.downloader.getResultFile();
    dragBox.setFile(shownFile);

    startTimerHz(10);
}

YTImporterAudioProcessorEditor::~YTImporterAudioProcessorEditor()
{
    stopTimer();
}

void YTImporterAudioProcessorEditor::startDownload()
{
    audioProcessor.downloader.startDownload(urlBox.getText());
}

void YTImporterAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1b1b22));
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(22.0f, juce::Font::bold)));
    g.drawText("YT IMPORTER", 20, 14, 300, 32, juce::Justification::centredLeft);
}

void YTImporterAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced(20);
    r.removeFromTop(36);

    auto row1 = r.removeFromTop(36);
    pasteButton.setBounds(row1.removeFromRight(80));
    row1.removeFromRight(8);
    urlBox.setBounds(row1);

    r.removeFromTop(10);
    auto row2 = r.removeFromTop(36);
    downloadButton.setBounds(row2.removeFromLeft(200));
    row2.removeFromLeft(8);
    cancelButton.setBounds(row2.removeFromLeft(90));
    updateButton.setBounds(row2.removeFromRight(130));
    row2.removeFromRight(8);
    openFolderButton.setBounds(row2.removeFromRight(110));

    r.removeFromTop(12);
    progressBar.setBounds(r.removeFromTop(22));
    r.removeFromTop(6);
    statusLabel.setBounds(r.removeFromTop(26));

    r.removeFromTop(10);
    dragBox.setBounds(r);
}

void YTImporterAudioProcessorEditor::timerCallback()
{
    auto& dl = audioProcessor.downloader;
    const bool busy = dl.isBusy();

    progressValue = dl.getProgress();
    statusLabel.setText(dl.getMessage().isEmpty() ? juce::String("Ready.") : dl.getMessage(),
                        juce::dontSendNotification);

    downloadButton.setEnabled(!busy);
    updateButton.setEnabled(!busy);
    cancelButton.setEnabled(busy);
    statusLabel.setColour(juce::Label::textColourId,
                          dl.getState() == Downloader::State::Failed ? juce::Colour(0xffff8a80)
                                                                     : juce::Colours::lightgrey);

    const auto result = dl.getResultFile();
    if (result != shownFile)
    {
        shownFile = result;
        dragBox.setFile(shownFile);
    }
}
