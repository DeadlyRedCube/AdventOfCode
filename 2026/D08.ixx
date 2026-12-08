module;

#include <cassert>
export module D08;

import Util;

export namespace D08
{
  void Run(const char *path)
  {
    auto lines = ReadFileLines(path);
    auto seed = Split(lines[0], " ", KeepEmpty::No)[1];
    auto start = AsU64(Split(lines[1], " ", KeepEmpty::No)[2]);
    auto length = AsU64(Split(lines[2], " ", KeepEmpty::No)[2]);

    // Build the string up exactly as per the algorithm.
    auto p1 = seed;
    for (auto n = 0u;; n++)
    {
      for (auto i = 2u * n + 1; i > n;)
      {
        i--;
        p1 += p1[i];
      }

      if (p1.length() >= start + length) break;
    }

    std::print("Part 1: {}\n", p1.substr(start - 1, length));

    // Best I came up with was working backward from the final indices.
    u64 p2Start = 100'000'000'000'000u + start;
    u64 p2Len = p2Start + length;

    u64 stepCount = 0;
    u64 curLen = seed.size();
    u64 stepStart = 0;

    // I know there's a closed form way to do this but I didn't.
    while (curLen < p2Len)
    {
      stepStart = curLen;
      stepCount++;
      curLen += stepCount;
    }

    // Make a list of the indices we care about.
    std::vector<u64> indices;
    for (auto i = 0u; i < length; i++)
    {
      indices.push_back(p2Start + i - 1);
    }

    // Now work back down our steps, adjusting the indices that are within the step down.
    while (stepCount > 0)
    {
      stepCount--;
      for (auto &i : indices)
      {
        if (i >= stepStart)
        {
          i = stepStart - i + 2 * stepCount;
        }
      }

      stepStart -= stepCount;
    }

    // Build the string and print
    std::string p2;
    for (auto i : indices)
      p2 += seed[i];
    std::print("Part 2: {}\n", p2);
  }
}
