#pragma once
#include <string>
#include <vector>
#include "SongOptions.h"

namespace songstarter
{
  // Generates the song and writes MIDI files. Shared by the CLI and the plugin.
  namespace SongBuilder
  {
    // Generate and write the song. Returns the paths of every file written.
    // Same file naming as the C# app: DiscoLoop_4bar.mid / DiscoNight_Full.mid
    // plus per-track stems (the GM drum track is split into one stem per piece).
    std::vector<std::string> build(const SongOptions& options, const std::string& outputDir,
                                   bool writeStems, bool writeCombined);

    // The stem base names build() writes for these options, in the same order as
    // its returned stem files (e.g. "01 Drums - Kick", ..., "02 Bass", ...).
    std::vector<std::string> stemNames(const SongOptions& options);
  }
}
