module;

#include <cassert>
export module D11;

import Util;

export namespace D11
{
  using Vec = Vec2<s32>;
  void Run(const char *path)
  {
    s64 acc = 2026;
    enum class Cond
    {
      None,
      LT,
      GT,
    };
    using enum Cond;

    enum class Op
    {
      Add,
      Sub,
    };

    using enum Op;
    struct Inst
    {
      Op op;
      s64 val;
      Cond cond = None;
      s64 cmp;
    };

    std::vector<Inst> insts;

    for (auto line : ReadFileLines(path))
    {
      auto splits = Split(line, "= ", KeepEmpty::No);

      s64 left;
      s64 right;
      if (splits[1][0] == 'a')
      {
        left = acc;
        right = AsS64(splits[3]);
        insts.push_back({ Add, right });
      }
      else
      {
        left = AsS64(splits[1]);
        right = -acc;
        insts.push_back({ Sub, left });
      }

      if (splits.size() > 4)
      {
        auto cond = AsS64(splits[7]);
        if (splits[6][0] == '<')
        {
          insts.back().cond = LT;
          insts.back().cmp = cond;
          if (acc >= cond) continue;
        }
        else
        {
          insts.back().cond = GT;
          insts.back().cmp = cond;
          if (acc <= cond) continue;
        }
      }

      acc = left + right;
    }
    std::print("Part 1: {}\n", acc);

    using I = Interval<s64>;

    std::vector<I> ranges;
    ranges.push_back(I::FromFirstAndLast(2026, 2026));

    std::vector<I> newRanges;

    auto InsertRange =
      [&](I i)
      {
        auto target = std::ranges::lower_bound(newRanges, i.First(), {}, &I::End);
        if (auto u = (target != newRanges.end()) ? target->Union(i) : std::nullopt; u.has_value())
        {
          // There was a union, so merge in place
          *target = u.value();
          for (auto next = target + 1; next != newRanges.end();)
          {
            u = target->Union(*next);
            if (!u.has_value()) break;
            *target = u.value();
            next = newRanges.erase(next);
          }
        }
        else
          { newRanges.insert(target, i); }
      };

    for (auto inst : insts | std::views::reverse)
    {
      for (auto r : ranges)
      {
        I before;
        switch (inst.op)
        {
        case Add: // acc' = v + acc -> acc = acc' - v
          before = I::FromFirstAndLast(r.First() - inst.val, r.Last() - inst.val);
          break;
        case Sub: // acc' = v - acc -> acc = v - acc'
        default:
          before = I::FromFirstAndLast(inst.val - r.Last(), inst.val - r.First());
          break;
        }

        switch (inst.cond)
        {
        case LT:
          if (auto n = before.PartBefore(inst.cmp); n.has_value())
            InsertRange(*n);
          if (auto n = r.PartAfter(inst.cmp - 1); n.has_value())
            InsertRange(*n);
          break;
        case GT:
          if (auto n = before.PartAfter(inst.cmp); n.has_value())
            InsertRange(*n);
          if (auto n = r.PartBefore(inst.cmp + 1); n.has_value())
            InsertRange(*n);
          break;
        case None:
        default:
          // Only one value results from this
          InsertRange(before);
          break;
        }
      }

      std::swap(ranges, newRanges);
      newRanges.clear();
    }

    s64 p2 = 0;
    for (auto v : ranges)
    {
      p2 += v.Length();
    }

    std::print("Part 2: {}\n", p2);
  }
}
