#include "PluginEditor.h"

#include "SongBuilder.h"

namespace songstarter
{
  namespace
  {
    const juce::Colour kBackground { 0xff16101f };
    const juce::Colour kTitleText  { 0xfff5edff };
    const juce::Colour kSubtle     { 0xff9f8fb8 };
    const juce::Colour kLabelText  { 0xffc9bbdd };
    const juce::Colour kChipBg     { 0xff241a33 };
    const juce::Colour kChipText   { 0xffe6dbf5 };
    const juce::Colour kAccent     { 0xffe91e8c };
    const juce::Colour kHintText   { 0xff6f6187 };
    const juce::Colour kOutline    { 0xff3a2b52 };

    constexpr int kChipColumns = 4;

    // "01 Drums - Kick" -> "Kick", "03 Chord Stabs" -> "Chord Stabs"
    juce::String chipLabel(const std::string& stemName)
    {
      juce::String s(stemName);
      int dash = s.lastIndexOf(" - ");
      if (dash >= 0) return s.substring(dash + 3);
      return s.fromFirstOccurrenceOf(" ", false, false);
    }
  }

  DragChip::DragChip(juce::String labelText, std::function<juce::File()> fileProviderFn, bool accent)
    : label(std::move(labelText)), fileProvider(std::move(fileProviderFn)), isAccent(accent)
  {
    setMouseCursor(juce::MouseCursor::DraggingHandCursor);
  }

  void DragChip::paint(juce::Graphics& g)
  {
    auto background = isAccent ? kAccent : kChipBg;
    if (hovered) background = background.brighter(0.12f);
    g.setColour(background);
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), 7.0f);
    g.setColour(isAccent ? juce::Colours::white : kChipText);
    g.setFont(juce::FontOptions(13.0f, isAccent ? juce::Font::bold : juce::Font::plain));
    g.drawText(label, getLocalBounds(), juce::Justification::centred);
  }

  void DragChip::mouseDrag(const juce::MouseEvent& e)
  {
    if (dragStarted || e.getDistanceFromDragStart() < 6)
      return;
    dragStarted = true;

    auto file = fileProvider();
    if (file.existsAsFile())
      juce::DragAndDropContainer::performExternalDragDropOfFiles(
        { file.getFullPathName() }, /*canMoveFiles*/ false, this);
  }

  SongStarterAudioProcessorEditor::SongStarterAudioProcessorEditor(SongStarterAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
  {
    auto styleLabel = [this](juce::Label& l, const juce::String& text)
    {
      l.setText(text, juce::dontSendNotification);
      l.setColour(juce::Label::textColourId, kLabelText);
      l.setFont(juce::Font(juce::FontOptions(13.0f)));
      addAndMakeVisible(l);
    };
    styleLabel(keyLabel, "Key");
    styleLabel(modeLabel, "Mode");
    styleLabel(seedLabel, "Seed");
    styleLabel(dragLabel, "Drag into FL Studio");

    hintLabel.setText("Drop \"All parts\" onto the Channel Rack to make channels + pattern,\n"
                      "or a single part onto an existing channel (e.g. Vital).\n"
                      "Drum chips are written at C5 — ready for one-shot sampler channels.",
                      juce::dontSendNotification);
    hintLabel.setColour(juce::Label::textColourId, kHintText);
    hintLabel.setFont(juce::Font(juce::FontOptions(12.0f)));
    addAndMakeVisible(hintLabel);

    auto styleBox = [this](juce::ComboBox& box)
    {
      box.setColour(juce::ComboBox::backgroundColourId, kChipBg);
      box.setColour(juce::ComboBox::textColourId, kChipText);
      box.setColour(juce::ComboBox::outlineColourId, kOutline);
      box.setColour(juce::ComboBox::arrowColourId, kSubtle);
      addAndMakeVisible(box);
    };
    for (int i = 0; i < 12; ++i)
      keyBox.addItem(kKeys[i].name, i + 1);
    modeBox.addItem("4-bar loop", 1);
    modeBox.addItem("Full song (65 bars)", 2);
    styleBox(keyBox);
    styleBox(modeBox);

    seedSlider.setSliderStyle(juce::Slider::IncDecButtons);
    seedSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 88, 26);
    seedSlider.setColour(juce::Slider::textBoxTextColourId, kChipText);
    seedSlider.setColour(juce::Slider::textBoxBackgroundColourId, kChipBg);
    seedSlider.setColour(juce::Slider::textBoxOutlineColourId, kOutline);
    addAndMakeVisible(seedSlider);

    diceButton.setColour(juce::TextButton::buttonColourId, kChipBg);
    diceButton.setColour(juce::TextButton::textColourOffId, kChipText);
    diceButton.onClick = [this]
    {
      if (auto* param = processor.apvts.getParameter("seed"))
      {
        float norm = param->convertTo0to1((float)juce::Random::getSystemRandom().nextInt(1000000));
        param->beginChangeGesture();
        param->setValueNotifyingHost(norm);
        param->endChangeGesture();
      }
    };
    addAndMakeVisible(diceButton);

    using Apvts = juce::AudioProcessorValueTreeState;
    keyAttachment = std::make_unique<Apvts::ComboBoxAttachment>(processor.apvts, "key", keyBox);
    modeAttachment = std::make_unique<Apvts::ComboBoxAttachment>(processor.apvts, "mode", modeBox);
    seedAttachment = std::make_unique<Apvts::SliderAttachment>(processor.apvts, "seed", seedSlider);

    modeBox.onChange = [this] { rebuildChips(); }; // loop/full have different drum pieces
    rebuildChips();
  }

  void SongStarterAudioProcessorEditor::rebuildChips()
  {
    chips.clear();
    chips.add(new DragChip("All parts", [this] { return processor.writeChipFile(0); }, true));
    auto names = SongBuilder::stemNames(processor.currentOptions());
    for (int i = 0; i < (int)names.size(); ++i)
      chips.add(new DragChip(chipLabel(names[(size_t)i]),
                             [this, i] { return processor.writeChipFile(i + 1); }));
    for (auto* chip : chips)
      addAndMakeVisible(chip);

    int rows = (chips.size() - 1 + kChipColumns - 1) / kChipColumns;
    int height = 346 + rows * 38;
    if (getWidth() == 520 && getHeight() == height) resized();
    else setSize(520, height);
  }

  void SongStarterAudioProcessorEditor::paint(juce::Graphics& g)
  {
    g.fillAll(kBackground);
    g.setColour(kTitleText);
    g.setFont(juce::FontOptions(28.0f, juce::Font::bold));
    g.drawText("SongStarter", 24, 16, getWidth() - 48, 32, juce::Justification::left);
    g.setColour(kSubtle);
    g.setFont(juce::FontOptions(13.5f));
    g.drawText("Disco Night generator — tempo follows the host",
               24, 50, getWidth() - 48, 18, juce::Justification::left);
  }

  void SongStarterAudioProcessorEditor::resized()
  {
    auto area = getLocalBounds().reduced(24);
    area.removeFromTop(62); // title + subtitle drawn in paint()

    const int columnGap = 16;
    const int columnWidth = (area.getWidth() - columnGap) / 2;

    auto row = area.removeFromTop(18);
    keyLabel.setBounds(row.removeFromLeft(columnWidth));
    row.removeFromLeft(columnGap);
    modeLabel.setBounds(row);
    row = area.removeFromTop(30);
    keyBox.setBounds(row.removeFromLeft(columnWidth));
    row.removeFromLeft(columnGap);
    modeBox.setBounds(row);

    area.removeFromTop(10);
    seedLabel.setBounds(area.removeFromTop(18));
    row = area.removeFromTop(30);
    seedSlider.setBounds(row.removeFromLeft(columnWidth));
    row.removeFromLeft(8);
    diceButton.setBounds(row.removeFromLeft(36));

    area.removeFromTop(14);
    dragLabel.setBounds(area.removeFromTop(18));
    area.removeFromTop(4);
    if (chips.isEmpty())
      return;
    chips[0]->setBounds(area.removeFromTop(34));

    const int chipGap = 8;
    const int chipWidth = (area.getWidth() - (kChipColumns - 1) * chipGap) / kChipColumns;
    for (int i = 1; i < chips.size();)
    {
      area.removeFromTop(chipGap);
      auto chipRow = area.removeFromTop(30);
      for (int c = 0; c < kChipColumns && i < chips.size(); ++c, ++i)
      {
        chips[i]->setBounds(chipRow.removeFromLeft(chipWidth));
        chipRow.removeFromLeft(chipGap);
      }
    }

    area.removeFromTop(12);
    hintLabel.setBounds(area.removeFromTop(48));
  }
}
