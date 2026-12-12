module;

#include <cassert>
export module D12;

import Util;

export namespace D12
{
  using Vec = Vec2<s32>;
  enum Dir { N, S, E, W };

  Vec ExitFromDir(Dir d, const Array2D<char> &grid)
  {
    switch (d)
    {
    case N: return { s32(grid.Width() / 2), 0 };
    case S: return { s32(grid.Width() / 2), s32(grid.Height() - 1) };
    case E: return { s32(grid.Width() - 1), s32(grid.Height() / 2) };
    default:
    case W: return { 0, s32(grid.Height() / 2) };
    }
  }

  Vec VecDirFromDir(Dir d)
  {
    switch (d)
    {
    case N: return {0, -1};
    case S: return {0, 1};
    case E: return {1, 0};
    default:
    case W: return {-1, 0};
    }
  }

  Dir Opposite(Dir d)
  {
    switch (d)
    {
    case N: return S;
    case S: return N;
    case E: return W;
    default:
    case W: return E;
    }
  }

  void Run(const char *path)
  {
    struct Room
    {
      Room() = default;
      Room(const Room &) = delete;
      Room &operator=(const Room &) = delete;

      Room(Room &&) noexcept = default;
      Room &operator=(Room &&) noexcept = default;
      char id;

      Array2D<char> recursive;
      Array2D<char> mundane;

      Array2D<s64> costsFromTo { 4, 4 };
      Array2D<s64> newCostsFromTo { 4, 4 };
    };


    std::vector<Room> rooms;
    Array2D<s64> distances;

    auto lines = ReadFileLines(path);
    for (auto lineI = 0u; lineI < lines.size();)
    {
      auto &room = rooms.emplace_back();
      room.id = lines[lineI][6];
      lineI += 2; // skip the empty line

      // Parse the first grid.
      std::vector<std::string> gridLines;
      while (!lines[lineI].empty())
        gridLines.push_back(lines[lineI++]);
      room.recursive = { gridLines[0].size(), gridLines.size() };
      for(auto y = 0; y < room.recursive.Height(); y++)
        std::ranges::copy(gridLines[u32(y)], room.recursive.GetRowAsSpan(y).begin());

      gridLines.clear();

      // empty line, skip it
      lineI++;

      // next grid
      while (!lines[lineI].empty())
        gridLines.push_back(lines[lineI++]);
      room.mundane = { gridLines[0].size(), gridLines.size() };
      for(auto y = 0; y < room.mundane.Height(); y++)
        std::ranges::copy(gridLines[u32(y)], room.mundane.GetRowAsSpan(y).begin());

      // skip the two newlines again
      lineI += 2;

      if (distances.Width() == 0)
      {
         distances = { room.mundane.Width(), room.mundane.Height()};
      }

      // Now test all the "mundane" distances from one exit *out the other side* (i.e. not *to* the exit, *through*
      //  the exit)
      for (auto from : { N, S, E, W })
      {
        distances.Fill(std::numeric_limits<s64>::max());

        std::queue<Vec> frontier;
        distances[ExitFromDir(from, room.mundane)] = 0;
        frontier.push(ExitFromDir(from, room.mundane));
        while (!frontier.empty())
        {
          auto p = frontier.front();
          frontier.pop();
          auto curDist = distances[p];

          for (auto d : { Vec{-1, 0}, Vec{1, 0}, Vec{0, -1}, Vec{0, 1} })
          {
            if (room.mundane[OOBZero(p + d)] == '.' && distances[p + d] == std::numeric_limits<s64>::max())
            {
              distances[p + d] = curDist + 1;
              frontier.push(p + d);
            }
          }
        }

        for (auto to : { N, S, E, W})
        {
          auto d = distances[ExitFromDir(to, room.mundane)];
          room.costsFromTo[int(from), int(to)] = (from == to || d == std::numeric_limits<s64>::max())
            ? std::numeric_limits<s64>::max()
            :  d + 1; // Add 1 to count "move out"
        }
      }
    }

    u32 indexFromID[128];
    for (u32 i = 0; i < rooms.size(); i++)
      indexFromID[rooms[i].id] = i;

    // Okay so this is one of those Advent of Code puzzles where the real data has a property that the sample does not,
    //  which is never my favorite kind, but also for the first time I stumbled into it. Basically, each recursion
    //  level of the true input is only actually passable through the very center, which means the costs can be built
    //  up as you go, starting with the mundane ones.

    auto ExpandRoom =
      [&](auto &room)
      {
        room.newCostsFromTo.Fill(std::numeric_limits<s64>::max());

        struct St
        {
          Vec pos;
          Dir from;
          s64 dist;

          bool operator < (const St &b) const
          {
            return dist > b.dist;
          }
        };

        for (auto outerFrom : { N, S, E, W })
        {
          distances.Fill(std::numeric_limits<s64>::max());

          auto startPos = ExitFromDir(outerFrom, room.recursive);
          distances[startPos] = 0;

          std::priority_queue<St> q;
          q.push({ startPos, outerFrom, 0 });

          while (!q.empty())
          {
            auto st = q.top();
            q.pop();

            const auto &subRoom = rooms[indexFromID[room.recursive[st.pos]]];

            // Check to see if we can exit via any
            for (auto to : { N, S, E, W })
            {
              auto targetPos = st.pos + VecDirFromDir(to);

              // No U Turns
              if (st.from == to)
                continue;

              // no exit? no dice.
              auto cost = subRoom.costsFromTo[int(st.from), int(to)];
              if (cost == std::numeric_limits<s64>::max())
                continue;

              auto newDist = st.dist + cost;
              assert(newDist > 0);

              // Out of bounds? Out of luck (unless this is a center!)
              if (!room.recursive.PositionInRange(targetPos))
              {
                if (to != outerFrom && st.pos == ExitFromDir(to, room.recursive))
                {
                  auto &tgt = room.newCostsFromTo[int(outerFrom), int(to)];
                  tgt = std::min(tgt, newDist);
                }

                continue;
              }

              // We made it to a new spot (there are no cycles in the maze so we're only ever creeping outward).
              //  Store the distance and keep rolling.
              distances[targetPos] = newDist;
              q.push({ targetPos, Opposite(to), newDist });
            }
          }
        }
      };

    // First one is the mundane expansion, the next ones are recursive.
    for (int recursionI = 0; recursionI < 8; recursionI++)
    {
      // Expand every room.
      for (auto &room : rooms)
        ExpandRoom(room);

      // Now use the new costs as the input costs for the next expansion.
      for (auto &room : rooms)
        std::swap(room.newCostsFromTo, room.costsFromTo);
    }

    // For the last one we only need to expand room T.
    auto &roomT = rooms[indexFromID['T']];
    ExpandRoom(roomT);

    s64 p1 = roomT.newCostsFromTo[int(W),int(E)] - 1; // subtract 1 because we calculated cost of stepping *out*
    std::print("Part 1: {}\n", p1);
  }
}
