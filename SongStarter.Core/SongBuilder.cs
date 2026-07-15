using System.Collections.Generic;
using System.IO;
using SongStarter.Midi;

namespace SongStarter
{
  /// <summary>Generates the song and writes MIDI files. Shared by the CLI, the UI,
  /// and eventually the FL Studio plugin wrapper.</summary>
  public static class SongBuilder
  {
    /// <summary>All 12 minor keys, paired with the semitone shift from A minor that
    /// keeps every part closest to its intended register.</summary>
    public static readonly KeyChoice[] Keys =
    {
      new KeyChoice("A minor", 0),
      new KeyChoice("Bb minor", 1),
      new KeyChoice("B minor", 2),
      new KeyChoice("C minor", 3),
      new KeyChoice("C# minor", 4),
      new KeyChoice("D minor", 5),
      new KeyChoice("Eb minor", 6),
      new KeyChoice("E minor", 7),
      new KeyChoice("F minor", -4),
      new KeyChoice("F# minor", -3),
      new KeyChoice("G minor", -2),
      new KeyChoice("G# minor", -1),
    };

    public class KeyChoice
    {
      public readonly string Name;
      public readonly int Transpose;
      public KeyChoice(string name, int transpose) { Name = name; Transpose = transpose; }
      public override string ToString() { return Name; }
    }

    /// <summary>Generate and write the song. Returns the paths of every file written.</summary>
    public static List<string> Build(SongOptions options, string outputDir, bool writeStems, bool writeCombined)
    {
      MidiSong song = DiscoNightGenerator.Generate(options);
      Directory.CreateDirectory(outputDir);
      var files = new List<string>();

      if (writeCombined)
      {
        string path = Path.Combine(outputDir, "DiscoNight_Full.mid");
        MidiFileWriter.WriteSong(song, path);
        files.Add(path);
      }

      if (writeStems)
      {
        foreach (MidiTrack track in song.Tracks)
        {
          string path = Path.Combine(outputDir, track.Name + ".mid");
          MidiFileWriter.WriteStem(song, track, path);
          files.Add(path);
        }
      }

      return files;
    }
  }
}
