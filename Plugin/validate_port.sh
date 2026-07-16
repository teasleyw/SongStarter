#!/usr/bin/env bash
# Byte-compares the C++ port's MIDI output against the C# original.
# Usage: ./validate_port.sh   (needs Xcode Command Line Tools + the .NET SDK)
set -euo pipefail
cd "$(dirname "$0")"

DOTNET="${DOTNET:-$HOME/.dotnet/dotnet}"
WORK="${TMPDIR:-/tmp}/songstarter-validate"
rm -rf "$WORK"

cmake -B build-cli -DSONGSTARTER_BUILD_PLUGIN=OFF >/dev/null
cmake --build build-cli --target songstarter_cli -j >/dev/null

fail=0
for seed in 42 7 123456; do
  for mode in loop full; do
    "$DOTNET" run --project ../SongStarter -- "$WORK/cs-$seed-$mode" "$seed" "$mode" >/dev/null
    ./build-cli/songstarter_cli "$WORK/cpp-$seed-$mode" "$seed" "$mode" >/dev/null
    for f in "$WORK/cs-$seed-$mode"/*.mid; do
      name=$(basename "$f")
      if cmp -s "$f" "$WORK/cpp-$seed-$mode/$name"; then
        echo "OK   seed $seed $mode  $name"
      else
        echo "DIFF seed $seed $mode  $name"
        fail=1
      fi
    done
  done
done

if [ "$fail" -eq 0 ]; then
  echo "All outputs identical — the C++ port matches the C# generator."
else
  echo "Some outputs differ — the port has a bug."
fi
exit $fail
