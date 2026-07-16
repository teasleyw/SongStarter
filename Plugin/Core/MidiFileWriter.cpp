#include "MidiFileWriter.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace songstarter
{
  namespace
  {
    void writeVarLen(std::vector<uint8_t>& b, int value)
    {
      if (value < 0) throw std::out_of_range("negative delta time — events out of order");
      uint32_t v = (uint32_t)value;
      uint32_t buffer = v & 0x7F;
      while ((v >>= 7) > 0)
      {
        buffer <<= 8;
        buffer |= (v & 0x7F) | 0x80;
      }
      while (true)
      {
        b.push_back((uint8_t)(buffer & 0xFF));
        if ((buffer & 0x80) != 0) buffer >>= 8;
        else break;
      }
    }

    void writeEndOfTrack(std::vector<uint8_t>& b, int deltaTicks)
    {
      writeVarLen(b, deltaTicks);
      b.push_back(0xFF); b.push_back(0x2F); b.push_back(0x00);
    }

    std::vector<uint8_t> buildTempoTrack(const MidiSong& song)
    {
      std::vector<uint8_t> b;
      // 4/4 time signature
      writeVarLen(b, 0);
      const uint8_t timeSig[] = { 0xFF, 0x58, 0x04, 0x04, 0x02, 0x18, 0x08 };
      b.insert(b.end(), std::begin(timeSig), std::end(timeSig));
      // Tempo (microseconds per quarter note); nearbyint = round-half-to-even,
      // matching C# Math.Round
      int usPerQuarter = (int)std::nearbyint(60000000.0 / song.bpm);
      writeVarLen(b, 0);
      b.push_back(0xFF); b.push_back(0x51); b.push_back(0x03);
      b.push_back((uint8_t)((usPerQuarter >> 16) & 0xFF));
      b.push_back((uint8_t)((usPerQuarter >> 8) & 0xFF));
      b.push_back((uint8_t)(usPerQuarter & 0xFF));
      writeEndOfTrack(b, song.lengthTicks);
      return b;
    }

    struct MidiEvent
    {
      int tick;
      bool isNoteOn;
      int pitch;
      int velocity;
    };

    std::vector<uint8_t> buildInstrumentTrack(const MidiTrack& track, int minLengthTicks)
    {
      std::vector<uint8_t> b;

      // Track name
      writeVarLen(b, 0);
      b.push_back(0xFF);
      b.push_back(0x03);
      writeVarLen(b, (int)track.name.size());
      b.insert(b.end(), track.name.begin(), track.name.end());

      if (track.program >= 0)
      {
        writeVarLen(b, 0);
        b.push_back((uint8_t)(0xC0 | (track.channel & 0x0F)));
        b.push_back((uint8_t)track.program);
      }

      std::vector<MidiEvent> events;
      events.reserve(track.notes.size() * 2);
      for (const auto& n : track.notes)
      {
        events.push_back({ n.start, true, n.pitch, n.velocity });
        events.push_back({ n.start + n.duration, false, n.pitch, 64 });
      }
      // Note-offs sort before note-ons at the same tick so repeated pitches never stick.
      // stable_sort matches LINQ OrderBy/ThenBy stability.
      std::stable_sort(events.begin(), events.end(), [](const MidiEvent& a, const MidiEvent& e)
      {
        if (a.tick != e.tick) return a.tick < e.tick;
        return (a.isNoteOn ? 1 : 0) < (e.isNoteOn ? 1 : 0);
      });

      int lastTick = 0;
      for (const auto& e : events)
      {
        writeVarLen(b, e.tick - lastTick);
        lastTick = e.tick;
        b.push_back((uint8_t)((e.isNoteOn ? 0x90 : 0x80) | (track.channel & 0x0F)));
        b.push_back((uint8_t)e.pitch);
        b.push_back((uint8_t)e.velocity);
      }

      writeEndOfTrack(b, std::max(0, minLengthTicks - lastTick));
      return b;
    }

    void writeAscii(std::ofstream& s, const char* text)
    {
      s.write(text, (std::streamsize)std::char_traits<char>::length(text));
    }

    void writeUInt32(std::ofstream& s, uint32_t v)
    {
      uint8_t bytes[] = { (uint8_t)((v >> 24) & 0xFF), (uint8_t)((v >> 16) & 0xFF),
                          (uint8_t)((v >> 8) & 0xFF), (uint8_t)(v & 0xFF) };
      s.write((const char*)bytes, 4);
    }

    void writeUInt16(std::ofstream& s, uint16_t v)
    {
      uint8_t bytes[] = { (uint8_t)((v >> 8) & 0xFF), (uint8_t)(v & 0xFF) };
      s.write((const char*)bytes, 2);
    }

    void writeChunk(std::ofstream& s, const std::vector<uint8_t>& body)
    {
      writeAscii(s, "MTrk");
      writeUInt32(s, (uint32_t)body.size());
      s.write((const char*)body.data(), (std::streamsize)body.size());
    }

    void write(const MidiSong& song, const std::vector<const MidiTrack*>& tracks, const std::string& path)
    {
      std::ofstream fs(path, std::ios::binary | std::ios::trunc);
      if (!fs) throw std::runtime_error("cannot open for writing: " + path);

      // Header chunk: format 1, tempo track + instrument tracks.
      writeAscii(fs, "MThd");
      writeUInt32(fs, 6);
      writeUInt16(fs, 1);
      writeUInt16(fs, (uint16_t)(tracks.size() + 1));
      writeUInt16(fs, (uint16_t)song.ticksPerQuarter);

      writeChunk(fs, buildTempoTrack(song));
      for (const auto* t : tracks)
        writeChunk(fs, buildInstrumentTrack(*t, song.lengthTicks));
    }
  }

  namespace MidiFileWriter
  {
    void writeSong(const MidiSong& song, const std::string& path)
    {
      std::vector<const MidiTrack*> all;
      for (const auto& t : song.tracks) all.push_back(&t);
      write(song, all, path);
    }

    void writeStem(const MidiSong& song, const MidiTrack& track, const std::string& path)
    {
      write(song, { &track }, path);
    }
  }
}
