module;

#include <cassert>
export module D07;

import Util;

export namespace D07
{
  void Run(const char *path)
  {
    enum class Type
    {
      At,
      Rel,
      Between,
    };

    struct PosData
    {
      std::string node;
      Type type;
      Vec2<s64> pos;
      std::string relativeTo;
      std::string other;
    };

    std::vector<PosData> datas;
    std::map<std::string, Vec2<s64>> knownPositions;

    for (auto text : ReadFileLines(path))
    {
      auto splits = Split(text, ", ", KeepEmpty::No);
      PosData d;
      d.node = splits[0];
      if (splits[2] == "at")
      {
        d.type = Type::At;
        d.pos = { AsS64(splits[3]), AsS64(splits[4]) };
        knownPositions[d.node] = d.pos;
        datas.push_back(d);
      }
      else if (splits[2] == "between")
      {
        d.type = Type::Between;
        d.relativeTo = splits[3];
        d.other = splits[5];
        datas.push_back(d);
      }
      else
      {
        d.type = Type::Rel;
        d.relativeTo = splits[5];
        d.pos = { AsS64(splits[2]), AsS64(splits[3]) };
        datas.push_back(d);
      }
    }

    #if 0 // OLD PART 1 FOR REFERENCE
      while (!datas.empty())
      {
        auto it = datas.begin();
        while (it != datas.end())
        {
          auto &d = *it;
          if (!knownPositions.contains(d.relativeTo)
            || (d.type == Type::Between && !knownPositions.contains(d.other)))
          {
            ++it;
            continue;
          }

          if (d.type == Type::Rel)
          {
            knownPositions[d.node] = knownPositions[d.relativeTo] + d.pos;
          }
          else
          {
            knownPositions[d.node] = (knownPositions[d.relativeTo] + knownPositions[d.other]) / 2;
          }

          if (d.node == "SHOVEL") goto FoundShovel;
          it = datas.erase(it);
        }
      }

 FoundShovel:;
      std::print("Part 1: {}, {}\n", knownPositions["SHOVEL"].x, knownPositions["SHOVEL"].y);
    #endif

    // For part 2 we need to solve as a system of linear equations, I guess? Which sucks because I'm bad at this.
    std::map<std::string, s64> allDependencies;
    std::vector<std::string> depStack;
    depStack.push_back("X");
    allDependencies.insert({"X", 0});
    depStack.push_back("SHOVEL");
    allDependencies.insert({"SHOVEL", 1});

    while (!depStack.empty())
    {
      auto d = depStack.back();
      depStack.pop_back();

      for (auto &dat : datas)
      {
        if (dat.node == d || dat.relativeTo == d || dat.other == d)
        {
          if (allDependencies.insert({dat.node, s64(allDependencies.size())}).second)
          {
            depStack.push_back(dat.node);
          }
          if (!dat.relativeTo.empty() && allDependencies.insert({dat.relativeTo, s64(allDependencies.size())}).second)
          {
            depStack.push_back(dat.relativeTo);
          }
          if (!dat.other.empty() && allDependencies.insert({dat.other, s64(allDependencies.size())}).second)
          {
            depStack.push_back(dat.other);
          }
        }
      }
    }

    std::vector<PosData> relevantDats;
    for (auto &dat : datas)
    {
      if (allDependencies.contains(dat.node)
        || allDependencies.contains(dat.relativeTo)
        || allDependencies.contains(dat.other))
      {
        relevantDats.push_back(dat);
      }
    }

    // + 2 for the x and y coordinates
    Array2D<s64> matrix { allDependencies.size() + 2, relevantDats.size() };

    s64 rowIndex = 0;
    for (auto &dat : relevantDats)
    {
      switch (dat.type)
      {
      case Type::At:
        matrix[allDependencies[dat.node], rowIndex] = 1;
        matrix[matrix.Width() - 2, rowIndex] = dat.pos.x;
        matrix[matrix.Width() - 1, rowIndex] = dat.pos.y;
        break;
      case Type::Rel:
        matrix[allDependencies[dat.node], rowIndex] = 1;
        matrix[allDependencies[dat.relativeTo], rowIndex] = -1;
        matrix[matrix.Width() - 2, rowIndex] = dat.pos.x;
        matrix[matrix.Width() - 1, rowIndex] = dat.pos.y;
        break;
      case Type::Between:
        matrix[allDependencies[dat.node], rowIndex] = 2;
        matrix[allDependencies[dat.relativeTo], rowIndex] = -1;
        matrix[allDependencies[dat.other], rowIndex] = -1;
        break;
      }

      rowIndex++;
    }

    // Time to do a half-assed gaussian elimination
    s64 solvedRowCount = 0;
    for (auto elimColIdx = 0; elimColIdx < matrix.Width() - 2; elimColIdx++)
    {
      std::optional<s32> foundRow;
      for (auto y = 0; y < matrix.Height() - solvedRowCount; y++)
      {
        if (matrix[elimColIdx, y] != 0)
        {
          foundRow = y;
          break;
        }
      }

      if (!foundRow)
      {
        // Nothing refers to this column!
        continue;
      }

      // Swap this row to the top as it's the one we're currently solving for
      auto elimRow = matrix.GetRowAsSpan(0);
      std::ranges::swap_ranges(matrix.GetRowAsSpan(*foundRow), elimRow);

      // Make our leading value positive.
      if (matrix[elimColIdx, 0] < 0)
      {
        for (auto &v : elimRow)
          v = -v;
      }

      // Now do the elimination, subtracting row from any after it
      for (auto y = 1; y < matrix.Height(); y++)
      {
        auto row = matrix.GetRowAsSpan(y);
        if (row[usz(elimColIdx)] == 0) continue;

        auto lcm = LeastCommonMultiple(
          std::abs(row[usz(elimColIdx)]),
          elimRow[usz(elimColIdx)]);
        auto dstMul = lcm / row[usz(elimColIdx)];
        auto srcMul = lcm / elimRow[usz(elimColIdx)];

        for (auto [dst, src] : std::views::zip(row, elimRow))
        {
          dst *= dstMul;
          dst -= src * srcMul;
        }
      }

      solvedRowCount++;
      std::ranges::swap_ranges(matrix.GetRowAsSpan(matrix.Height() - solvedRowCount), elimRow);
    }

    for (auto dep : { std::pair{1, "SHOVEL"}, std::pair{2, "X"} })
    {
      auto targetCol = allDependencies[dep.second];
      for (auto y = 0; y < matrix.Height(); y++)
      {
        if(matrix[targetCol, y] != 0)
        {
          std::print(
            "Part {}: {},{}\n",
            dep.first,
            matrix[matrix.Width() - 2, y]/matrix[targetCol, y],
            matrix[matrix.Width() - 1, y]/matrix[targetCol, y]);
        }
      }
    }
  }
}
