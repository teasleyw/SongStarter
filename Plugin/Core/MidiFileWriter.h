#pragma once
#include <string>
#include "MidiModel.h"

namespace songstarter
{
  // Writes Standard MIDI Files (format 1) with no external dependencies.
  // Byte-for-byte identical output to the C# SongStarter.Core writer.
  namespace MidiFileWriter
  {
    // Write the whole song as one multi-track file.
    void writeSong(const MidiSong& song, const std::string& path);

    // Write a single track as its own file (tempo track included so DAWs import the BPM).
    void writeStem(const MidiSong& song, const MidiTrack& track, const std::string& path);
  }
}
