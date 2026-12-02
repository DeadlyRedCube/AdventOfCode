export module D02;

import Util;

export namespace D02
{
  void Run(const char *path)
  {
    constexpr auto ColorCount = 6u;
    u64 p1 = 0;
    u64 counts[ColorCount + 1] {};

    // Start at 'r' in the cycle, which is position '6' to make part 2 cleaner.
    u32 cyclePos = 6;
    for (auto ch : ReadEntireFile(path))
    {
      u32 pos = 0;
      switch (ch)
      {
      case 'r': pos = 6; break;
      case 'o': pos = 1; break;
      case 'y': pos = 2; break;
      case 'g': pos = 3; break;
      case 'b': pos = 4; break;
      case 'v': pos = 5; break;
      }

      counts[pos]++;

      // Add 6 if we need to go to the position we're already at, otherwise go to the (modulo) distance to the next
      // letter.
      p1 += (pos == cyclePos)
        ? ColorCount
        : ((pos + ColorCount - cyclePos) % ColorCount);
      cyclePos = pos;
    }

    std::print("Part 1: {}\n", p1);


    // Every time we switch to a new waypoint we add 6x the number there are, minus 1 (because going from 'r' to 'o' is
    //  5 distance, not 6). Note that this ends up being -1 if there is a missing entry.
    // Start with a count of 1 to counteract the ` - 1` in the first iteration (since we're starting *at* 'r')
    u64 p2 = 1;
    for (auto p = 6u; p > 0; p--)
      p2 += counts[p] * ColorCount - 1;

    std::print("Part 2: {}\n", p2);
  }
}
