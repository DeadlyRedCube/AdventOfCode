export module D03;

import Util;

export namespace D03
{
  void Run(const char *path)
  {
    auto grid = ReadFileAsCharArray2D(path);

    u32 p1Count = 0;
    u32 p2Count = 0;
    for (auto y = 0; y < grid.Height(); y++)
    {
      for (auto x = 0; x < grid.Width(); x++)
      {
        if (grid[x, y] != '#') continue;

        for (auto d1 = 1; d1 < (std::min(grid.Width() - x, grid.Height() - y)); d1++)
        {
          if (grid[x + d1, y] == '#'
           && grid[x + d1, y + d1] == '#'
           && grid[x, y + d1] == '#')
          {
            p1Count++;
            p2Count++;
          }

          if (grid[OOBZero{x + d1, y + d1}] == '#'
            && grid[OOBZero{x - d1, y + d1}] == '#'
            && grid[OOBZero{x, y + 2*d1}] == '#')
          {
            p2Count++;
          }

          for (auto d2 = 1; d2 < d1; d2++)
          {
            if (grid[OOBZero{x + d1, y + d2}] == '#'
             && grid[OOBZero{x - d2, y + d1}] == '#'
             && grid[OOBZero{x + d1 - d2, y + d1 + d2}] == '#')
            {
              p2Count++;
            }

            if (grid[OOBZero{x + d1, y - d2}] == '#'
             && grid[OOBZero{x + d2, y + d1}] == '#'
             && grid[OOBZero{x + d1 + d2, y + d1 - d2}] == '#')
            {
              p2Count++;
            }
          }
        }
      }
    }

    std::print("Part 1: {}\n", p1Count);
    std::print("Part 2: {}\n", p2Count);
  }
}
