#pragma once
#include <stdexcept>
#include <string>
#include <vector>

namespace songstarter
{
  // A single note: absolute start tick, duration in ticks, MIDI pitch, velocity.
  struct MidiNote
  {
    int start = 0;
    int duration = 0;
    int pitch = 0;
    int velocity = 0;
  };

  // One instrument track. Channel 9 is GM drums. Program -1 = no program change.
  struct MidiTrack
  {
    std::string name;
    int channel = 0;
    int program = -1;
    std::vector<MidiNote> notes;

    void add(int startTick, int durationTicks, int pitch, int velocity)
    {
      if (durationTicks <= 0) durationTicks = 1;
      if (velocity < 1) velocity = 1;
      if (velocity > 127) velocity = 127;
      if (pitch < 0 || pitch > 127) throw std::out_of_range("MIDI pitch out of range");
      notes.push_back({ startTick, durationTicks, pitch, velocity });
    }
  };

  // A song: tempo, resolution, and a set of tracks.
  struct MidiSong
  {
    double bpm = 120.0;
    int ticksPerQuarter = 480;
    // If > 0, every track's end-of-track is placed at least here, so DAWs
    // import the pattern at its intended length (e.g. exactly 4 bars for a loop).
    int lengthTicks = 0;
    std::vector<MidiTrack> tracks;

    MidiSong() { tracks.reserve(8); }

    MidiTrack& addTrack(const std::string& name, int channel, int program)
    {
      tracks.push_back(MidiTrack{ name, channel, program, {} });
      return tracks.back();
    }
  };
}
