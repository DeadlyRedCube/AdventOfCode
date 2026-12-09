module;

#include <cassert>
export module D09;

import Util;

export namespace D09
{
  using Vec = Vec2<s32>;

  enum Type : char
  {
    Open = '.',
    Obstruction = '#',
    HEdge = '-',
    VEdge = '|',
    UL = 'F',
    UR = '7',
    BL = 'L',
    BR = 'J',
  };

  enum Side
  {
    None = 0,
    Top = 1,
    Left = 2,
    Right = 4,
    Bottom = 8,
  };


  // Get the connections that a given space has (Open has no connections because it's not a trace)
  Side ConsFromType(Type t)
  {
    switch (t)
    {
    case Open:
    case Obstruction:
    default:
      return None;
    case HEdge:
      return Side(Left | Right);
    case VEdge:
      return Side(Top | Bottom);
    case UL:
      return Side(Right | Bottom);
    case UR:
      return Side(Left | Bottom);
    case BL:
      return Side(Top | Right);
    case BR:
      return Side(Top | Left);
    }
  }

  // Get the base print time for a given space.
  u64 BasePrintTime(Type t)
  {
    switch (t)
    {
    case Open:
    case Obstruction:
    default:
      return 0;
    case VEdge:
      return 2;
    case HEdge:
      return 3;
    case UL:
      return 5;
    case UR:
      return 7;
    case BL:
      return 11;
    case BR:
      return 13;
    }
  }

  // Get a vector direction for a given side.
  Vec DirFromSide(Side s)
  {
    switch (s)
    {
    case None:
    default:
      assert(false);
      [[fallthrough]];
    case Left:
      return {-1, 0};
    case Right:
      return {1, 0};
    case Top:
      return {0, -1};
    case Bottom:
      return {0, 1};
    }
  }

  // Given a space and an incoming direction, return the direction we'd move along this trace to leave.
  Vec TraceDir(Type t, Vec prevDir)
  {
    switch(t)
    {
    case Obstruction:
    case Open:
    default:
      assert(false);
      return Vec{0,0};
    case HEdge: return (prevDir == Vec{-1,  0}) ? Vec{-1,  0} : Vec{ 1, 0};
    case VEdge: return (prevDir == Vec{ 0, -1}) ? Vec{ 0, -1} : Vec{ 0, 1};
    case UL:    return (prevDir == Vec{-1,  0}) ? Vec{ 0,  1} : Vec{ 1, 0};
    case UR:    return (prevDir == Vec{ 1,  0}) ? Vec{ 0,  1} : Vec{-1, 0};
    case BL:    return (prevDir == Vec{-1,  0}) ? Vec{ 0, -1} : Vec{ 1, 0};
    case BR:    return (prevDir == Vec{ 1,  0}) ? Vec{ 0, -1} : Vec{-1, 0};
    }
  }

  Side Opposite(Side s)
  {
    switch(s)
    {
    case None:
    default:
      assert(false);
      return None;
    case Left: return Right;
    case Right: return Left;
    case Top: return Bottom;
    case Bottom: return Top;
    }
  }

  // Take a list of side flags and return the type that matches it (or Open if there's no match)
  Type TypeFromCons(Side cons)
  {
    switch (s32(cons))
    {
    case Left | Top: return BR;
    case Left | Right: return HEdge;
    case Left | Bottom: return UR;
    case Right | Top: return BL;
    case Top | Bottom: return VEdge;
    case Right | Bottom: return UL;
    }
    return Open;
  }

  // Check to see which exits from the current position are "forced" (they have incoming trace edges), and which ones
  //  are "open" (i.e. the corresponding neighbor is a '.')
  std::pair<Side, Side> GetForcedAndOpenExits(const Array2D<char> &grid, Vec pos)
  {
    Side openExits {};
    Side forcedExits {};
    for (auto dir : { Left, Right, Top, Bottom })
    {
      auto n = grid[OOBZero{pos + DirFromSide(dir)}];
      if (n == Open)
        openExits = Side(openExits | dir);
      else if (ConsFromType(Type(n)) & Opposite(dir))
        forcedExits = Side(forcedExits | dir);
    }

    return {forcedExits, openExits};
  }

  Type TryGetTypeFromForcedAndOpenExits(Side forced, Side open)
  {
    // Try just the forced exits first.
    auto v = TypeFromCons(forced);

    // If that didn't make a connection, then try all the exits combined
    if (v == Open)
      v = TypeFromCons(Side(forced | open));
    return v;
  }

  // Calculate the time to print the circuit.
  s64 CalculateTime(Array2D<char> &grid)
  {
    s64 time = 0;
    grid.ForEach<s32>(
      [&](s32 x, s32 y, auto v)
      {
        auto base = BasePrintTime(Type(v));
        s64 factor = 1 + x * 1000 + y;
        time += base * factor;
      });
    return time;
  }

  void Run(const char *path)
  {
    auto grid = ReadFileAsCharArray2D(path);

    struct OpenT
    {
      Vec v;
      bool remove = false;
    };

    // A list of all of the open spaces ('.') in the grid. This could probably be more efficient if done as a priority
    //  queue or something, but meh, it runs fast enough for now.
    std::vector<OpenT> opens;

    // Make a list of all of the open spaces.
    grid.ForEach<s32>(
      [&](s32 x, s32 y, auto v)
      {
        if (v == Open) opens.push_back({Vec{x, y}});
      });

    // Part 1: try to place things where they're forced to be, directly.
    while (true)
    {
      for (auto &op : opens)
      {
        auto pos = op.v;

        // "Forced exits" are sides where there's an incoming connection from something, "open exits" are sides where
        // there's just open space. Anything else is blocked.
        auto [forcedExits, openExits] = GetForcedAndOpenExits(grid, pos);
        if (auto v = TryGetTypeFromForcedAndOpenExits(forcedExits, openExits); v != Open)
        {
          // The combination of forced and open exits locks in a connection here, so update it.
          grid[pos] = v;

          // Mark this for removal (we'll do an erase_if, which is an efficient way to remove a scattered group)
          op.remove = true;
        }
      }

      // Track the original size and then remove anything we marked as such.
      auto origSize = opens.size();
      std::erase_if(opens, [&](auto &v) { return v.remove; });

      // If nothing was removed, then we didn't do anything on this run-through, so we've done all we can.
      if (origSize == opens.size())
        break;
    }

    std::print("Part 1: {}\n", CalculateTime(grid));

    // Part 2: Need to fill the whole thing. "Luckily" there is always at least one spot in the grid where there is
    //  only one way to place without closing the loop early, so just do that.
    while (!opens.empty())
    {
      for (auto &op : opens)
      {
        auto pos = op.v;

        // Check the various exits, and if they make a connection, we can move on.
        auto [forcedExits, openExits] = GetForcedAndOpenExits(grid, pos);
        if (auto v = TryGetTypeFromForcedAndOpenExits(forcedExits, openExits); v != Open)
        {
          grid[pos] = v;
          op.remove = true;
          continue;
        }

        // If there are no exits that are forced we can't possibly force it on this try. Also, any forceable square
        //  can have at most 2 open exits (one is good and one would close the loop too early)
        if (forcedExits == None
          || std::popcount(u32(openExits)) > 2)
        {
          continue;
        }

        // We've filtered out 0 and 2, and there should not ever be more than 2, so the only possible answer here is 1.
        assert(std::popcount(u32(forcedExits)) == 1);
        assert(std::popcount(u32(openExits)) == 2);

        for (auto e : { Left, Right, Top, Bottom })
        {
          // Skip exits that aren't open.
          if (!(openExits & e))
            continue;

          // Check around the new position to see if any side would force a connection and, if so, test whether the
          //  connection would loop back to our current spot. If it *does* then we shouldn't choose this direction.
          auto newPos = pos + DirFromSide(e);
          for (auto o : { Left, Right, Top, Bottom })
          {
            auto prevDir = -DirFromSide(o);
            auto tracePos = newPos - DirFromSide(o);
            if (ConsFromType(Type(grid[OOBZero{tracePos}])) & o)
            {
              // Trace through to see if we hit our original position again.
              while (grid[tracePos] != Open)
              {
                auto newDir = TraceDir(Type(grid[tracePos]), prevDir);
                tracePos += newDir;
                prevDir = newDir;
                if (tracePos == pos)
                {
                  // We traced back to our start so this closes the loop too early.
                  openExits = Side(openExits & ~e);
                  break;
                }
              }
            }
          }
        }

        if (std::popcount(u32(openExits)) == 1)
        {
          // This has one forced and one (valid) open exit, which means we can make a connection here!
          auto piece = TypeFromCons(Side(openExits | forcedExits));
          assert(piece != Open);

          grid[pos] = piece;
          op.remove = true;
        }
      }

      // Remove all of the elements we marked for removal!
      std::erase_if(opens, [&](auto &v) { return v.remove; });
    }

    std::print("Part 2: {}\n", CalculateTime(grid));
  }
}
