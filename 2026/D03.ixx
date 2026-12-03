export module D03;

import Util;

export namespace D03
{
  void Run(const char *path)
  {
    auto grid = ReadFileAsCharArray2D(path);

    u32 p1Count = 0;
    u32 p2Count = 0;
    for (auto y = 0; y < grid.Height() - 1; y++)
    {
      for (auto x = 0; x < grid.Width() - 1; x++)
      {
        if (grid[x, y] != '#') continue;

        for (auto d1 = 1, d1End = std::min({x + 1, s32(grid.Width()) - x, (s32(grid.Height()) - y + 1) / 2});
          d1 < d1End;
          d1++)
        {
          // Handle the 45-degree diagonal (x, y is at the top)
          if (grid[x + d1, y + d1] == '#'
            && grid[x - d1, y + d1] == '#'
            && grid[x, y + 2*d1] == '#')
          {
            p2Count++;
          }
        }

        for (auto d1 = 1, d1End = s32(std::min(grid.Width() - x, grid.Height() - y));
          d1 < d1End;
          d1++)
        {
          // These are the unrotated squares
          if (grid[x + d1, y] == '#'
           && grid[x + d1, y + d1] == '#'
           && grid[x, y + d1] == '#')
          {
            p1Count++;
            p2Count++;
          }

          // Handle all clockwise squares (0 < angle < 45 deg)
          for (auto d2 = 1, d2End = std::min({d1, x+1, s32(grid.Height()) - y - d1});
            d2 < d2End;
            d2++)
          {
            if (grid[x + d1, y + d2] == '#'
             && grid[x - d2, y + d1] == '#'
             && grid[x + d1 - d2, y + d1 + d2] == '#')
            {
              p2Count++;
            }
          }

          // Handle all counter-clockwise squares
          for (auto d2 = 1, d2End = std::min({d1, y + 1, s32(grid.Width()) - x - d1});
            d2 < d2End;
            d2++)
          {
            if (grid[x + d1, y - d2] == '#'
             && grid[x + d2, y + d1] == '#'
             && grid[x + d1 + d2, y + d1 - d2] == '#')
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
