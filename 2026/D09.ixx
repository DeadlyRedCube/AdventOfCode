module;

#include <cassert>
export module D09;

import Util;

export namespace D09
{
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

  Type NextType(Type t)
  {
    switch (t)
    {
    case Obstruction:
    default:
      assert(false);
      [[fallthrough]];
    case Open:
      return UL;
    case UL:
      return UR;
    case UR:
      return BL;
    case BL:
      return BR;
    case BR:
      return HEdge;
    case HEdge:
      return VEdge;
    case VEdge:
      return Open;
    }
  }

  using Vec = Vec2<s32>;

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

  void ProcessGrid(Array2D<char> &grid)
  {
    while (true)
    {
      // Step 1: try to find areas where it's obvious what the next thing should be:
      //  - Has two inputs into it
      //  - Has two blocked edges
      bool modified = false;
      grid.ForEach<s32>(
        [&](s32 x, s32 y, auto &v)
        {
          if (v != Open)
            return;
          Side cons = None;
          Side obst = None;

          {
            auto p = grid[OOBZero{x - 1, y}];
            auto c= ConsFromType(Type(p));
            if (c & Right)
              cons = Side(cons | Left);
            else if (p != Open)
              obst = Side(obst | Left);
          }
          {
            auto p = grid[OOBZero{x + 1, y}];
            auto c= ConsFromType(Type(p));
            if (c & Left)
              cons = Side(cons | Right);
            else if (p != Open)
              obst = Side(obst | Right);
          }
          {
            auto p = grid[OOBZero{x, y - 1}];
            auto c= ConsFromType(Type(p));
            if (c & Bottom)
              cons = Side(cons | Top);
            else if (p != Open)
              obst = Side(obst | Top);
          }
          {
            auto p = grid[OOBZero{x, y + 1}];
            auto c= ConsFromType(Type(p));
            if (c & Top)
              cons = Side(cons | Bottom);
            else if (p != Open)
              obst = Side(obst | Bottom);
          }

          switch (s32(obst))
          {
          case Left | Top:
            v = UL;
            break;
          case Left | Right:
            v = VEdge;
            break;
          case Left | Bottom:
            v = BL;
            break;
          case Right | Top:
            v = UR;
            break;
          case Top| Bottom:
            v = HEdge;
            break;
          case Right| Bottom:
            v = BR;
            break;
          }

          switch (s32(cons))
          {
          case Left | Top:
            v = BR;
            break;
          case Left | Right:
            v = HEdge;
            break;
          case Left | Bottom:
            v = UR;
            break;
          case Right | Top:
            v = BL;
            break;
          case Top| Bottom:
            v = VEdge;
            break;
          case Right| Bottom:
            v = UL;
            break;
          }

          modified |= (v != Open);
        });
      if (!modified) break;
    }
  }

  void Run(const char *path)
  {
    auto grid = ReadFileAsCharArray2D(path);
    ProcessGrid(grid);

    u64 time = 0;
    grid.ForEach<u32>(
      [&](u32 x, u32 y, auto v)
      {
        auto base = BasePrintTime(Type(v));
        u64 factor = 1 + x * 1000 + y;
        time += base * factor;
      });

    std::print("Part 1: {}\n", time);

    while (true)
    {
      // Try to find a spot that's forced
      for (auto y = 0; y < grid.Height(); y++)
      {
        for (auto x = 0; x < grid.Width(); x++)
        {
          auto pos = Vec{x, y};
          auto v = grid[x, y];
          if (v != Open)
            continue;

          // How many ways are valid from here?
          Side openExits {};
          Side forcedExits {};
          {
            auto n = grid[OOBZero{pos + Vec2{-1, 0}}];
            if (n == Open)
              openExits = Side(openExits | Left);
            else if (ConsFromType(Type(n)) & Right)
              forcedExits = Side(forcedExits | Left);
          }
          {
            auto n = grid[OOBZero{pos + Vec2{1, 0}}];
            if (n == Open)
              openExits = Side(openExits | Right);
            else if (ConsFromType(Type(n)) & Left)
              forcedExits = Side(forcedExits | Right);
          }
          {
            auto n = grid[OOBZero{pos + Vec2{0, -1}}];
            if (n == Open)
              openExits = Side(openExits | Top);
            else if (ConsFromType(Type(n)) & Bottom)
              forcedExits = Side(forcedExits | Top);
          }
          {
            auto n = grid[OOBZero{pos + Vec2{0, 1}}];
            if (n == Open)
              openExits = Side(openExits | Bottom);
            else if (ConsFromType(Type(n)) & Top)
              forcedExits = Side(forcedExits | Bottom);
          }

          // If there are no exits that are forced we can't possibly force it on this try.
          if (forcedExits == None)
            continue;

          assert(std::popcount(u32(forcedExits)) == 1);
          assert(std::popcount(u32(openExits)) >= 2);

          for (auto e : { Left, Right, Top, Bottom })
          {
            if (!(openExits & e))
              continue;

            auto dir = DirFromSide(e);

            auto newPos = pos + dir;
            for (auto o : { Left, Right, Top, Bottom })
            {
              auto prevDir = -DirFromSide(o);
              auto tracePos = newPos - DirFromSide(o);
              if (ConsFromType(Type(grid[OOBZero{tracePos}])) & o)
              {
                // Trace through to see if we hit our original position again
                while (grid[tracePos] != Open)
                {
                  auto newDir = TraceDir(Type(grid[tracePos]), prevDir);
                  tracePos += newDir;
                  prevDir = newDir;
                  if (tracePos == pos)
                  {
                    openExits = Side(openExits & ~e);
                    break;
                  }
                }
              }
            }
          }

          if (std::popcount(u32(openExits)) == 1)
          {
            // FORCED
            auto piece = Open;
            switch (s32(openExits | forcedExits))
            {
            case Left | Top:
              piece = BR;
              break;
            case Left | Right:
              piece = HEdge;
              break;
            case Left | Bottom:
              piece = UR;
              break;
            case Right | Top:
              piece = BL;
              break;
            case Top| Bottom:
              piece = VEdge;
              break;
            case Right| Bottom:
              piece = UL;
              break;
            }
            assert(piece != Open);

            grid[pos] = piece;
            ProcessGrid(grid);
            u32 openCount = 0;
            grid.ForEach<s32>(
              [&](s32, s32, auto v)
              {
                if (v == Open) openCount++;
              });
            if (openCount == 0) goto DoneP2;
          }

        }
      }
    }

    DoneP2:;
    time = 0;
    grid.ForEach<u32>(
      [&](u32 x, u32 y, auto v)
      {
        auto base = BasePrintTime(Type(v));
        u64 factor = 1 + x * 1000 + y;
        time += base * factor;
      });

    std::print("Part 2: {}\n", time);

    /*std::vector<Try> tries;
    tries.push_back({ grid, {0, 0}, {0, 0}, 0});
    // Trace this to the end
    while (tries.back().grid[tries.back().pos] != Open
      && tries.back().grid[tries.back().pos] != Obstruction)
    {
      auto newDir = TraceDir(Type(tries.back().grid[tries.back().pos]), tries.back().prevDir);
      tries.back().pos += newDir;
      tries.back().prevDir = newDir;
      tries.back().traceLength++;
    }

    while (true)
    {
      auto &t = tries.back();

      for (auto y = 0; y < t.grid.Height(); y++)
      {
        for (auto x = 0; x < t.grid.Width(); x++)
        {
          auto v = grid[x, y];
          if (v != Open)
            continue;

          // How many ways are valid from here?
          Side openExits {};
          Side forcedExits {};
          {
            auto n = t.grid[OOBZero{t.pos + Vec2{-1, 0}}];
            if (n == Open)
              openExits = Side(openExits | Left);
            else if (ConsFromType(Type(n)) & Right)
              forcedExits = Side(forcedExits | Left);
          }
          {
            auto n = t.grid[OOBZero{t.pos + Vec2{1, 0}}];
            if (n == Open)
              openExits = Side(openExits | Right);
            else if (ConsFromType(Type(n)) & Left)
              forcedExits = Side(forcedExits | Right);
          }
          {
            auto n = t.grid[OOBZero{t.pos + Vec2{0, -1}}];
            if (n == Open)
              openExits = Side(openExits | Top);
            else if (ConsFromType(Type(n)) & Bottom)
              forcedExits = Side(forcedExits | Top);
          }
          {
            auto n = t.grid[OOBZero{t.pos + Vec2{0, 1}}];
            if (n == Open)
              openExits = Side(openExits | Bottom);
            else if (ConsFromType(Type(n)) & Top)
              forcedExits = Side(forcedExits | Bottom);
          }

          // Don't even try with this.
          if (forcedExits == None)
            continue;

          assert(std::popcount(forcedExits) == 1);

          for (auto e : { Left, Right, Top, Bottom })
          {
            if (!openExits & e)
              continue;

            auto dir = DirFromSide(e);
            std::vector<Vec> steps;
            u64 traceCount = 0;
            while (true)
            {

            }
          }
        }
      }

      // Found a place that's forced
    }

    time = 0;
    tries.back().grid.ForEach<s32>(
      [&](s32 x, s32 y, auto v)
      {
        auto base = BasePrintTime(Type(v));
        u64 factor = 1 + x * 1000 + y;
        time += base * factor;
      });

    std::print("Part 2: {}\n", time);*/
  }
}
