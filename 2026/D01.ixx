export module D01;

import Util;

export namespace D01
{
  void Run(const char *path)
  {
    // auto grid = ReadFileAsCharArray2D(path);
    // for (auto rangeString : Split(ReadFileLines(path)[0], ",", KeepEmpty::No))
    for (auto line : ReadFileLines(path))
    {
    }

    //PrintFmt("Part 1: {}\n", result1);

  }
}
