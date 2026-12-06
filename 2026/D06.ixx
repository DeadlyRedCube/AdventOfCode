module;

#include <cassert>
export module D06;

import Util;

export namespace D06
{
  void Run(const char *path)
  {
    std::map<u32, std::set<u32>> connections;
    for (auto &id : ReadFileLines(path))
    {
      auto split = Split(id, "-,", KeepEmpty::No);
      auto src = AsU32(split[0]);
      for (auto &dstStr : split | std::views::drop(1))
      {
        auto dst = AsU32(dstStr);
        connections[src].insert(dst);
        connections[dst].insert(src);
      }
    }

    // Find the corners first!

    std::vector<u32> corners;
    for (auto [k, v] : connections)
    {
      if (v.size() == 2)
        corners.push_back(k);
    }

    assert(corners.size() == 4);

    // Center is the only value that is "gridDim - 1" manhattan distance from all four corners
    u32 gridDim = u32(std::sqrt(f32(connections.size())));

    struct Dists
    {
      u32 ds[4] { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF };
    };

    std::map<u32, Dists> dists;

    for (u32 cornerI = 0; cornerI < corners.size(); cornerI++)
    {
      // Compute all the distances to this corner, but stop once we hit gridDim manhattan distance (anything past that
      //  doesn't matter). Standard breadth-first search.
      dists[corners[cornerI]].ds[cornerI] = 0u;

      std::queue<u32> q;
      q.push(corners[cornerI]);
      while (!q.empty())
      {
        auto n = q.front();
        q.pop();

        auto &dn = dists[n].ds[cornerI];
        for (auto c : connections[n])
        {
          auto &dc = dists[c].ds[cornerI];
          if (dc > dn + 1)
          {
            dc = dn + 1;
            if (dc < gridDim)
              q.push(c);
          }
        }
      }
    }

    // Find the element in the distance list where all the distances are `gridDim - 1`, that's the center.
    for (auto [i, dist] : dists)
    {
      if (std::ranges::all_of(dist.ds, [&](auto v) { return v == gridDim - 1; }))
      {
        std::print("Part 1: {}\n", i);
        break;
      }
    }

    // Welp, now on to part 2 where I have to build the grid, which I was avoiding for part 1 lol

    Array2D<u32> gridIDs { gridDim, gridDim };

    // realPos[0] is the position of our target element in the grid, and then [1] through [3] are the positions of
    //  elements with IDs 1-3, respectively..
    Vec2<s32> realPos[4];

    // Also keep track of the elements where we know we've found all but one neighbor.
    std::queue<Vec2<s32>> nextEdges;
    {
      // Start by marking the first corner.
      u32 cur = corners[0];
      Vec2 pos = {0, 0};
      Vec2 dir = {1, 0};
      auto prevDir = dir;
      gridIDs[pos] = cur;

      // Now step to an arbitrary edge from the first corner, that determines our clockwise direction.
      cur = *connections[cur].begin();
      pos += dir;
      gridIDs[pos] = cur;

      while (cur != corners[0])
      {
        assert(connections[cur].size() <= 3);

        // This is an edge that we'll walk in from once we have all of the edges marked.
        if (connections[cur].size() == 3)
          nextEdges.push(pos);

        for (auto c : connections[cur])
        {
          // If the grid already contains this value, we know it already.
          if (gridIDs[pos - prevDir] == c) continue;

          // If it has 4 connections it's not an edge or corner.
          auto &conn = connections[c];
          if (conn.size() > 3) continue;

          pos += dir;
          gridIDs[pos] = c;

          // We found one of these so let's mark it in our "realPos" list.
          if (c >= 1 && c <= 3)
            realPos[c] = pos;
          else if (c == 2026 || (gridDim == 3 && c == 7))
            realPos[0] = pos;

          prevDir = dir;

          // Turn the corner if we hit a corner!
          if (conn.size() == 2)
            dir = { -dir.y, dir.x };

          cur = c;
          break;
        }
      }
    }

    while (!nextEdges.empty())
    {
      auto pos = nextEdges.front();
      nextEdges.pop();

      // Find the connection that is the one that isn't placed yet.
      u32 neighbor = 0;
      for (auto c : connections[gridIDs[pos]])
      {
        if (c != gridIDs[OOBZero{pos.x - 1, pos.y}]
          && c != gridIDs[OOBZero{pos.x + 1, pos.y}]
          && c != gridIDs[OOBZero{pos.x, pos.y - 1}]
          && c != gridIDs[OOBZero{pos.x, pos.y + 1}])
        {
          neighbor = c;
          break;
        }
      }

      // Possibly there are none!
      if (neighbor == 0)
        continue;

      for (auto dir : { Vec2{ 1, 0 }, Vec2{-1, 0}, Vec2{0, 1}, Vec2{0, -1} })
      {
        if (gridIDs.PositionInRange(pos + dir)
          && gridIDs[pos + dir] == 0)
        {
          // This is the unmarked neighbor!
          gridIDs[pos + dir] = neighbor;
          nextEdges.push(pos + dir);

          // If we found one of the 4 we care about, update realPos.
          if (neighbor >= 1 && neighbor <= 3)
            realPos[neighbor] = pos + dir;
          else if (neighbor == 2026 || (gridDim == 3 && neighbor == 7))
            realPos[0] = pos + dir;

          break;
        }
      }
    }

    // These are the given positions from the puzzle.
    const auto pos1 = (gridDim == 3) ? Vec2{11,20} : Vec2{47,30};
    const auto pos2 = (gridDim == 3) ? Vec2{10,22} : Vec2{29,59};
    const auto pos3 = (gridDim == 3) ? Vec2{12,20} : Vec2{56,35};

    // For every pair of real and virtual deltas between the 3 known points.
    for (auto [real, virt] :
      { std::pair{realPos[1] - realPos[2], pos1 - pos2},
        std::pair{realPos[1] - realPos[3], pos1 - pos3},
        std::pair{realPos[2] - realPos[3], pos2 - pos3}
      })
    {
      // If there's a 0 coordinate we can't figure out the directions.
      if (real.x == 0 || real.y == 0) continue;

      // Also we can't figure out whether x/y are flipped if x and y coordinates have the same magnitude.
      if (std::abs(real.x) == std::abs(real.y)) continue;

      // Figure out the x/y delta in the "virtual" system (from the puzzle) vs the "real" one (in memory)
      Vec2<s32> xDir, yDir;
      if (std::abs(real.x) == std::abs(virt.x))
      {
        // No rotation, just maybe flips
        xDir = (real.x == virt.x) ? Vec2{1, 0} : Vec2{-1, 0};
        yDir = (real.y == virt.y) ? Vec2{0, 1} : Vec2{0, -1};
      }
      else
      {
        // rotation and also maybe flips
        xDir = (real.y == virt.x) ? Vec2{0, 1} : Vec2{0, -1};
        yDir = (real.x == virt.y) ? Vec2{1, 0} : Vec2{-1, 0};
      }

      // Now we can find our target pos relative to any of 1, 2, or 3 (just use 1, arbitrarily)
      auto dN = realPos[0] - realPos[1];
      auto vN = Vec2{Dot(xDir, dN), Dot(yDir, dN)};
      std::print("Part 2: {},{}\n", (pos1 + vN).x, (pos1 + vN).y);
      break;
    }
  }
}
