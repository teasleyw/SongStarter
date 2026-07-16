#pragma once
#include <cctype>
#include <stdexcept>
#include <string>

namespace songstarter
{
  // Converts note names like "A3", "G#2", "Bb4" to MIDI numbers (C4 = 60).
  inline int N(const std::string& name)
  {
    if (name.empty()) throw std::invalid_argument("empty note name");
    size_t i = 0;
    int semitone;
    switch (std::toupper((unsigned char)name[i++]))
    {
      case 'C': semitone = 0; break;
      case 'D': semitone = 2; break;
      case 'E': semitone = 4; break;
      case 'F': semitone = 5; break;
      case 'G': semitone = 7; break;
      case 'A': semitone = 9; break;
      case 'B': semitone = 11; break;
      default: throw std::invalid_argument("bad note letter in '" + name + "'");
    }
    if (i < name.size() && name[i] == '#') { semitone++; i++; }
    else if (i < name.size() && name[i] == 'b') { semitone--; i++; }
    int octave = std::stoi(name.substr(i));
    return (octave + 1) * 12 + semitone;
  }
}
