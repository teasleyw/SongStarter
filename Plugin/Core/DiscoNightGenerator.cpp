#include "DiscoNightGenerator.h"

#include <array>
#include <vector>
#include "CsRandom.h"
#include "NoteName.h"

namespace songstarter
{
  namespace
  {
    constexpr int Tpq = 480;          // ticks per quarter note
    constexpr int Bar = Tpq * 4;
    constexpr int S8 = Tpq / 2;       // eighth note
    constexpr int S16 = Tpq / 4;      // sixteenth note

    constexpr int Verse = 8;
    constexpr int Chorus1 = 24;
    constexpr int Breakdown = 40;
    constexpr int Chorus2 = 48;
    constexpr int Button = 64;        // final hit

    // GM drum map
    constexpr int Kick = 36, Snare = 38, Clap = 39, ClosedHat = 42, OpenHat = 46,
                  Crash = 49, Tambourine = 54, TomLow = 45, TomMid = 47, TomHigh = 50;

    struct Chord
    {
      int root;                 // bass root, low octave
      std::vector<int> voicing; // keys/pad voicing

      Chord(const char* rootName, std::initializer_list<const char*> tones)
        : root(N(rootName))
      {
        for (const char* t : tones) voicing.push_back(N(t));
      }
    };

    const std::vector<Chord>& progression()
    {
      static const std::vector<Chord> p =
      {
        Chord("A1", { "A3", "C4", "E4", "G4" }),   // Am7
        Chord("D2", { "A3", "C4", "D4", "F4" }),   // Dm7
        Chord("G1", { "G3", "B3", "D4", "F4" }),   // G7
        Chord("C2", { "G3", "B3", "C4", "E4" }),   // Cmaj7
        Chord("F1", { "A3", "C4", "E4", "F4" }),   // Fmaj7
        Chord("B1", { "A3", "B3", "D4", "F4" }),   // Bm7b5
        Chord("E2", { "G#3", "B3", "D4", "E4" }),  // E7
        Chord("A1", { "A3", "C4", "E4", "G4" }),   // Am7
      };
      return p;
    }

    const Chord& chordAt(int bar)
    {
      if (bar < Verse) return progression()[0];    // intro vamps on Am7
      if (bar >= Button) return progression()[0];
      return progression()[(bar - Verse) % 8];
    }

    constexpr int LoopBars = 4;

    // Loop harmony: Am7 | Dm7 | G7 | Cmaj7, wrapping back to Am7.
    const Chord& loopChord(int bar)
    {
      return progression()[bar % LoopBars];
    }

    bool inChorus(int bar)
    {
      return (bar >= Chorus1 && bar < Breakdown) || (bar >= Chorus2 && bar < Button);
    }

    // Humanize: small random velocity wobble.
    int V(CsRandom& rng, int vel)
    {
      return vel + rng.next(-6, 7);
    }

    void addChord(MidiTrack& t, CsRandom& rng, int tick, int dur, const std::vector<int>& voicing, int vel)
    {
      for (int p : voicing)
        t.add(tick, dur, p, V(rng, vel));
    }

    // Strings play in octaves — the line plus a shimmer an octave up.
    void addStrings(MidiTrack& s, CsRandom& rng, int tick, int dur, int pitch, int vel)
    {
      s.add(tick, dur, pitch, V(rng, vel));
      s.add(tick, dur, pitch + 12, V(rng, vel - 12));
    }

    // Chorus hook: {bar in phrase, 16th slot, length in 16ths, pitch}.
    // Bars 0-3 sit over Am7 | Dm7 | G7 | Cmaj7, so they double as the loop hook.
    const std::vector<std::array<int, 4>>& hook()
    {
      static const std::vector<std::array<int, 4>> h =
      {
        {{ 0, 0, 2, N("A4") }}, {{ 0, 2, 2, N("C5") }}, {{ 0, 4, 3, N("E5") }},
        {{ 0, 8, 2, N("D5") }}, {{ 0, 10, 2, N("C5") }}, {{ 0, 12, 4, N("D5") }},

        {{ 1, 0, 2, N("D5") }}, {{ 1, 2, 2, N("F5") }}, {{ 1, 4, 3, N("D5") }},
        {{ 1, 8, 2, N("C5") }}, {{ 1, 10, 2, N("A4") }}, {{ 1, 12, 4, N("C5") }},

        {{ 2, 0, 2, N("B4") }}, {{ 2, 2, 2, N("D5") }}, {{ 2, 4, 3, N("F5") }},
        {{ 2, 8, 2, N("E5") }}, {{ 2, 10, 2, N("D5") }}, {{ 2, 12, 4, N("B4") }},

        {{ 3, 0, 4, N("C5") }}, {{ 3, 4, 4, N("E5") }}, {{ 3, 8, 6, N("G5") }},

        {{ 4, 0, 2, N("A5") }}, {{ 4, 2, 2, N("G5") }}, {{ 4, 4, 3, N("E5") }},
        {{ 4, 8, 2, N("F5") }}, {{ 4, 10, 2, N("E5") }}, {{ 4, 12, 4, N("C5") }},

        {{ 5, 0, 2, N("D5") }}, {{ 5, 2, 2, N("F5") }}, {{ 5, 4, 3, N("D5") }},
        {{ 5, 8, 2, N("B4") }}, {{ 5, 10, 2, N("D5") }}, {{ 5, 12, 4, N("B4") }},

        {{ 6, 0, 2, N("B4") }}, {{ 6, 2, 2, N("E5") }}, {{ 6, 4, 4, N("G#5") }},
        {{ 6, 8, 2, N("D5") }}, {{ 6, 10, 2, N("B4") }}, {{ 6, 12, 4, N("G#4") }},
      };
      return h;
    }

    // ---- Full-song parts ----

    void buildDrums(MidiTrack& d, CsRandom& rng)
    {
      for (int bar = 0; bar < Button; bar++)
      {
        int t0 = bar * Bar;
        bool chorus = inChorus(bar);
        bool kickDropped = bar >= Breakdown && bar < Breakdown + 4;
        bool fillBar = bar == 7 || bar == 23 || bar == 39 || bar == 63;

        if (bar == Verse || bar == Chorus1 || bar == Breakdown || bar == Chorus2)
          d.add(t0, Tpq, Crash, 105);

        // Four-on-the-floor kick
        if (!kickDropped)
          for (int beat = 0; beat < 4; beat++)
            d.add(t0 + beat * Tpq, S16, Kick, V(rng, 118));

        // Backbeat on 2 and 4: clap, with snare layered once the groove is going
        if (bar >= 2)
        {
          for (int beat : { 1, 3 })
          {
            if (fillBar && beat == 3) continue; // fill toms take beat 4
            d.add(t0 + beat * Tpq, S16, Clap, V(rng, kickDropped ? 80 : 96));
            if (bar >= 4 && !kickDropped)
              d.add(t0 + beat * Tpq, S16, Snare, V(rng, 84));
          }
        }

        // Hats: sparse 8ths in the intro/breakdown, offbeat open hats + 16ths in the groove
        if (bar < 2 || kickDropped)
        {
          for (int e = 0; e < 8; e++)
            d.add(t0 + e * S8, S16 - 20, ClosedHat, V(rng, bar < 2 ? 72 : 55));
        }
        else
        {
          int hatEnd = fillBar ? 8 : 16; // clear space for the fill
          for (int s = 0; s < hatEnd; s++)
          {
            if (s % 4 == 2)
              d.add(t0 + s * S16, S16 - 10, OpenHat, V(rng, 88)); // the disco "pea soup" offbeat
            else if (chorus || s % 2 == 0)
              d.add(t0 + s * S16, S16 - 20, ClosedHat, V(rng, s % 4 == 0 ? 82 : 60));
          }
        }

        // Tambourine 8ths through the choruses, accenting the offbeat
        if (chorus && !fillBar)
          for (int e = 0; e < 8; e++)
            d.add(t0 + e * S8, S16, Tambourine, V(rng, e % 2 == 1 ? 78 : 54));

        // Fill: snare 16ths building into a tom run
        if (fillBar)
        {
          for (int s = 8; s < 12; s++)
            d.add(t0 + s * S16, S16 - 10, Snare, V(rng, 72 + (s - 8) * 10));
          const int toms[] = { TomHigh, TomMid, TomMid, TomLow };
          for (int s = 12; s < 16; s++)
            d.add(t0 + s * S16, S16 - 10, toms[s - 12], V(rng, 96 + (s - 12) * 6));
        }

        // Breakdown build: snare 8ths, then 16ths, cresting into the final chorus
        if (bar == Breakdown + 6)
          for (int e = 0; e < 8; e++)
            d.add(t0 + e * S8, S16 - 10, Snare, V(rng, 68 + e * 3));
        if (bar == Breakdown + 7)
          for (int s = 0; s < 16; s++)
            d.add(t0 + s * S16, S16 - 10, Snare, V(rng, 78 + s * 3));
      }

      // Ending hit
      d.add(Button * Bar, S16, Kick, 122);
      d.add(Button * Bar, Tpq * 2, Crash, 112);
    }

    void buildBass(MidiTrack& bass, CsRandom& rng)
    {
      for (int bar = 4; bar < Button; bar++) // bass enters halfway through the intro
      {
        const Chord& ch = chordAt(bar);
        const Chord& next = chordAt(bar + 1);
        int t0 = bar * Bar;

        if (bar >= Breakdown && bar < Breakdown + 4)
        {
          // Breakdown: long root/octave halves, let the strings breathe
          bass.add(t0, Tpq * 2 - 30, ch.root, V(rng, 82));
          bass.add(t0 + Tpq * 2, Tpq * 2 - 30, ch.root + 12, V(rng, 76));
          continue;
        }

        if (!inChorus(bar))
        {
          // Verse: the classic root/octave 8th pump, chromatic walk into the next chord
          for (int e = 0; e < 8; e++)
          {
            int pitch = (e % 2 == 0) ? ch.root : ch.root + 12;
            if (e == 7 && next.root != ch.root) pitch = next.root - 1;
            bass.add(t0 + e * S8, S8 - 30, pitch, V(rng, e % 2 == 0 ? 102 : 90));
          }
        }
        else
        {
          // Chorus: busier — root on the beat, double octave 16ths behind it
          for (int beat = 0; beat < 4; beat++)
          {
            int bt = t0 + beat * Tpq;
            bass.add(bt, S8 - 20, ch.root, V(rng, 110));
            bass.add(bt + S8, S16 - 15, ch.root + 12, V(rng, 86));
            int last = ch.root + 12;
            if (beat == 3 && next.root != ch.root) last = next.root - 1;
            bass.add(bt + S8 + S16, S16 - 15, last, V(rng, 94));
          }
        }
      }

      bass.add(Button * Bar, Bar * 2, N("A1"), 105);
    }

    void buildStabs(MidiTrack& st, CsRandom& rng)
    {
      for (int bar = 4; bar < Button; bar++)
      {
        if (bar >= Breakdown && bar < Breakdown + 4) continue; // tacet in the breakdown
        const Chord& ch = chordAt(bar);
        const Chord& next = chordAt(bar + 1);
        int t0 = bar * Bar;

        if (!inChorus(bar))
        {
          // Offbeat upstroke stabs — the disco rhythm guitar part
          int vel = bar < Verse ? 78 : 88;
          for (int s : { 2, 6, 10, 14 })
            addChord(st, rng, t0 + s * S16, S16 - 15, ch.voicing, s == 2 ? vel : vel - 6);
        }
        else
        {
          // Chorus comp with an anticipated push into the next chord
          addChord(st, rng, t0, S16, ch.voicing, 104);
          addChord(st, rng, t0 + 6 * S16, S16, ch.voicing, 92);
          addChord(st, rng, t0 + 10 * S16, S16, ch.voicing, 92);
          addChord(st, rng, t0 + 14 * S16, 2 * S16 - 20, next.voicing, 100);
        }
      }

      addChord(st, rng, Button * Bar, Bar * 2, progression()[0].voicing, 96);
    }

    void buildPad(MidiTrack& pad, CsRandom& rng)
    {
      for (int bar = 16; bar < Button; bar++) // enters in the second half of the verse
      {
        const Chord& ch = chordAt(bar);
        int vel = (bar >= Breakdown && bar < Chorus2) ? 76 : 64;
        addChord(pad, rng, bar * Bar, Bar - 30, ch.voicing, vel);
      }
      addChord(pad, rng, Button * Bar, Bar * 2, progression()[0].voicing, 72);
    }

    void buildStrings(MidiTrack& s, CsRandom& rng)
    {
      // Chorus counter-line: {bar in phrase, 16th slot, length in 16ths, pitch}
      static const std::vector<std::array<int, 4>> line =
      {
        {{ 0, 0, 16, N("E5") }},
        {{ 1, 0, 8, N("F5") }}, {{ 1, 8, 8, N("D5") }},
        {{ 2, 0, 8, N("D5") }}, {{ 2, 8, 8, N("B4") }},
        {{ 3, 0, 16, N("C5") }},
        {{ 4, 0, 8, N("F5") }}, {{ 4, 8, 8, N("E5") }},
        {{ 5, 0, 8, N("D5") }}, {{ 5, 8, 8, N("B4") }},
        {{ 6, 0, 8, N("G#4") }}, {{ 6, 8, 8, N("B4") }},
      };

      for (int start : { Chorus1, Chorus2 })
      {
        for (int pass = 0; pass < 2; pass++)
        {
          int phrase = start + pass * 8;
          for (const auto& n : line)
            addStrings(s, rng, (phrase + n[0]) * Bar + n[1] * S16, n[2] * S16 - 20, n[3], 84);

          int b7 = (phrase + 7) * Bar;
          if (pass == 0)
          {
            // Signature disco run-up into the phrase repeat
            addStrings(s, rng, b7, 12 * S16 - 20, N("A4"), 84);
            const int run[] = { N("A4"), N("B4"), N("C5"), N("D5") };
            for (int i = 0; i < 4; i++)
              addStrings(s, rng, b7 + (12 + i) * S16, S16 - 10, run[i], 88 + i * 4);
          }
          else
          {
            addStrings(s, rng, b7, 16 * S16 - 20, N("A4"), 84);
          }
        }
      }

      // Breakdown: one long rising line, a bar per note, lifting into the final chorus
      static const char* rise[] = { "A4", "B4", "C5", "D5", "E5", "F5", "G5", "A5" };
      for (int i = 0; i < 8; i++)
        addStrings(s, rng, (Breakdown + i) * Bar, Bar - 20, N(rise[i]), 68 + i * 2);

      addStrings(s, rng, Button * Bar, Bar * 2, N("A4"), 90);
    }

    void buildLead(MidiTrack& lead, CsRandom& rng)
    {
      for (int start : { Chorus1, Chorus2 })
      {
        int accent = start == Chorus2 ? 6 : 0; // final chorus digs in a little harder
        for (int pass = 0; pass < 2; pass++)
        {
          int phrase = start + pass * 8;
          for (const auto& n : hook())
          {
            int vel = (n[1] == 0 || n[1] == 4 ? 104 : 96) + accent;
            lead.add((phrase + n[0]) * Bar + n[1] * S16, n[2] * S16 - 20, n[3], V(rng, vel));
          }

          int b7 = (phrase + 7) * Bar;
          lead.add(b7, (pass == 0 ? 6 : 12) * S16 - 20, N("A4"), V(rng, 100 + accent));
          if (pass == 0)
          {
            // pickup back into the hook
            lead.add(b7 + 12 * S16, 2 * S16 - 20, N("E5"), V(rng, 96 + accent));
            lead.add(b7 + 14 * S16, 2 * S16 - 20, N("G5"), V(rng, 100 + accent));
          }
        }
      }

      lead.add(Button * Bar, Bar * 2, N("A4"), 96);
    }

    // ---- 4-bar loop parts. No crashes, no fills that break the cycle; ----
    // ---- every note ends inside bar 4 so the pattern loops seamlessly. ----

    void buildLoopDrums(MidiTrack& d, CsRandom& rng)
    {
      for (int bar = 0; bar < LoopBars; bar++)
      {
        int t0 = bar * Bar;
        bool turnaround = bar == LoopBars - 1;

        // Four-on-the-floor kick
        for (int beat = 0; beat < 4; beat++)
          d.add(t0 + beat * Tpq, S16, Kick, V(rng, 118));

        // Clap + snare backbeat on 2 and 4
        for (int beat : { 1, 3 })
        {
          d.add(t0 + beat * Tpq, S16, Clap, V(rng, 96));
          d.add(t0 + beat * Tpq, S16, Snare, V(rng, 84));
        }

        // Offbeat open hats over closed 16ths — chorus-energy groove
        for (int s = 0; s < 16; s++)
        {
          if (turnaround && s >= 14) continue; // clear space for the pickup
          if (s % 4 == 2)
            d.add(t0 + s * S16, S16 - 10, OpenHat, V(rng, 88));
          else
            d.add(t0 + s * S16, S16 - 20, ClosedHat, V(rng, s % 4 == 0 ? 82 : 60));
        }

        // Tambourine 8ths accenting the offbeat
        for (int e = 0; e < 8; e++)
          d.add(t0 + e * S8, S16, Tambourine, V(rng, e % 2 == 1 ? 78 : 54));

        // Two-16th snare pickup steering the loop back into beat 1
        if (turnaround)
        {
          d.add(t0 + 14 * S16, S16 - 10, Snare, V(rng, 74));
          d.add(t0 + 15 * S16, S16 - 10, Snare, V(rng, 88));
        }
      }
    }

    void buildLoopBass(MidiTrack& bass, CsRandom& rng)
    {
      // The classic root/octave 8th pump; bar 4 walks chromatically back to the Am root
      for (int bar = 0; bar < LoopBars; bar++)
      {
        const Chord& ch = loopChord(bar);
        const Chord& next = loopChord(bar + 1);
        int t0 = bar * Bar;
        for (int e = 0; e < 8; e++)
        {
          int pitch = (e % 2 == 0) ? ch.root : ch.root + 12;
          if (e == 7 && next.root != ch.root) pitch = next.root - 1;
          bass.add(t0 + e * S8, S8 - 30, pitch, V(rng, e % 2 == 0 ? 102 : 90));
        }
      }
    }

    void buildLoopStabs(MidiTrack& st, CsRandom& rng)
    {
      for (int bar = 0; bar < LoopBars; bar++)
      {
        const Chord& ch = loopChord(bar);
        int t0 = bar * Bar;
        for (int s : { 2, 6, 10, 14 })
        {
          // the loop's final upstroke anticipates the Am7 it lands back on
          const auto& voicing = (bar == LoopBars - 1 && s == 14) ? loopChord(bar + 1).voicing : ch.voicing;
          addChord(st, rng, t0 + s * S16, S16 - 15, voicing, s == 2 ? 88 : 82);
        }
      }
    }

    void buildLoopPad(MidiTrack& pad, CsRandom& rng)
    {
      for (int bar = 0; bar < LoopBars; bar++)
        addChord(pad, rng, bar * Bar, Bar - 30, loopChord(bar).voicing, 66);
    }

    void buildLoopStrings(MidiTrack& s, CsRandom& rng)
    {
      addStrings(s, rng, 0, 16 * S16 - 20, N("E5"), 80);
      addStrings(s, rng, Bar, 8 * S16 - 20, N("F5"), 80);
      addStrings(s, rng, Bar + 8 * S16, 8 * S16 - 20, N("D5"), 78);
      addStrings(s, rng, 2 * Bar, 8 * S16 - 20, N("D5"), 80);
      addStrings(s, rng, 2 * Bar + 8 * S16, 8 * S16 - 20, N("B4"), 78);
      // Bar 4: hold the C, then the signature run-up back into the downbeat E
      addStrings(s, rng, 3 * Bar, 12 * S16 - 20, N("C5"), 80);
      const int run[] = { N("A4"), N("B4"), N("C5"), N("D5") };
      for (int i = 0; i < 4; i++)
        addStrings(s, rng, 3 * Bar + (12 + i) * S16, S16 - 10, run[i], 84 + i * 4);
    }

    void buildLoopLead(MidiTrack& lead, CsRandom& rng)
    {
      for (const auto& n : hook())
      {
        if (n[0] >= LoopBars) continue;
        int vel = n[1] == 0 || n[1] == 4 ? 104 : 96;
        lead.add(n[0] * Bar + n[1] * S16, n[2] * S16 - 20, n[3], V(rng, vel));
      }
    }

    // Transpose everything except the drums (channel 9 is a fixed GM kit map)
    void applyTranspose(MidiSong& song, int semitones)
    {
      if (semitones == 0) return;
      for (auto& track : song.tracks)
        if (track.channel != 9)
          for (auto& note : track.notes)
            note.pitch += semitones;
    }
  }

  namespace DiscoNightGenerator
  {
    MidiSong generate(const SongOptions& options)
    {
      return options.loopMode ? generateLoop(options) : generateFullSong(options);
    }

    MidiSong generateFullSong(const SongOptions& options)
    {
      CsRandom rng(options.seed);
      MidiSong song;
      song.bpm = options.bpm;
      song.lengthTicks = (Button + 2) * Bar;
      buildDrums(song.addTrack("01 Drums", 9, -1), rng);
      buildBass(song.addTrack("02 Bass", 0, 39), rng);          // GM: Synth Bass 2
      buildStabs(song.addTrack("03 Chord Stabs", 1, 4), rng);   // GM: Electric Piano 1
      buildPad(song.addTrack("04 Pad", 2, 89), rng);            // GM: Warm Pad
      buildStrings(song.addTrack("05 Strings", 3, 48), rng);    // GM: String Ensemble
      buildLead(song.addTrack("06 Lead", 4, 81), rng);          // GM: Saw Lead
      applyTranspose(song, options.transpose);
      return song;
    }

    MidiSong generateLoop(const SongOptions& options)
    {
      CsRandom rng(options.seed);
      MidiSong song;
      song.bpm = options.bpm;
      song.lengthTicks = LoopBars * Bar;
      buildLoopDrums(song.addTrack("01 Drums", 9, -1), rng);
      buildLoopBass(song.addTrack("02 Bass", 0, 39), rng);
      buildLoopStabs(song.addTrack("03 Chord Stabs", 1, 4), rng);
      buildLoopPad(song.addTrack("04 Pad", 2, 89), rng);
      buildLoopStrings(song.addTrack("05 Strings", 3, 48), rng);
      buildLoopLead(song.addTrack("06 Lead", 4, 81), rng);
      applyTranspose(song, options.transpose);
      return song;
    }
  }
}
