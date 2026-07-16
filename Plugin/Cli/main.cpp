// Headless CLI — mirrors the C# CLI so outputs can be byte-compared:
//   songstarter_cli <outputDir> [seed] [loop|full]
#include <cstdlib>
#include <iostream>
#include <string>

#include "SongBuilder.h"

int main(int argc, char** argv)
{
  if (argc < 2)
  {
    std::cerr << "usage: songstarter_cli <outputDir> [seed] [loop|full]\n";
    return 1;
  }

  songstarter::SongOptions options;
  if (argc > 2) options.seed = std::atoi(argv[2]);
  if (argc > 3) options.loopMode = std::string(argv[3]) != "full";

  auto files = songstarter::SongBuilder::build(options, argv[1], true, true);
  for (const auto& f : files)
    std::cout << "Wrote " << f << "\n";

  std::cout << "\n" << (options.loopMode
    ? "Disco loop — 4 bars, seamless."
    : "Disco Night — 65 bars.") << " Seed " << options.seed << ".\n";
  return 0;
}
