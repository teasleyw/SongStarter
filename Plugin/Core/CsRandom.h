#pragma once
#include <cstdint>
#include <cstdlib>

namespace songstarter
{
  // Port of .NET's seeded System.Random (Knuth subtractive generator, the
  // "Net5Compat" implementation used for new Random(seed) in every modern .NET).
  // Same seed => same sequence => the plugin generates note-for-note the same
  // songs as the C# app.
  class CsRandom
  {
  public:
    explicit CsRandom(int seed)
    {
      constexpr int MBIG = 2147483647;   // int.MaxValue
      constexpr int MSEED = 161803398;

      int subtraction = (seed == INT32_MIN) ? 2147483647 : std::abs(seed);
      int mj = MSEED - subtraction;
      seedArray[55] = mj;
      int mk = 1;
      int ii = 0;
      for (int i = 1; i < 55; i++)
      {
        if ((ii += 21) >= 55) ii -= 55;
        seedArray[ii] = mk;
        mk = mj - mk;
        if (mk < 0) mk += MBIG;
        mj = seedArray[ii];
      }
      for (int k = 1; k < 5; k++)
      {
        for (int i = 1; i < 56; i++)
        {
          int n = i + 30;
          if (n >= 55) n -= 55;
          seedArray[i] -= seedArray[1 + n];
          if (seedArray[i] < 0) seedArray[i] += MBIG;
        }
      }
    }

    // System.Random.Next(minValue, maxValue): [min, max)
    int next(int minValue, int maxValue)
    {
      long long range = (long long)maxValue - minValue;
      return (int)(sample() * (double)range) + minValue;
    }

  private:
    int internalSample()
    {
      int locINext = inext;
      if (++locINext >= 56) locINext = 1;
      int locINextp = inextp;
      if (++locINextp >= 56) locINextp = 1;
      int retVal = seedArray[locINext] - seedArray[locINextp];
      if (retVal == 2147483647) retVal--;
      if (retVal < 0) retVal += 2147483647;
      seedArray[locINext] = retVal;
      inext = locINext;
      inextp = locINextp;
      return retVal;
    }

    double sample() { return internalSample() * (1.0 / 2147483647.0); }

    int seedArray[56] = {};
    int inext = 0;
    int inextp = 21;
  };
}
