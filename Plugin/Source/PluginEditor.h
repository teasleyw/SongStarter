#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

namespace songstarter
{
  // A chip the user drags out of the plugin and drops onto FL Studio's
  // Channel Rack (new channels) or an existing channel (that part only).
  class DragChip : public juce::Component
  {
  public:
    DragChip(juce::String labelText, std::function<juce::File()> fileProviderFn, bool accent = false);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent&) override { dragStarted = false; }
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseEnter(const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override { hovered = false; repaint(); }

  private:
    juce::String label;
    std::function<juce::File()> fileProvider;
    bool isAccent;
    bool hovered = false;
    bool dragStarted = false;
  };

  class SongStarterAudioProcessorEditor : public juce::AudioProcessorEditor
  {
  public:
    explicit SongStarterAudioProcessorEditor(SongStarterAudioProcessor&);

    void paint(juce::Graphics& g) override;
    void resized() override;

  private:
    // (Re)creates one chip per stem for the current mode — the drum pieces
    // differ between loop and full song — and sizes the window to fit.
    void rebuildChips();

    SongStarterAudioProcessor& processor;

    juce::ComboBox keyBox, modeBox;
    juce::Slider seedSlider;
    juce::TextButton diceButton { juce::String::fromUTF8("\xf0\x9f\x8e\xb2") };
    juce::Label keyLabel, modeLabel, seedLabel, dragLabel, hintLabel;

    juce::OwnedArray<DragChip> chips;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAttachment, modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> seedAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SongStarterAudioProcessorEditor)
  };
}
