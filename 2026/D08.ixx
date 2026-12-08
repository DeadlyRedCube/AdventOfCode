module;

#include <cassert>
export module D08;

import Util;

export namespace D08
{
  std::string GetPass(const std::string &seed, u64 passwordStartOneBased, u64 passwordLength)
  {
    // Make a list of the indices we care about.
    std::vector<u64> indices;
    for (auto i = 0u; i < passwordLength; i++)
      indices.push_back(passwordStartOneBased + i - 1);

    // The initial max index is the last entry in the list.
    u64 maxIndex = indices.back();

    while (maxIndex >= seed.size())
    {
      // The length of the string after N steps is N(N+1)/2 + seed.size() (it's the closed form of the arithmetic
      //  series), and solving for N we get:
      auto stepCount = u64(std::ceil(0.5*(std::sqrt(f64(8*((maxIndex + 1)- seed.size()) + 1)) - 1)));

      // The start index for this step is the same above, but for N - 1, which becomes the following:
      auto stepStart = (stepCount - 1)*stepCount/2 + seed.size();

      // Now update any indices that are in range (they may not all be).
      maxIndex = 0;
      {
        stepCount--;
        for (auto &i : indices)
        {
          if (i >= stepStart)
            i = stepStart - i + 2 * stepCount;
          maxIndex = std::max(i, maxIndex);
        }
      }
    }

    // Build the resulting string from the seed
    std::string result;
    for (auto i : indices)
      result += seed[i];
    return result;
  }

  void Run(const char *path)
  {
    auto lines = ReadFileLines(path);
    auto seed = Split(lines[0], " ", KeepEmpty::No)[1];
    auto start = AsU64(Split(lines[1], " ", KeepEmpty::No)[2]);
    auto length = AsU64(Split(lines[2], " ", KeepEmpty::No)[2]);

    std::print("Part 1: {}\n", GetPass(seed, start, length));
    std::print("Part 2: {}\n", GetPass(seed, 100'000'000'000'000u + start, length));
  }
}
