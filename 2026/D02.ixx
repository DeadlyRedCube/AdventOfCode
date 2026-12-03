export module D02;

import Util;

export namespace D02
{
  void Run(const char *path)
  {
    constexpr auto ColorCount = 6u;
    u64 p1 = 0;

    auto text = ReadEntireFile(path);
    // Start at 'r' in the cycle, which is position '6' to make part 2 cleaner.
    u32 cyclePos = 0;
    for (auto ch : text)
    {
      u32 pos = 0;
      switch (ch)
      {
      case 'r': pos = 0; break;
      case 'o': pos = 1; break;
      case 'y': pos = 2; break;
      case 'g': pos = 3; break;
      case 'b': pos = 4; break;
      case 'v': pos = 5; break;
      }

      // Add 6 if we need to go to the position we're already at, otherwise go to the (modulo) distance to the next
      // letter.
      p1 += (pos == cyclePos)
        ? ColorCount
        : ((pos + ColorCount - cyclePos) % ColorCount);
      cyclePos = pos;
    }

    std::print("Part 1: {}\n", p1);

    // There are 6 colors (max), and if we sort them as rrrrrvvvvbbbbggggyyyoooo, every step (every char in the
    // program) takes 6 steps except for the ones where the letter changes, which has 5 total.
    std::print("Part 2: {}\n", 6*text.length() - 5);
  }
}
