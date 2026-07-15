namespace SongStarter
{
  /// <summary>User-facing knobs for song generation.</summary>
  public class SongOptions
  {
    public int Seed = 42;
    public double Bpm = 118;
    /// <summary>Semitones to shift every non-drum track. 0 = A minor.</summary>
    public int Transpose = 0;
  }
}
