# SongStarter FL Studio plugin (VST3)

C++/JUCE port of the SongStarter disco generator, so it runs *inside* FL Studio
instead of as a separate app.

- **Core/** — JUCE-free port of `SongStarter.Core` (generator, MIDI writer,
  a bit-exact port of .NET's seeded `System.Random`). Same seed = same song
  as the C# app, byte-for-byte.
- **Source/** — the JUCE plugin. Appears in FL Studio as a VST3 instrument:
  it plays the generated song as live MIDI synced to the host transport
  (route its MIDI output to Vital), and the editor has drag chips to pull
  the parts out as `.mid` files onto the Channel Rack.
- **Cli/** — headless CLI mirroring the C# CLI, used by `validate_port.sh`
  to byte-compare the two implementations.

## Build

Requires the Xcode Command Line Tools (`xcode-select --install`) and CMake.
JUCE 8.0.14 is fetched automatically on first configure.

```sh
cd Plugin
cmake -B build
cmake --build build -j
```

`COPY_PLUGIN_AFTER_BUILD` installs the VST3 to `~/Library/Audio/Plug-Ins/VST3`,
so after a plugin rescan FL Studio lists **SongStarter** under Installed >
Generators.

Validate the port without JUCE (builds only the CLI):

```sh
./validate_port.sh
```

## Using it in FL Studio

1. Add SongStarter to a channel. Press play — it sends the groove as MIDI.
2. To hear it through Vital: set SongStarter's MIDI output port in the
   wrapper (gear icon > MIDI > Output port), and set the same port as
   Vital's input. Each part plays on its own MIDI channel (1–5, drums on 10).
3. Or skip live MIDI entirely: drag the **All parts** chip onto the Channel
   Rack to create channels + a pattern, or a single part chip onto an
   existing channel (e.g. Vital) to load just that line.
4. Key / Mode / Seed are automatable plugin parameters; tempo follows the host.
