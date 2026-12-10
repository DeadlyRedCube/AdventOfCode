module;

#include <cassert>
export module D10;

import Util;

export namespace D10
{
  using Vec = Vec2<s32>;
  void Run(const char *path)
  {
    auto lines = ReadFileLines(path);
    lines.push_back(std::string{});
    std::vector<Array2D<char>> grids;

    u32 gridStart = 0;
    for (u32 i = 0; i < lines.size(); i++)
    {
      if (lines[i].empty())
      {
        grids.emplace_back(lines[gridStart].size(), i - gridStart);
        for (auto y = 0; y < grids.back().Height(); y++)
        {
          std::ranges::copy(lines[u32(gridStart + y)], grids.back().GetRowAsSpan(y).begin());
        }

        gridStart = i + 1;
      }
    }

    // these are all just pathfinding
    s64 p1 = 1;
    s64 p2 = 1;
    for (auto &grid : grids)
    {
      s32 subWidth = 0;
      for (auto x = 2; x < grid.Width(); x++)
      {
        if (grid[x, 1] == '@')
        {
          subWidth = x - 2;
          break;
        }
      }

      s32 subCount = s32((grid.Width() - 1) / (subWidth + 1));
      Array2D<s32> distances { grid.Width(), grid.Height() };
      {
        u64 subSum = 0;
        for (auto subI = 0; subI < subCount; subI++)
        {
          auto xStart = subI*(subWidth + 1) + 1;
          [[maybe_unused]] auto xEnd = xStart + subWidth - 1;
          assert((grid[xStart, 1] == '@'));
          assert((grid[xEnd, grid.Height() - 2] == 'S'));

          distances[xEnd, grid.Height() - 2] = 0;
          std::queue<Vec> posQueue;
          posQueue.push(Vec{xEnd, s32(grid.Height() - 2)});

          while (!posQueue.empty())
          {
            auto p = posQueue.front();
            posQueue.pop();

            for (auto d : {Vec{-1, 0}, Vec{1,0}, Vec{0, -1}, Vec{0, 1}})
            {
              auto np = p + d;
              if (grid[np] != '#' && distances[np] == 0)
              {
                distances[np] = distances[p] + 1;
                if (grid[np] == '@' )
                {
                  subSum += (distances[p] + 1);
                }
                posQueue.push(np);
              }
            }
          }
        }

        p1 *= subSum;
      }

      // I KNEW IT! I KNEW WHAT P2 WOULD BE AND ALSO HOW DO I SOLVE THIS
      struct P2State
      {
        std::vector<Vec> ps;
        s64 moveCount = 0;
        s32 maxDistance = 0;
        s64 totalDistance = 0;

        bool operator < (const P2State &b) const noexcept
        {
          return maxDistance + moveCount > b.maxDistance + b.moveCount;
        }
      };

      std::set<std::vector<Vec>> visited;

      std::priority_queue<P2State> q;
      {
        P2State s;
        s.ps.resize(u32(subCount));
        for (auto subI = 0; subI < subCount; subI++)
        {
          s.ps[u32(subI)] = {subI*(subWidth + 1) + 1, 1};
        }

        q.push(std::move(s));
      }

      while (!q.empty())
      {
        auto st = std::move(q.top());
        q.pop();

        if (!visited.insert(st.ps).second)
          continue;

        for (auto d : {Vec{-1, 0}, Vec{1,0}, Vec{0, -1}, Vec{0, 1}})
        {
          auto nst = st;
          nst.moveCount++;
          nst.totalDistance = 0;
          nst.maxDistance = 0;
          bool allS = true;
          for (auto &p : nst.ps)
          {
            if (grid[p + d] != '#')
              p += d;
            if (grid[p] != 'S')
              allS = false;
            nst.totalDistance += distances[p];
            nst.maxDistance = std::max(nst.maxDistance, distances[p]);
          }

          if (std::ranges::equal(st.ps, nst.ps))
            continue;

          if (allS)
          {
            p2 *= nst.moveCount;
            goto DoneP2;
          }

          if (!visited.contains(nst.ps))
            q.push(std::move(nst));
        }
      }

    DoneP2:;
    }

    std::print("Part 1: {}\n", p1);
    std::print("Part 2: {}\n", p2);

  }
}
