module;

#include <cassert>
export module D11;

import Util;

export namespace D11
{
  using Vec = Vec2<s32>;
  void Run(const char *path)
  {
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

    // P1 runs as we parse, but we need to build a list of instructions for P2.
    std::vector<Inst> insts;

    s64 p1 = 2026;
    for (auto line : ReadFileLines(path))
    {
      auto splits = Split(line, "= ", KeepEmpty::No);

      s64 val;
      s64 newAcc = p1;
      if (splits[1][0] == 'a')
      {
        // This is "acc = acc + <num>"
        val = AsS64(splits[3]);
        insts.push_back({ Add, val });
      }
      else
      {
        // This is "acc = <num> - acc", so the operation will add with the negated accumulator.
        val = AsS64(splits[1]);
        newAcc = -p1;
        insts.push_back({ Sub, val });
      }

      if (splits.size() > 4)
      {
        auto cond = AsS64(splits[7]);
        if (splits[6][0] == '<')
        {
          insts.back().cond = LT;
          insts.back().cmp = cond;
          if (p1 >= cond) continue;
        }
        else
        {
          insts.back().cond = GT;
          insts.back().cmp = cond;
          if (p1 <= cond) continue;
        }
      }

      // Do the operation for part 1.
      p1 = newAcc + val;
    }

    std::print("Part 1: {}\n", p1);

    using I = Interval<s64>;

    std::vector<I> intervals;
    std::vector<I> newIntervals;

    // These can get big so reserve a bunch of space to minimize reallocations and copies.
    intervals.reserve(200000);
    newIntervals.reserve(200000);

    // Start with an interval that's just "2026"
    intervals.push_back(I::FromFirstAndLast(2026, 2026));

    for (auto inst : insts | std::views::reverse)
    {
      for (auto after : intervals)
      {
        // Map our "after" range to what would be the input to the instruction if the op ran on the whole thing.
        auto before = (inst.op == Add)
          ? I::FromFirstAndLast(after.First() - inst.val, after.Last() - inst.val)
          : I::FromFirstAndLast(inst.val - after.Last(), inst.val - after.First());

        if (inst.cond == None)
        {
          // No condition, so this range just transforms directly.
          newIntervals.push_back(before);
          continue;
        }

        // If any part of the "before" range was on the correct side of the conditional, keep that range.
        if (auto n = (inst.cond == LT) ? before.PartBefore(inst.cmp) : before.PartAfter(inst.cmp); n.has_value())
          newIntervals.push_back(*n);

        // If any part of the "after" range was on the "incorrect" side of the range (values that wouldn't have passed
        //  the conditional), keep those as well.
        if (auto n = (inst.cond == LT) ? after.PartAfter(inst.cmp - 1) : after.PartBefore(inst.cmp + 1); n.has_value())
          newIntervals.push_back(*n);
      }


      // I originally did a binary insertion and merge into newIntervals as we added new ranges, but it was *wildly*
      // slow. Sorting our temp storage, then pushing into an empty list (merging where relevant) is MUCH faster.
      std::ranges::sort(newIntervals, {}, &I::First);

      intervals.clear();
      intervals.push_back(newIntervals[0]);
      for (auto r : newIntervals | std::views::drop(1))
      {
        if (auto u = r.Union(intervals.back()); u.has_value())
          intervals.back() = *u; // These unioned, so merge them.
        else
          intervals.push_back(r); // No union, so add new.
      }

      // Clear this for next time.
      newIntervals.clear();
    }

    std::print("Part 2: {}\n", Sum(intervals | std::views::transform(&I::Length)));
  }
}
