#include "SongBuilder.h"

#include <filesystem>
#include <set>
#include <utility>
#include "DiscoNightGenerator.h"
#include "MidiFileWriter.h"

namespace songstarter
{
  namespace
  {
    // One draggable drum piece: the GM pitches it owns, and the pitch each is
    // written at in its stem. Pieces are written at C5 (MIDI 60) — FL Studio's
    // default sampler root — so a stem dropped on a one-shot sampler channel
    // plays the sample untransposed. Mirrors the C# SongBuilder.DrumPieces.
    struct DrumPiece
    {
      const char* name;
      std::vector<std::pair<int, int>> pitchMap; // GM pitch -> written pitch
    };

    const std::vector<DrumPiece>& drumPieces()
    {
      static const std::vector<DrumPiece> pieces =
      {
        { "Kick", { { 36, 60 } } },
        { "Snare", { { 38, 60 } } },
        { "Clap", { { 39, 60 } } },
        { "Closed Hat", { { 42, 60 } } },
        { "Open Hat", { { 46, 60 } } },
        // one tom stem: high/mid/low contour kept around C5 for a single repitched sample
        { "Toms", { { 45, 58 }, { 47, 60 }, { 50, 63 } } },
        { "Crash", { { 49, 60 } } },
        { "Tambourine", { { 54, 60 } } },
      };
      return pieces;
    }

    // Split the GM drum track into one stem per piece so each file drops onto
    // its own sampler channel in FL. Pitches no piece claims land in an
    // "Other" stem unchanged, so new drum sounds are never silently dropped.
    std::vector<MidiTrack> splitDrums(const MidiTrack& drums)
    {
      std::vector<MidiTrack> stems;
      std::set<int> claimed;

      for (const DrumPiece& piece : drumPieces())
      {
        MidiTrack stem;
        stem.name = drums.name + " - " + piece.name;
        stem.channel = drums.channel;
        for (const MidiNote& n : drums.notes)
          for (const auto& entry : piece.pitchMap)
            if (entry.first == n.pitch)
              stem.add(n.start, n.duration, entry.second, n.velocity);
        for (const auto& entry : piece.pitchMap) claimed.insert(entry.first);
        if (!stem.notes.empty()) stems.push_back(std::move(stem));
      }

      MidiTrack other;
      other.name = drums.name + " - Other";
      other.channel = drums.channel;
      for (const MidiNote& n : drums.notes)
        if (claimed.find(n.pitch) == claimed.end())
          other.add(n.start, n.duration, n.pitch, n.velocity);
      if (!other.notes.empty()) stems.push_back(std::move(other));

      return stems;
    }

    // The song's tracks as stem tracks: drums split per piece, others as-is.
    std::vector<MidiTrack> expandStems(const MidiSong& song)
    {
      std::vector<MidiTrack> stems;
      for (const MidiTrack& track : song.tracks)
      {
        if (track.channel == 9)
          for (MidiTrack& stem : splitDrums(track)) stems.push_back(std::move(stem));
        else
          stems.push_back(track);
      }
      return stems;
    }
  }

  namespace SongBuilder
  {
    std::vector<std::string> build(const SongOptions& options, const std::string& outputDir,
                                   bool writeStems, bool writeCombined)
    {
      MidiSong song = DiscoNightGenerator::generate(options);
      std::filesystem::create_directories(outputDir);
      std::vector<std::string> files;
      std::string suffix = options.loopMode ? " Loop" : "";

      if (writeCombined)
      {
        std::string path = (std::filesystem::path(outputDir) /
          (options.loopMode ? "DiscoLoop_4bar.mid" : "DiscoNight_Full.mid")).string();
        MidiFileWriter::writeSong(song, path);
        files.push_back(path);
      }

      if (writeStems)
      {
        for (const MidiTrack& stem : expandStems(song))
        {
          std::string path = (std::filesystem::path(outputDir) / (stem.name + suffix + ".mid")).string();
          MidiFileWriter::writeStem(song, stem, path);
          files.push_back(path);
        }
      }

      return files;
    }

    std::vector<std::string> stemNames(const SongOptions& options)
    {
      MidiSong song = DiscoNightGenerator::generate(options);
      std::vector<std::string> names;
      for (const MidiTrack& stem : expandStems(song))
        names.push_back(stem.name);
      return names;
    }
  }
}
