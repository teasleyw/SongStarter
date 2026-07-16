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
      string suffix = options.LoopMode ? " Loop" : "";

      if (writeCombined)
      {
        string path = Path.Combine(outputDir, options.LoopMode ? "DiscoLoop_4bar.mid" : "DiscoNight_Full.mid");
        MidiFileWriter.WriteSong(song, path);
        files.Add(path);
      }

      if (writeStems)
      {
        foreach (MidiTrack track in song.Tracks)
        {
          var stems = track.Channel == 9 ? SplitDrums(track) : new List<MidiTrack> { track };
          foreach (MidiTrack stem in stems)
          {
            string path = Path.Combine(outputDir, stem.Name + suffix + ".mid");
            MidiFileWriter.WriteStem(song, stem, path);
            files.Add(path);
          }
        }
      }

      return files;
    }

    /// <summary>One draggable drum piece: the GM pitches it owns, and the pitch each
    /// is written at in its stem. Pieces are written at C5 (MIDI 60) — FL Studio's
    /// default sampler root — so a stem dropped onto a one-shot sampler channel
    /// plays the sample untransposed.</summary>
    class DrumPiece
    {
      public readonly string Name;
      public readonly Dictionary<int, int> PitchMap = new Dictionary<int, int>();

      public DrumPiece(string name, params int[] gmPitches)
      {
        Name = name;
        foreach (int p in gmPitches) PitchMap[p] = 60;
      }

      public DrumPiece(string name, int[] gmPitches, int[] writtenPitches)
      {
        Name = name;
        for (int i = 0; i < gmPitches.Length; i++) PitchMap[gmPitches[i]] = writtenPitches[i];
      }
    }

    static readonly DrumPiece[] DrumPieces =
    {
      new DrumPiece("Kick", 36),
      new DrumPiece("Snare", 38),
      new DrumPiece("Clap", 39),
      new DrumPiece("Closed Hat", 42),
      new DrumPiece("Open Hat", 46),
      // one tom stem: high/mid/low contour kept around C5, for a single repitched sample
      new DrumPiece("Toms", new[] { 45, 47, 50 }, new[] { 58, 60, 63 }),
      new DrumPiece("Crash", 49),
      new DrumPiece("Tambourine", 54),
    };

    /// <summary>Split the GM drum track into one stem per piece so each file drops
    /// onto its own sampler channel in FL. Pitches no piece claims land in an
    /// "Other" stem unchanged, so new drum sounds are never silently dropped.</summary>
    static List<MidiTrack> SplitDrums(MidiTrack drums)
    {
      var stems = new List<MidiTrack>();
      var claimed = new HashSet<int>();

      foreach (DrumPiece piece in DrumPieces)
      {
        var stem = new MidiTrack { Name = drums.Name + " - " + piece.Name, Channel = drums.Channel };
        foreach (MidiNote n in drums.Notes)
        {
          int written;
          if (piece.PitchMap.TryGetValue(n.Pitch, out written))
            stem.Add(n.Start, n.Duration, written, n.Velocity);
        }
        foreach (int p in piece.PitchMap.Keys) claimed.Add(p);
        if (stem.Notes.Count > 0) stems.Add(stem);
      }

      var other = new MidiTrack { Name = drums.Name + " - Other", Channel = drums.Channel };
      foreach (MidiNote n in drums.Notes)
        if (!claimed.Contains(n.Pitch))
          other.Add(n.Start, n.Duration, n.Pitch, n.Velocity);
      if (other.Notes.Count > 0) stems.Add(other);

      return stems;
    }
  }
}
