using System;
using System.Collections.Generic;

namespace SongStarter.Midi
{
  /// <summary>A single note: absolute start tick, duration in ticks, MIDI pitch, velocity.</summary>
  public class MidiNote
  {
    public int Start;
    public int Duration;
    public int Pitch;
    public int Velocity;
  }

  /// <summary>One instrument track. Channel 9 is GM drums. Program -1 = no program change.</summary>
  public class MidiTrack
  {
    public string Name;
    public int Channel;
    public int Program = -1;
    public List<MidiNote> Notes = new List<MidiNote>();

    public void Add(int startTick, int durationTicks, int pitch, int velocity)
    {
      if (durationTicks <= 0) durationTicks = 1;
      if (velocity < 1) velocity = 1;
      if (velocity > 127) velocity = 127;
      if (pitch < 0 || pitch > 127) throw new ArgumentOutOfRangeException("pitch", pitch, "MIDI pitch out of range");
      Notes.Add(new MidiNote { Start = startTick, Duration = durationTicks, Pitch = pitch, Velocity = velocity });
    }
  }

  /// <summary>A song: tempo, resolution, and a set of tracks.</summary>
  public class MidiSong
  {
    public double Bpm = 120.0;
    public int TicksPerQuarter = 480;
    /// <summary>If > 0, every track's end-of-track is placed at least here, so DAWs
    /// import the pattern at its intended length (e.g. exactly 4 bars for a loop).</summary>
    public int LengthTicks = 0;
    public List<MidiTrack> Tracks = new List<MidiTrack>();

    public MidiTrack AddTrack(string name, int channel, int program)
    {
      var t = new MidiTrack { Name = name, Channel = channel, Program = program };
      Tracks.Add(t);
      return t;
    }
  }
}
