using System;
using System.Linq;
using SongStarter.Midi;
using static SongStarter.Music.NoteName;

namespace SongStarter
{
  /// <summary>
  /// Generates "Disco Night" — a 65-bar classic disco arrangement.
  /// 118 BPM, A minor, circle-of-fifths progression:
  /// Am7 | Dm7 | G7 | Cmaj7 | Fmaj7 | Bm7b5 | E7 | Am7
  ///
  /// Layout (bars): 0-7 intro, 8-23 verse groove, 24-39 chorus,
  /// 40-47 breakdown + build, 48-63 final chorus, 64 ending hit.
  /// </summary>
  public static class DiscoNightGenerator
  {
    const int Tpq = 480;          // ticks per quarter note
    const int Bar = Tpq * 4;
    const int S8 = Tpq / 2;       // eighth note
    const int S16 = Tpq / 4;      // sixteenth note

    const int Verse = 8;
    const int Chorus1 = 24;
    const int Breakdown = 40;
    const int Chorus2 = 48;
    const int Button = 64;        // final hit

    // GM drum map
    const int Kick = 36, Snare = 38, Clap = 39, ClosedHat = 42, OpenHat = 46,
              Crash = 49, Tambourine = 54, TomLow = 45, TomMid = 47, TomHigh = 50;

    class Chord
    {
      public readonly int Root;       // bass root, low octave
      public readonly int[] Voicing;  // keys/pad voicing
      public Chord(string root, params string[] tones)
      {
        Root = N(root);
        Voicing = tones.Select(t => N(t)).ToArray();
      }
    }

    static readonly Chord[] Progression =
    {
      new Chord("A1", "A3", "C4", "E4", "G4"),   // Am7
      new Chord("D2", "A3", "C4", "D4", "F4"),   // Dm7
      new Chord("G1", "G3", "B3", "D4", "F4"),   // G7
      new Chord("C2", "G3", "B3", "C4", "E4"),   // Cmaj7
      new Chord("F1", "A3", "C4", "E4", "F4"),   // Fmaj7
      new Chord("B1", "A3", "B3", "D4", "F4"),   // Bm7b5
      new Chord("E2", "G#3", "B3", "D4", "E4"),  // E7
      new Chord("A1", "A3", "C4", "E4", "G4"),   // Am7
    };

    static Chord ChordAt(int bar)
    {
      if (bar < Verse) return Progression[0];             // intro vamps on Am7
      if (bar >= Button) return Progression[0];
      return Progression[(bar - Verse) % 8];
    }

    const int LoopBars = 4;

    /// <summary>Loop harmony: Am7 | Dm7 | G7 | Cmaj7, wrapping back to Am7.</summary>
    static Chord LoopChord(int bar)
    {
      return Progression[bar % LoopBars];
    }

    static bool InChorus(int bar)
    {
      return (bar >= Chorus1 && bar < Breakdown) || (bar >= Chorus2 && bar < Button);
    }

    public static MidiSong Generate(int seed)
    {
      return Generate(new SongOptions { Seed = seed });
    }

    public static MidiSong Generate(SongOptions options)
    {
      return options.LoopMode ? GenerateLoop(options) : GenerateFullSong(options);
    }

    public static MidiSong GenerateFullSong(SongOptions options)
    {
      var rng = new Random(options.Seed);
      var song = new MidiSong { Bpm = options.Bpm, LengthTicks = (Button + 2) * Bar };
      BuildDrums(song.AddTrack("01 Drums", 9, -1), rng);
      BuildBass(song.AddTrack("02 Bass", 0, 39), rng);          // GM: Synth Bass 2
      BuildStabs(song.AddTrack("03 Chord Stabs", 1, 4), rng);   // GM: Electric Piano 1
      BuildPad(song.AddTrack("04 Pad", 2, 89), rng);            // GM: Warm Pad
      BuildStrings(song.AddTrack("05 Strings", 3, 48), rng);    // GM: String Ensemble
      BuildLead(song.AddTrack("06 Lead", 4, 81), rng);          // GM: Saw Lead
      ApplyTranspose(song, options.Transpose);
      return song;
    }

    /// <summary>A seamless 4-bar loop at full groove energy. Every part resolves
    /// back into bar 1: the bass walks chromatically to the root, the last stab
    /// anticipates Am7, and the strings run up into their downbeat note.</summary>
    public static MidiSong GenerateLoop(SongOptions options)
    {
      var rng = new Random(options.Seed);
      var song = new MidiSong { Bpm = options.Bpm, LengthTicks = LoopBars * Bar };
      BuildLoopDrums(song.AddTrack("01 Drums", 9, -1), rng);
      BuildLoopBass(song.AddTrack("02 Bass", 0, 39), rng);
      BuildLoopStabs(song.AddTrack("03 Chord Stabs", 1, 4), rng);
      BuildLoopPad(song.AddTrack("04 Pad", 2, 89), rng);
      BuildLoopStrings(song.AddTrack("05 Strings", 3, 48), rng);
      BuildLoopLead(song.AddTrack("06 Lead", 4, 81), rng);
      ApplyTranspose(song, options.Transpose);
      return song;
    }

    // Transpose everything except the drums (channel 9 is a fixed GM kit map)
    static void ApplyTranspose(MidiSong song, int semitones)
    {
      if (semitones == 0) return;
      foreach (var track in song.Tracks)
        if (track.Channel != 9)
          foreach (var note in track.Notes)
            note.Pitch += semitones;
    }

    /// <summary>Humanize: small random velocity wobble.</summary>
    static int V(Random rng, int vel)
    {
      return vel + rng.Next(-6, 7);
    }

    static void BuildDrums(MidiTrack d, Random rng)
    {
      for (int bar = 0; bar < Button; bar++)
      {
        int t0 = bar * Bar;
        bool chorus = InChorus(bar);
        bool kickDropped = bar >= Breakdown && bar < Breakdown + 4;
        bool fillBar = bar == 7 || bar == 23 || bar == 39 || bar == 63;

        if (bar == Verse || bar == Chorus1 || bar == Breakdown || bar == Chorus2)
          d.Add(t0, Tpq, Crash, 105);

        // Four-on-the-floor kick
        if (!kickDropped)
          for (int beat = 0; beat < 4; beat++)
            d.Add(t0 + beat * Tpq, S16, Kick, V(rng, 118));

        // Backbeat on 2 and 4: clap, with snare layered once the groove is going
        if (bar >= 2)
        {
          foreach (int beat in new[] { 1, 3 })
          {
            if (fillBar && beat == 3) continue; // fill toms take beat 4
            d.Add(t0 + beat * Tpq, S16, Clap, V(rng, kickDropped ? 80 : 96));
            if (bar >= 4 && !kickDropped)
              d.Add(t0 + beat * Tpq, S16, Snare, V(rng, 84));
          }
        }

        // Hats: sparse 8ths in the intro/breakdown, offbeat open hats + 16ths in the groove
        if (bar < 2 || kickDropped)
        {
          for (int e = 0; e < 8; e++)
            d.Add(t0 + e * S8, S16 - 20, ClosedHat, V(rng, bar < 2 ? 72 : 55));
        }
        else
        {
          int hatEnd = fillBar ? 8 : 16; // clear space for the fill
          for (int s = 0; s < hatEnd; s++)
          {
            if (s % 4 == 2)
              d.Add(t0 + s * S16, S16 - 10, OpenHat, V(rng, 88)); // the disco "pea soup" offbeat
            else if (chorus || s % 2 == 0)
              d.Add(t0 + s * S16, S16 - 20, ClosedHat, V(rng, s % 4 == 0 ? 82 : 60));
          }
        }

        // Tambourine 8ths through the choruses, accenting the offbeat
        if (chorus && !fillBar)
          for (int e = 0; e < 8; e++)
            d.Add(t0 + e * S8, S16, Tambourine, V(rng, e % 2 == 1 ? 78 : 54));

        // Fill: snare 16ths building into a tom run
        if (fillBar)
        {
          for (int s = 8; s < 12; s++)
            d.Add(t0 + s * S16, S16 - 10, Snare, V(rng, 72 + (s - 8) * 10));
          int[] toms = { TomHigh, TomMid, TomMid, TomLow };
          for (int s = 12; s < 16; s++)
            d.Add(t0 + s * S16, S16 - 10, toms[s - 12], V(rng, 96 + (s - 12) * 6));
        }

        // Breakdown build: snare 8ths, then 16ths, cresting into the final chorus
        if (bar == Breakdown + 6)
          for (int e = 0; e < 8; e++)
            d.Add(t0 + e * S8, S16 - 10, Snare, V(rng, 68 + e * 3));
        if (bar == Breakdown + 7)
          for (int s = 0; s < 16; s++)
            d.Add(t0 + s * S16, S16 - 10, Snare, V(rng, 78 + s * 3));
      }

      // Ending hit
      d.Add(Button * Bar, S16, Kick, 122);
      d.Add(Button * Bar, Tpq * 2, Crash, 112);
    }

    static void BuildBass(MidiTrack bass, Random rng)
    {
      for (int bar = 4; bar < Button; bar++) // bass enters halfway through the intro
      {
        var ch = ChordAt(bar);
        var next = ChordAt(bar + 1);
        int t0 = bar * Bar;

        if (bar >= Breakdown && bar < Breakdown + 4)
        {
          // Breakdown: long root/octave halves, let the strings breathe
          bass.Add(t0, Tpq * 2 - 30, ch.Root, V(rng, 82));
          bass.Add(t0 + Tpq * 2, Tpq * 2 - 30, ch.Root + 12, V(rng, 76));
          continue;
        }

        if (!InChorus(bar))
        {
          // Verse: the classic root/octave 8th pump, chromatic walk into the next chord
          for (int e = 0; e < 8; e++)
          {
            int pitch = (e % 2 == 0) ? ch.Root : ch.Root + 12;
            if (e == 7 && next.Root != ch.Root) pitch = next.Root - 1;
            bass.Add(t0 + e * S8, S8 - 30, pitch, V(rng, e % 2 == 0 ? 102 : 90));
          }
        }
        else
        {
          // Chorus: busier — root on the beat, double octave 16ths behind it
          for (int beat = 0; beat < 4; beat++)
          {
            int bt = t0 + beat * Tpq;
            bass.Add(bt, S8 - 20, ch.Root, V(rng, 110));
            bass.Add(bt + S8, S16 - 15, ch.Root + 12, V(rng, 86));
            int last = ch.Root + 12;
            if (beat == 3 && next.Root != ch.Root) last = next.Root - 1;
            bass.Add(bt + S8 + S16, S16 - 15, last, V(rng, 94));
          }
        }
      }

      bass.Add(Button * Bar, Bar * 2, N("A1"), 105);
    }

    static void AddChord(MidiTrack t, Random rng, int tick, int dur, int[] voicing, int vel)
    {
      foreach (int p in voicing)
        t.Add(tick, dur, p, V(rng, vel));
    }

    static void BuildStabs(MidiTrack st, Random rng)
    {
      for (int bar = 4; bar < Button; bar++)
      {
        if (bar >= Breakdown && bar < Breakdown + 4) continue; // tacet in the breakdown
        var ch = ChordAt(bar);
        var next = ChordAt(bar + 1);
        int t0 = bar * Bar;

        if (!InChorus(bar))
        {
          // Offbeat upstroke stabs — the disco rhythm guitar part
          int vel = bar < Verse ? 78 : 88;
          foreach (int s in new[] { 2, 6, 10, 14 })
            AddChord(st, rng, t0 + s * S16, S16 - 15, ch.Voicing, s == 2 ? vel : vel - 6);
        }
        else
        {
          // Chorus comp with an anticipated push into the next chord
          AddChord(st, rng, t0, S16, ch.Voicing, 104);
          AddChord(st, rng, t0 + 6 * S16, S16, ch.Voicing, 92);
          AddChord(st, rng, t0 + 10 * S16, S16, ch.Voicing, 92);
          AddChord(st, rng, t0 + 14 * S16, 2 * S16 - 20, next.Voicing, 100);
        }
      }

      AddChord(st, rng, Button * Bar, Bar * 2, Progression[0].Voicing, 96);
    }

    static void BuildPad(MidiTrack pad, Random rng)
    {
      for (int bar = 16; bar < Button; bar++) // enters in the second half of the verse
      {
        var ch = ChordAt(bar);
        int vel = (bar >= Breakdown && bar < Chorus2) ? 76 : 64;
        AddChord(pad, rng, bar * Bar, Bar - 30, ch.Voicing, vel);
      }
      AddChord(pad, rng, Button * Bar, Bar * 2, Progression[0].Voicing, 72);
    }

    /// <summary>Strings play in octaves — the line plus a shimmer an octave up.</summary>
    static void AddStrings(MidiTrack s, Random rng, int tick, int dur, int pitch, int vel)
    {
      s.Add(tick, dur, pitch, V(rng, vel));
      s.Add(tick, dur, pitch + 12, V(rng, vel - 12));
    }

    static void BuildStrings(MidiTrack s, Random rng)
    {
      // Chorus counter-line: {bar in phrase, 16th slot, length in 16ths, pitch}
      var line = new[]
      {
        new[] { 0, 0, 16, N("E5") },
        new[] { 1, 0, 8, N("F5") }, new[] { 1, 8, 8, N("D5") },
        new[] { 2, 0, 8, N("D5") }, new[] { 2, 8, 8, N("B4") },
        new[] { 3, 0, 16, N("C5") },
        new[] { 4, 0, 8, N("F5") }, new[] { 4, 8, 8, N("E5") },
        new[] { 5, 0, 8, N("D5") }, new[] { 5, 8, 8, N("B4") },
        new[] { 6, 0, 8, N("G#4") }, new[] { 6, 8, 8, N("B4") },
      };

      foreach (int start in new[] { Chorus1, Chorus2 })
      {
        for (int pass = 0; pass < 2; pass++)
        {
          int phrase = start + pass * 8;
          foreach (var n in line)
            AddStrings(s, rng, (phrase + n[0]) * Bar + n[1] * S16, n[2] * S16 - 20, n[3], 84);

          int b7 = (phrase + 7) * Bar;
          if (pass == 0)
          {
            // Signature disco run-up into the phrase repeat
            AddStrings(s, rng, b7, 12 * S16 - 20, N("A4"), 84);
            int[] run = { N("A4"), N("B4"), N("C5"), N("D5") };
            for (int i = 0; i < 4; i++)
              AddStrings(s, rng, b7 + (12 + i) * S16, S16 - 10, run[i], 88 + i * 4);
          }
          else
          {
            AddStrings(s, rng, b7, 16 * S16 - 20, N("A4"), 84);
          }
        }
      }

      // Breakdown: one long rising line, a bar per note, lifting into the final chorus
      string[] rise = { "A4", "B4", "C5", "D5", "E5", "F5", "G5", "A5" };
      for (int i = 0; i < 8; i++)
        AddStrings(s, rng, (Breakdown + i) * Bar, Bar - 20, N(rise[i]), 68 + i * 2);

      AddStrings(s, rng, Button * Bar, Bar * 2, N("A4"), 90);
    }

    // Chorus hook: {bar in phrase, 16th slot, length in 16ths, pitch}.
    // Bars 0-3 sit over Am7 | Dm7 | G7 | Cmaj7, so they double as the loop hook.
    static readonly int[][] Hook =
    {
        new[] { 0, 0, 2, N("A4") }, new[] { 0, 2, 2, N("C5") }, new[] { 0, 4, 3, N("E5") },
        new[] { 0, 8, 2, N("D5") }, new[] { 0, 10, 2, N("C5") }, new[] { 0, 12, 4, N("D5") },

        new[] { 1, 0, 2, N("D5") }, new[] { 1, 2, 2, N("F5") }, new[] { 1, 4, 3, N("D5") },
        new[] { 1, 8, 2, N("C5") }, new[] { 1, 10, 2, N("A4") }, new[] { 1, 12, 4, N("C5") },

        new[] { 2, 0, 2, N("B4") }, new[] { 2, 2, 2, N("D5") }, new[] { 2, 4, 3, N("F5") },
        new[] { 2, 8, 2, N("E5") }, new[] { 2, 10, 2, N("D5") }, new[] { 2, 12, 4, N("B4") },

        new[] { 3, 0, 4, N("C5") }, new[] { 3, 4, 4, N("E5") }, new[] { 3, 8, 6, N("G5") },

        new[] { 4, 0, 2, N("A5") }, new[] { 4, 2, 2, N("G5") }, new[] { 4, 4, 3, N("E5") },
        new[] { 4, 8, 2, N("F5") }, new[] { 4, 10, 2, N("E5") }, new[] { 4, 12, 4, N("C5") },

        new[] { 5, 0, 2, N("D5") }, new[] { 5, 2, 2, N("F5") }, new[] { 5, 4, 3, N("D5") },
        new[] { 5, 8, 2, N("B4") }, new[] { 5, 10, 2, N("D5") }, new[] { 5, 12, 4, N("B4") },

        new[] { 6, 0, 2, N("B4") }, new[] { 6, 2, 2, N("E5") }, new[] { 6, 4, 4, N("G#5") },
        new[] { 6, 8, 2, N("D5") }, new[] { 6, 10, 2, N("B4") }, new[] { 6, 12, 4, N("G#4") },
      };

    static void BuildLead(MidiTrack lead, Random rng)
    {
      foreach (int start in new[] { Chorus1, Chorus2 })
      {
        int accent = start == Chorus2 ? 6 : 0; // final chorus digs in a little harder
        for (int pass = 0; pass < 2; pass++)
        {
          int phrase = start + pass * 8;
          foreach (var n in Hook)
          {
            int vel = (n[1] == 0 || n[1] == 4 ? 104 : 96) + accent;
            lead.Add((phrase + n[0]) * Bar + n[1] * S16, n[2] * S16 - 20, n[3], V(rng, vel));
          }

          int b7 = (phrase + 7) * Bar;
          lead.Add(b7, (pass == 0 ? 6 : 12) * S16 - 20, N("A4"), V(rng, 100 + accent));
          if (pass == 0)
          {
            // pickup back into the hook
            lead.Add(b7 + 12 * S16, 2 * S16 - 20, N("E5"), V(rng, 96 + accent));
            lead.Add(b7 + 14 * S16, 2 * S16 - 20, N("G5"), V(rng, 100 + accent));
          }
        }
      }

      lead.Add(Button * Bar, Bar * 2, N("A4"), 96);
    }

    // ---- 4-bar loop parts. No crashes, no fills that break the cycle; ----
    // ---- every note ends inside bar 4 so the pattern loops seamlessly. ----

    static void BuildLoopDrums(MidiTrack d, Random rng)
    {
      for (int bar = 0; bar < LoopBars; bar++)
      {
        int t0 = bar * Bar;
        bool turnaround = bar == LoopBars - 1;

        // Four-on-the-floor kick
        for (int beat = 0; beat < 4; beat++)
          d.Add(t0 + beat * Tpq, S16, Kick, V(rng, 118));

        // Clap + snare backbeat on 2 and 4
        foreach (int beat in new[] { 1, 3 })
        {
          d.Add(t0 + beat * Tpq, S16, Clap, V(rng, 96));
          d.Add(t0 + beat * Tpq, S16, Snare, V(rng, 84));
        }

        // Offbeat open hats over closed 16ths — chorus-energy groove
        for (int s = 0; s < 16; s++)
        {
          if (turnaround && s >= 14) continue; // clear space for the pickup
          if (s % 4 == 2)
            d.Add(t0 + s * S16, S16 - 10, OpenHat, V(rng, 88));
          else
            d.Add(t0 + s * S16, S16 - 20, ClosedHat, V(rng, s % 4 == 0 ? 82 : 60));
        }

        // Tambourine 8ths accenting the offbeat
        for (int e = 0; e < 8; e++)
          d.Add(t0 + e * S8, S16, Tambourine, V(rng, e % 2 == 1 ? 78 : 54));

        // Two-16th snare pickup steering the loop back into beat 1
        if (turnaround)
        {
          d.Add(t0 + 14 * S16, S16 - 10, Snare, V(rng, 74));
          d.Add(t0 + 15 * S16, S16 - 10, Snare, V(rng, 88));
        }
      }
    }

    static void BuildLoopBass(MidiTrack bass, Random rng)
    {
      // The classic root/octave 8th pump; bar 4 walks chromatically back to the Am root
      for (int bar = 0; bar < LoopBars; bar++)
      {
        var ch = LoopChord(bar);
        var next = LoopChord(bar + 1);
        int t0 = bar * Bar;
        for (int e = 0; e < 8; e++)
        {
          int pitch = (e % 2 == 0) ? ch.Root : ch.Root + 12;
          if (e == 7 && next.Root != ch.Root) pitch = next.Root - 1;
          bass.Add(t0 + e * S8, S8 - 30, pitch, V(rng, e % 2 == 0 ? 102 : 90));
        }
      }
    }

    static void BuildLoopStabs(MidiTrack st, Random rng)
    {
      for (int bar = 0; bar < LoopBars; bar++)
      {
        var ch = LoopChord(bar);
        int t0 = bar * Bar;
        foreach (int s in new[] { 2, 6, 10, 14 })
        {
          // the loop's final upstroke anticipates the Am7 it lands back on
          var voicing = (bar == LoopBars - 1 && s == 14) ? LoopChord(bar + 1).Voicing : ch.Voicing;
          AddChord(st, rng, t0 + s * S16, S16 - 15, voicing, s == 2 ? 88 : 82);
        }
      }
    }

    static void BuildLoopPad(MidiTrack pad, Random rng)
    {
      for (int bar = 0; bar < LoopBars; bar++)
        AddChord(pad, rng, bar * Bar, Bar - 30, LoopChord(bar).Voicing, 66);
    }

    static void BuildLoopStrings(MidiTrack s, Random rng)
    {
      AddStrings(s, rng, 0, 16 * S16 - 20, N("E5"), 80);
      AddStrings(s, rng, Bar, 8 * S16 - 20, N("F5"), 80);
      AddStrings(s, rng, Bar + 8 * S16, 8 * S16 - 20, N("D5"), 78);
      AddStrings(s, rng, 2 * Bar, 8 * S16 - 20, N("D5"), 80);
      AddStrings(s, rng, 2 * Bar + 8 * S16, 8 * S16 - 20, N("B4"), 78);
      // Bar 4: hold the C, then the signature run-up back into the downbeat E
      AddStrings(s, rng, 3 * Bar, 12 * S16 - 20, N("C5"), 80);
      int[] run = { N("A4"), N("B4"), N("C5"), N("D5") };
      for (int i = 0; i < 4; i++)
        AddStrings(s, rng, 3 * Bar + (12 + i) * S16, S16 - 10, run[i], 84 + i * 4);
    }

    static void BuildLoopLead(MidiTrack lead, Random rng)
    {
      foreach (var n in Hook)
      {
        if (n[0] >= LoopBars) continue;
        int vel = n[1] == 0 || n[1] == 4 ? 104 : 96;
        lead.Add(n[0] * Bar + n[1] * S16, n[2] * S16 - 20, n[3], V(rng, vel));
      }
    }
  }
}
