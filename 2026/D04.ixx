module;

#include <cassert>
export module D04;

import Util;

export namespace D04
{
  u32 TestBarcode(const std::string &code)
  {
    std::vector<char> test;
    test.reserve(code.size());
    for (u32 length = 1; length < code.size(); length++)
    {
      // Okay check for repeats of length i by
      test.clear();
      test.resize(length);
      assert(std::ranges::all_of(test, [](auto a) { return a == 0; }));
      for (u32 i = 0; i < code.size(); i++)
      {
        if (code[i] == '?') continue;

        auto &testCh = test[i % length];
        if (testCh == 0) testCh = code[i];
        else if (testCh != code[i]) goto Failed;
      }

      return length;

    Failed:;
    }

    return u32(code.size());
  }

  void Run(const char *path)
  {
    u64 p1 = 0;

    std::string full;
    for (auto line : ReadFileLines(path))
    {
      full += line;
      // Okay how to do this, I think the answer is to check for any overlaps of any length
      p1 += TestBarcode(line);
    }

    std::print("Part 1: {}\n", p1);
    std::print("Part 2: {}\n", TestBarcode(full));
  }
}
