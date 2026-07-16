#include "PluginProcessor.h"

#include <algorithm>
#include <cmath>

#include "DiscoNightGenerator.h"
#include "PluginEditor.h"
#include "SongBuilder.h"

namespace songstarter
{
  namespace
  {
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
      juce::StringArray keyNames;
      for (const auto& k : kKeys) keyNames.add(k.name);

      std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
      params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "key", 1 }, "Key", keyNames, 0));
      params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "mode", 1 }, "Mode",
        juce::StringArray { "4-bar loop", "Full song" }, 0));
      params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID { "seed", 1 }, "Seed", 0, 999999, 42));
      return { params.begin(), params.end() };
    }
  }

  SongStarterAudioProcessor::SongStarterAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createLayout())
  {
    apvts.addParameterListener("key", this);
    apvts.addParameterListener("mode", this);
    apvts.addParameterListener("seed", this);
    rebuildPlaybackEvents();
  }

  SongStarterAudioProcessor::~SongStarterAudioProcessor()
  {
    apvts.removeParameterListener("key", this);
    apvts.removeParameterListener("mode", this);
    apvts.removeParameterListener("seed", this);
    cancelPendingUpdate();
  }

  void SongStarterAudioProcessor::prepareToPlay(double newSampleRate, int)
  {
    sampleRate = newSampleRate;
    expectedTick = -1.0;
  }

  bool SongStarterAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
  {
    auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
  }

  void SongStarterAudioProcessor::parameterChanged(const juce::String&, float)
  {
    triggerAsyncUpdate(); // rebuild on the message thread, never the audio thread
  }

  SongOptions SongStarterAudioProcessor::currentOptions() const
  {
    SongOptions o;
    int keyIndex = (int)apvts.getRawParameterValue("key")->load();
    o.transpose = kKeys[juce::jlimit(0, 11, keyIndex)].transpose;
    o.loopMode = (int)apvts.getRawParameterValue("mode")->load() == 0;
    o.seed = (int)apvts.getRawParameterValue("seed")->load();
    o.bpm = lastKnownBpm.load();
    return o;
  }

  void SongStarterAudioProcessor::rebuildPlaybackEvents()
  {
    auto options = currentOptions();
    MidiSong song = DiscoNightGenerator::generate(options);

    std::vector<Ev> built;
    for (const auto& track : song.tracks)
      for (const auto& n : track.notes)
      {
        built.push_back({ n.start, true, track.channel, n.pitch, n.velocity });
        built.push_back({ n.start + n.duration, false, track.channel, n.pitch, 64 });
      }
    std::stable_sort(built.begin(), built.end(), [](const Ev& a, const Ev& b)
    {
      if (a.tick != b.tick) return a.tick < b.tick;
      return (a.on ? 1 : 0) < (b.on ? 1 : 0);
    });

    const juce::ScopedLock sl(lock);
    events.swap(built);
    songLengthTicks = song.lengthTicks;
    loopWrap = options.loopMode;
    flushRequested = true; // audio thread releases held notes before the new material
  }

  void SongStarterAudioProcessor::flushActiveNotes(juce::MidiBuffer& midi)
  {
    for (int enc : activeNotes)
      midi.addEvent(juce::MidiMessage::noteOff((enc >> 8) + 1, enc & 0xFF), 0);
    activeNotes.clearQuick();
  }

  void SongStarterAudioProcessor::emitRange(juce::MidiBuffer& midi, double t0, double t1,
                                            double offsetTicks, double ticksPerSample, int numSamples)
  {
    auto it = std::lower_bound(events.begin(), events.end(), t0,
      [](const Ev& e, double t) { return e.tick < t; });

    for (; it != events.end() && it->tick < t1; ++it)
    {
      int sampleOffset = (int)((offsetTicks + ((double)it->tick - t0)) / ticksPerSample);
      sampleOffset = juce::jlimit(0, juce::jmax(0, numSamples - 1), sampleOffset);
      int enc = (it->channel << 8) | it->pitch;
      if (it->on)
      {
        midi.addEvent(juce::MidiMessage::noteOn(it->channel + 1, it->pitch,
          (juce::uint8)it->velocity), sampleOffset);
        activeNotes.addIfNotAlreadyThere(enc);
      }
      else
      {
        midi.addEvent(juce::MidiMessage::noteOff(it->channel + 1, it->pitch), sampleOffset);
        activeNotes.removeFirstMatchingValue(enc);
      }
    }
  }

  void SongStarterAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
  {
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    midi.clear(); // we ignore incoming MIDI; the song is the source

    double bpm = lastKnownBpm.load();
    bool playing = false;
    double ppq = 0.0;
    if (auto* playHead = getPlayHead())
    {
      if (auto pos = playHead->getPosition())
      {
        if (auto b = pos->getBpm()) { bpm = *b; lastKnownBpm.store(*b); }
        playing = pos->getIsPlaying();
        if (auto p = pos->getPpqPosition()) ppq = *p;
        else playing = false;
      }
    }

    const juce::ScopedLock sl(lock);

    if (flushRequested || (!playing && wasPlaying))
    {
      flushActiveNotes(midi);
      flushRequested = false;
      expectedTick = -1.0;
    }
    wasPlaying = playing;

    if (!playing || events.empty() || bpm <= 0.0 || sampleRate <= 0.0)
      return;

    const int numSamples = buffer.getNumSamples();
    const double ticksPerSample = (bpm * 480.0) / (60.0 * sampleRate);
    const double tickStart = ppq * 480.0;
    const double tickEnd = tickStart + numSamples * ticksPerSample;

    // Transport jump (relocate, playlist loop): release held notes first
    if (expectedTick >= 0.0 && std::abs(tickStart - expectedTick) > 120.0)
      flushActiveNotes(midi);
    expectedTick = tickEnd;

    if (loopWrap && songLengthTicks > 0)
    {
      const double total = (double)songLengthTicks;
      double cursor = std::fmod(tickStart, total);
      if (cursor < 0.0) cursor += total;
      double remaining = tickEnd - tickStart;
      double emitted = 0.0;
      while (remaining > 1e-9)
      {
        double segLen = juce::jmin(remaining, total - cursor);
        emitRange(midi, cursor, cursor + segLen, emitted, ticksPerSample, numSamples);
        emitted += segLen;
        remaining -= segLen;
        cursor += segLen;
        if (cursor >= total - 1e-9) cursor = 0.0;
      }
    }
    else
    {
      emitRange(midi, tickStart, tickEnd, 0.0, ticksPerSample, numSamples);
    }
  }

  juce::File SongStarterAudioProcessor::writeChipFile(int chip)
  {
    auto options = currentOptions();
    auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("SongStarter");
    dir.createDirectory();

    auto files = SongBuilder::build(options, dir.getFullPathName().toStdString(),
                                    /*writeStems*/ chip > 0, /*writeCombined*/ chip == 0);
    int index = chip == 0 ? 0 : chip - 1;
    if (index < 0 || index >= (int)files.size()) return {};
    return juce::File(juce::String(files[(size_t)index]));
  }

  void SongStarterAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
  {
    if (auto xml = apvts.copyState().createXml())
      copyXmlToBinary(*xml, destData);
  }

  void SongStarterAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
  {
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
      apvts.replaceState(juce::ValueTree::fromXml(*xml));
    triggerAsyncUpdate();
  }

  juce::AudioProcessorEditor* SongStarterAudioProcessor::createEditor()
  {
    return new SongStarterAudioProcessorEditor(*this);
  }
}

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
  return new songstarter::SongStarterAudioProcessor();
}
