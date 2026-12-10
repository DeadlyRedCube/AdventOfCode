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
      std::vector<s32> subStarts;
      Array2D<s32> distances { grid.Width(), grid.Height() };
      {
        u64 subSum = 0;
        for (auto subI = 0; subI < subCount; subI++)
        {
          auto xStart = subI*(subWidth + 1) + 1;
          subStarts.push_back(xStart);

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
                  // For part 1, I jumped out from here to go to the next subI, but I keep going here because I want to
                  //  fill all the spaces with distances for part 2.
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
        // The puzzle data's coordinates juuuuuuuuuuuuust fit, packed, into 64 bits.
        u64 psPacked;
        s32 moveCount;
        s32 heuristic; // max robot distance to a shelter plus move count.

        bool operator < (const P2State &b) const noexcept
        {
          // I accidentally stumbled into the A* algorithm with this.
          return heuristic > b.heuristic;
        }
      };

      auto subDim = subWidth * grid.Height() - 2;

      std::unordered_set<u64> visited;
      std::priority_queue<P2State> q;

      {
        P2State s{};
        s64 mul = 1;
        for (auto subI = 0; subI < subCount; subI++)
        {
          auto p = Vec{subStarts[u32(subI)], 1};
          assert(grid[p] == '@');
          s.heuristic = std::max(s.heuristic, distances[p]);
          mul *= subDim;
        }

        q.push(std::move(s));
      }

      while (!q.empty())
      {
        auto st = std::move(q.top());
        q.pop();

        if (!visited.insert(st.psPacked).second)
          continue;

        for (auto d : {Vec{-1, 0}, Vec{1,0}, Vec{0, -1}, Vec{0, 1}})
        {
          auto nst = st;
          nst.moveCount++;
          nst.heuristic = 0;
          bool allS = true;
          s64 mul = 1;
          for (auto subI = 0; subI < subCount; subI++)
          {
            auto xy = (st.psPacked / mul) % subDim;
            auto y = xy / subWidth + 1;
            auto x = subStarts[u32(subI)] + xy % subWidth;
            auto p = Vec{s32(x), s32(y)};

            if (grid[p + d] != '#')
            {
              p += d;
              nst.psPacked += (d.x + d.y * subWidth) * mul;
            }
            if (grid[p] != 'S')
              allS = false;

            nst.heuristic = std::max(nst.heuristic, distances[p]);
            mul *= subDim;
          }

          nst.heuristic += nst.moveCount;

          if (st.psPacked == nst.psPacked)
            continue;

          if (allS)
          {
            p2 *= nst.moveCount;
            goto DoneP2;
          }

          q.push(std::move(nst));
        }
      }

    DoneP2:;
    }

    std::print("Part 1: {}\n", p1);
    std::print("Part 2: {}\n", p2);

  }
}
