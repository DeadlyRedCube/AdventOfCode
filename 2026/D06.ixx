module;

#include <cassert>
export module D06;

import Util;

export namespace D06
{
  void Run(const char *path)
  {
    std::vector<BoundedArray<u32, 4>> connections;

    // Parse the list of connections.
    auto text = ReadEntireFile(path);
    char *next = const_cast<char *>(text.c_str());
    while (true)
    {
      auto src = std::strtoul(next, &next, 10);
      while (true)
      {
        ++next;
        auto dst = std::strtoul(next, &next, 10);

        // Ensure there's enough space for this entry.
        if (auto maxID = std::max(src, dst); maxID >= connections.size())
          connections.resize(maxID + 1);

        if (!std::ranges::contains(connections[src], dst))
          connections[src].Append(dst);
        if (!std::ranges::contains(connections[dst], src))
          connections[dst].Append(src);

        if (*next == '\0')
          goto DoneParsing;

        if ((*next == '\r') || *next == '\n')
        {
          ++next;
          if (*next == '\n')
            ++next;
          break;
        }
      }
    }

  DoneParsing:;

    // Find the corners first, plus count how many grid squares there are (that will tell us the square dimension)
    BoundedArray<u32, 4> corners;
    u32 gridDimSqr = 0;
    for (u32 id = 0; id < connections.size(); id++)
    {
      if (connections[id].IsEmpty())
        continue;
      gridDimSqr++;
      if (connections[id].Count() == 2)
      {
        corners.Append(id);
      }
    }

    assert(corners.Count() == 4);

    // Center is the only value that is "gridDim - 1" manhattan distance from all four corners
    u32 gridDim = u32(std::sqrt(f32(gridDimSqr)));

    // Welp, now on to part 2 where I have to build the grid, which I was avoiding for part 1 lol

    Array2D<u32> gridIDs { gridDim, gridDim };

    // realPos[0] is the position of our target element in the grid, and then [1] through [3] are the positions of
    //  elements with IDs 1-3, respectively..
    Vec2<s32> realPos[4];

    // Also keep track of the elements where we know we've found all but one neighbor.
    std::queue<Vec2<s32>> frontier;

    auto UpdateGrid =
      [&](auto id, auto pos)
      {
        gridIDs[pos] = id;
        if (id >= 1 && id <= 3)
          realPos[id] = pos;
        else if (id == 2026)
          realPos[0] = pos;
        #if DEBUG
          else if (gridDim == 3 && id == 7)
            realPos[0] = pos;
        #endif
      };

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
        assert(connections[cur].Count() <= 3);

        auto newDir = dir;
        auto newPos = pos;
        for (auto c : connections[cur])
        {
          // If the grid already contains this value, we know it already.
          if (gridIDs[pos - prevDir] == c) continue;

          // If it has 4 connections it's not an edge or corner.
          auto &conn = connections[c];
          if (conn.Count() > 3)
          {
            // This is not on the edge, so it's not part of our edge trace, but it will be part of filling in the grid
            //  after this (as all of these edges will only have one unknown neighbor once this edge tracing finishes).
            auto perp = dir.RotateRight();
            auto inPos = pos + perp;
            if (gridIDs[inPos] == 0)
            {
              UpdateGrid(c, inPos);
              frontier.push(inPos);
            }

            // Keep searching!
            continue;
          }

          newPos = pos + dir;

          // We found one of these so let's mark it in our "realPos" list.
          UpdateGrid(c, newPos);

          // Turn the corner if we hit a corner!
          if (conn.Count() == 2)
            newDir = { -dir.y, dir.x };

          cur = c;
        }

        prevDir = std::exchange(dir, newDir);
        pos = newPos;
      }
    }

    while (!frontier.empty())
    {
      auto pos = frontier.front();
      frontier.pop();

      // Find the connection that is the one that isn't placed yet.
      u32 neighbor = 0;
      for (auto c : connections[gridIDs[pos]])
      {
        if (c != gridIDs[pos.x - 1, pos.y]
          && c != gridIDs[pos.x + 1, pos.y]
          && c != gridIDs[pos.x, pos.y - 1]
          && c != gridIDs[pos.x, pos.y + 1])
        {
          neighbor = c;
          break;
        }
      }

      // Possibly there are none!
      if (neighbor == 0)
        continue;

      // Now check every direction for an empty element in the grid
      for (auto dir : { Vec2{ 1, 0 }, Vec2{-1, 0}, Vec2{0, 1}, Vec2{0, -1} })
      {
        if (gridIDs[pos + dir] == 0)
        {
          // This is the unmarked neighbor!
          UpdateGrid(neighbor, pos + dir);
          frontier.push(pos + dir);
          break;
        }
      }
    }

    // Now we have the whole grid so we can find the node at the center for part 1.
    std::print("Part 1: {}\n", gridIDs[gridDim/2, gridDim/2]);

    // These are the given positions from the puzzle.
    #if DEBUG
      const auto pos1 = (gridDim == 3) ? Vec2{11,20} : Vec2{47,30};
      const auto pos2 = (gridDim == 3) ? Vec2{10,22} : Vec2{29,59};
      const auto pos3 = (gridDim == 3) ? Vec2{12,20} : Vec2{56,35};
    #else
      constexpr auto pos1 = Vec2{47,30};
      constexpr auto pos2 = Vec2{29,59};
      constexpr auto pos3 = Vec2{56,35};
    #endif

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
