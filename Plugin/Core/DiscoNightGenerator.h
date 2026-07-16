#pragma once
#include "MidiModel.h"
#include "SongOptions.h"

namespace songstarter
{
  // Generates "Disco Night" — 118 BPM, A minor, circle-of-fifths progression:
  // Am7 | Dm7 | G7 | Cmaj7 | Fmaj7 | Bm7b5 | E7 | Am7
  // Full song: 65-bar arrangement. Loop: seamless 4 bars at chorus energy.
  // Note-for-note identical to the C# DiscoNightGenerator for the same options.
  namespace DiscoNightGenerator
  {
    MidiSong generate(const SongOptions& options);
    MidiSong generateFullSong(const SongOptions& options);
    MidiSong generateLoop(const SongOptions& options);
  }
}
