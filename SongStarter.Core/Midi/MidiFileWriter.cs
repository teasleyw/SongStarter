using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;

namespace SongStarter.Midi
{
  /// <summary>Writes Standard MIDI Files (format 1) with no external dependencies.</summary>
  public static class MidiFileWriter
  {
    /// <summary>Write the whole song as one multi-track file.</summary>
    public static void WriteSong(MidiSong song, string path)
    {
      Write(song, song.Tracks, path);
    }

    /// <summary>Write a single track as its own file (tempo track included so DAWs import the BPM).</summary>
    public static void WriteStem(MidiSong song, MidiTrack track, string path)
    {
      Write(song, new List<MidiTrack> { track }, path);
    }

    static void Write(MidiSong song, IList<MidiTrack> tracks, string path)
    {
      using (var fs = new FileStream(path, FileMode.Create, FileAccess.Write))
      {
        // Header chunk: format 1, tempo track + instrument tracks.
        WriteAscii(fs, "MThd");
        WriteUInt32(fs, 6);
        WriteUInt16(fs, 1);
        WriteUInt16(fs, (ushort)(tracks.Count + 1));
        WriteUInt16(fs, (ushort)song.TicksPerQuarter);

        WriteChunk(fs, BuildTempoTrack(song));
        foreach (var t in tracks)
          WriteChunk(fs, BuildInstrumentTrack(t, song.LengthTicks));
      }
    }

    static List<byte> BuildTempoTrack(MidiSong song)
    {
      var b = new List<byte>();
      // 4/4 time signature
      WriteVarLen(b, 0);
      b.AddRange(new byte[] { 0xFF, 0x58, 0x04, 0x04, 0x02, 0x18, 0x08 });
      // Tempo (microseconds per quarter note)
      int usPerQuarter = (int)Math.Round(60000000.0 / song.Bpm);
      WriteVarLen(b, 0);
      b.AddRange(new byte[]
      {
        0xFF, 0x51, 0x03,
        (byte)((usPerQuarter >> 16) & 0xFF),
        (byte)((usPerQuarter >> 8) & 0xFF),
        (byte)(usPerQuarter & 0xFF)
      });
      WriteEndOfTrack(b, song.LengthTicks);
      return b;
    }

    struct MidiEvent
    {
      public int Tick;
      public bool IsNoteOn;
      public int Pitch;
      public int Velocity;
    }

    static List<byte> BuildInstrumentTrack(MidiTrack track, int minLengthTicks)
    {
      var b = new List<byte>();

      // Track name
      byte[] name = Encoding.ASCII.GetBytes(track.Name ?? "");
      WriteVarLen(b, 0);
      b.Add(0xFF);
      b.Add(0x03);
      WriteVarLen(b, name.Length);
      b.AddRange(name);

      if (track.Program >= 0)
      {
        WriteVarLen(b, 0);
        b.Add((byte)(0xC0 | (track.Channel & 0x0F)));
        b.Add((byte)track.Program);
      }

      var events = new List<MidiEvent>();
      foreach (var n in track.Notes)
      {
        events.Add(new MidiEvent { Tick = n.Start, IsNoteOn = true, Pitch = n.Pitch, Velocity = n.Velocity });
        events.Add(new MidiEvent { Tick = n.Start + n.Duration, IsNoteOn = false, Pitch = n.Pitch, Velocity = 64 });
      }
      // Note-offs sort before note-ons at the same tick so repeated pitches never stick.
      var ordered = events.OrderBy(e => e.Tick).ThenBy(e => e.IsNoteOn ? 1 : 0).ToList();

      int lastTick = 0;
      foreach (var e in ordered)
      {
        WriteVarLen(b, e.Tick - lastTick);
        lastTick = e.Tick;
        b.Add((byte)((e.IsNoteOn ? 0x90 : 0x80) | (track.Channel & 0x0F)));
        b.Add((byte)e.Pitch);
        b.Add((byte)e.Velocity);
      }

      WriteEndOfTrack(b, Math.Max(0, minLengthTicks - lastTick));
      return b;
    }

    static void WriteEndOfTrack(List<byte> b, int deltaTicks)
    {
      WriteVarLen(b, deltaTicks);
      b.AddRange(new byte[] { 0xFF, 0x2F, 0x00 });
    }

    static void WriteChunk(Stream s, List<byte> body)
    {
      WriteAscii(s, "MTrk");
      WriteUInt32(s, (uint)body.Count);
      byte[] arr = body.ToArray();
      s.Write(arr, 0, arr.Length);
    }

    static void WriteVarLen(List<byte> b, int value)
    {
      if (value < 0) throw new ArgumentOutOfRangeException("value", value, "negative delta time — events out of order");
      uint v = (uint)value;
      uint buffer = v & 0x7F;
      while ((v >>= 7) > 0)
      {
        buffer <<= 8;
        buffer |= (v & 0x7F) | 0x80;
      }
      while (true)
      {
        b.Add((byte)(buffer & 0xFF));
        if ((buffer & 0x80) != 0) buffer >>= 8;
        else break;
      }
    }

    static void WriteAscii(Stream s, string text)
    {
      byte[] bytes = Encoding.ASCII.GetBytes(text);
      s.Write(bytes, 0, bytes.Length);
    }

    static void WriteUInt32(Stream s, uint v)
    {
      s.WriteByte((byte)((v >> 24) & 0xFF));
      s.WriteByte((byte)((v >> 16) & 0xFF));
      s.WriteByte((byte)((v >> 8) & 0xFF));
      s.WriteByte((byte)(v & 0xFF));
    }

    static void WriteUInt16(Stream s, ushort v)
    {
      s.WriteByte((byte)((v >> 8) & 0xFF));
      s.WriteByte((byte)(v & 0xFF));
    }
  }
}
