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

    std::unordered_map<std::string, s32> nodeIndices;
    // Ensure these indices get into the columns we expect them in (otherwise we don't care where nodes live, except
    //  that they're consistent)
    nodeIndices.insert({"SHOVEL", 0});
    nodeIndices.insert({"X", 1});

    struct PosData
    {
      s32 node;
      Type type;
      Vec2<s32> pos;
      s32 relativeTo = -1;
      s32 other = -1;
    };


    auto EnsureNode =
      [&](const auto &name)
      {
        auto res = nodeIndices.insert({name, s32(nodeIndices.size())});
        return res.first->second;
      };

    std::vector<PosData> datas;
    for (auto text : ReadFileLines(path))
    {
      auto splits = Split(text, ", ", KeepEmpty::No);
      PosData d;
      d.node = EnsureNode(splits[0]);
      if (splits[2] == "at")
      {
        d.type = Type::At;
        d.pos = { AsS32(splits[3]), AsS32(splits[4]) };
        datas.push_back(d);
      }
      else if (splits[2] == "between")
      {
        d.type = Type::Between;
        d.relativeTo = EnsureNode(splits[3]);
        d.other = EnsureNode(splits[5]);
        datas.push_back(d);
      }
      else
      {
        d.type = Type::Rel;
        d.relativeTo = EnsureNode(splits[5]);
        d.pos = { AsS32(splits[2]), AsS32(splits[3]) };
        datas.push_back(d);
      }
    }

    // + 2 to width for the x and y coordinates
    Array2D<s64> matrix { ssz(nodeIndices.size() + 2), datas.size() };

    s64 rowIndex = 0;
    for (auto &dat : datas)
    {
      switch (dat.type)
      {
      case Type::At:
        matrix[dat.node, rowIndex] = 1;
        matrix[matrix.Width() - 2, rowIndex] = dat.pos.x;
        matrix[matrix.Width() - 1, rowIndex] = dat.pos.y;
        break;
      case Type::Rel:
        matrix[dat.node, rowIndex] = 1;
        matrix[dat.relativeTo, rowIndex] = -1;
        matrix[matrix.Width() - 2, rowIndex] = dat.pos.x;
        matrix[matrix.Width() - 1, rowIndex] = dat.pos.y;
        break;
      case Type::Between:
        matrix[dat.node, rowIndex] = 2;
        matrix[dat.relativeTo, rowIndex] = -1;
        matrix[dat.other, rowIndex] = -1;
        break;
      }

      rowIndex++;
    }

    // Time to do a half-assed gaussian elimination
    s64 solvedRowCount = 0;
    for (auto elimColIdx = 0; elimColIdx < matrix.Width() - 2; elimColIdx++)
    {
      // Find the first row (past the "solved" ones) with a value at this column.
      std::optional<s64> foundRow;
      for (auto y = solvedRowCount; y < matrix.Height(); y++)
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


      // Now do the elimination, subtracting row from any after it
      auto elimRow = matrix.GetRowAsSpan(*foundRow);
      for (auto y = 0; y < matrix.Height(); y++)
      {
        // Obviously don't eliminate the row we're currently working with.
        if (y == *foundRow) continue;

        auto row = matrix.GetRowAsSpan(y);
        if (row[usz(elimColIdx)] == 0) continue;

        // We want to keep things integral so scale the rows before elimination to get them to have the same common
        //  multiple.
        auto lcm = LeastCommonMultiple(
          std::abs(row[usz(elimColIdx)]),
          std::abs(elimRow[usz(elimColIdx)]));
        auto dstMul = lcm / row[usz(elimColIdx)];
        auto srcMul = lcm / elimRow[usz(elimColIdx)];

        // Do the actual row elimination.
        for (auto i = 0u; i < row.size(); i++)
          row[i] = row[i] * dstMul - elimRow[i] * srcMul;
      }

      // Swap this to the next-highest solved row so that the next column iteration will ignore this one when finding
      //  a row to eliminate.
      std::ranges::swap_ranges(matrix.GetRowAsSpan(solvedRowCount), elimRow);
      solvedRowCount++;
    }

    // We ensured that the answers for parts 1 and 2 correspond to the first and second column (and row).
    std::print(
      "Part 1: {},{}\n",
      matrix[matrix.Width() - 2, 0]/matrix[0, 0],
      matrix[matrix.Width() - 1, 0]/matrix[0, 0]);
    std::print(
      "Part 2: {},{}\n",
      matrix[matrix.Width() - 2, 1]/matrix[1, 1],
      matrix[matrix.Width() - 1, 1]/matrix[1, 1]);
  }
}
