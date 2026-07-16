#pragma once

namespace songstarter
{
  // User-facing knobs for song generation.
  struct SongOptions
  {
    int seed = 42;
    double bpm = 118;
    // Semitones to shift every non-drum track. 0 = A minor.
    int transpose = 0;
    // True = 4-bar seamless loop, false = full 65-bar arrangement.
    bool loopMode = true;
  };

  // All 12 minor keys, paired with the semitone shift from A minor that
  // keeps every part closest to its intended register.
  struct KeyChoice
  {
    const char* name;
    int transpose;
  };

  inline constexpr KeyChoice kKeys[12] =
  {
    { "A minor", 0 },
    { "Bb minor", 1 },
    { "B minor", 2 },
    { "C minor", 3 },
    { "C# minor", 4 },
    { "D minor", 5 },
    { "Eb minor", 6 },
    { "E minor", 7 },
    { "F minor", -4 },
    { "F# minor", -3 },
    { "G minor", -2 },
    { "G# minor", -1 },
  };
}
