#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

#include "SongOptions.h"

namespace songstarter
{
  // SongStarter as a VST3 instrument for FL Studio:
  //  - generates the disco loop / full song from key + seed + mode parameters
  //  - plays it as live MIDI synced to the host transport (route the plugin's
  //    MIDI output to Vital or any other channel in FL)
  //  - the editor's chips drag the same MIDI out as .mid files
  class SongStarterAudioProcessor : public juce::AudioProcessor,
                                    private juce::AudioProcessorValueTreeState::Listener,
                                    private juce::AsyncUpdater
  {
  public:
    SongStarterAudioProcessor();
    ~SongStarterAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SongStarter"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Current options assembled from the parameters (bpm = last known host tempo).
    SongOptions currentOptions() const;

    // Writes the .mid for one drag chip to the temp dir and returns it.
    // chip 0 = combined file, 1..N = the stems in SongBuilder::stemNames order
    // (drums split into one file per piece).
    juce::File writeChipFile(int chip);

    juce::AudioProcessorValueTreeState apvts;

  private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void handleAsyncUpdate() override { rebuildPlaybackEvents(); }
    void rebuildPlaybackEvents();

    struct Ev
    {
      int tick;
      bool on;
      int channel;   // 0-based MIDI channel
      int pitch;
      int velocity;
    };

    void emitRange(juce::MidiBuffer& midi, double t0, double t1, double offsetTicks,
                   double ticksPerSample, int numSamples);
    void flushActiveNotes(juce::MidiBuffer& midi);

    juce::CriticalSection lock;
    std::vector<Ev> events;        // sorted by tick, note-offs before note-ons
    int songLengthTicks = 0;
    bool loopWrap = true;
    bool flushRequested = false;

    juce::Array<int> activeNotes;  // (channel << 8) | pitch
    double sampleRate = 44100.0;
    double expectedTick = -1.0;
    bool wasPlaying = false;
    std::atomic<double> lastKnownBpm { 118.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SongStarterAudioProcessor)
  };
}
