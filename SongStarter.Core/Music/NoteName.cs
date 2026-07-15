using System;

namespace SongStarter.Music
{
  /// <summary>Converts note names like "A3", "G#2", "Bb4" to MIDI numbers (C4 = 60).</summary>
  public static class NoteName
  {
    public static int N(string name)
    {
      if (string.IsNullOrEmpty(name)) throw new ArgumentException("empty note name");
      int i = 0;
      int semitone;
      switch (char.ToUpperInvariant(name[i++]))
      {
        case 'C': semitone = 0; break;
        case 'D': semitone = 2; break;
        case 'E': semitone = 4; break;
        case 'F': semitone = 5; break;
        case 'G': semitone = 7; break;
        case 'A': semitone = 9; break;
        case 'B': semitone = 11; break;
        default: throw new ArgumentException("bad note letter in '" + name + "'");
      }
      if (i < name.Length && name[i] == '#') { semitone++; i++; }
      else if (i < name.Length && name[i] == 'b') { semitone--; i++; }
      int octave = int.Parse(name.Substring(i));
      return (octave + 1) * 12 + semitone;
    }
  }
}
