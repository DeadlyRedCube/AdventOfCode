module;

#include <cassert>
export module D04;

import Util;

export namespace D04
{
  u32 TestBarcode(const std::string &code)
  {
    // Test every instruction count up to but not including the code's length.
    for (auto instructionCount = 1u; instructionCount < code.size(); instructionCount++)
    {
      // For every instruction index, we're going to check that there is only one valid (non-?) value for the given
      // instruction count.
      for (auto instructionIndex = 0u; instructionIndex < instructionCount; instructionIndex++)
      {
        char testCh = '?';
        for (auto i = instructionIndex; i < code.size(); i += instructionCount)
        {
          if (code[i] == '?' || code[i] == testCh)
            continue; // Matches what we have (or matches anything), so we're good here.
          if (testCh == '?')
            testCh = code[i]; // Now we commit to this instruction being a specific value from heere out.
          else
            goto Failed; // Didn't match, try the next instruction count.
        }
      }

      // If we got here, we didn't hit any failures so this instruction count is good.
      return instructionCount;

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
      p1 += TestBarcode(line);
    }

    std::print("Part 1: {}\n", p1);
    std::print("Part 2: {}\n", TestBarcode(full));
  }
}
