export module D01;

import Util;

export namespace D01
{
  void Run(const char *path)
  {
    std::array<u32, 1000> idCounts {};
    for (auto id : ReadFileLines(path) | std::views::transform(&AsU32))
      idCounts[id]++;

    // Put the counts first for the sort.
    UnboundedArray<std::pair<u32, u64>> ary;
    for (auto i = 0uz; i < idCounts.size(); i++)
    {
      if (idCounts[i] > 0)
        ary.Append({idCounts[i], i});
    }

    // Rather than sorting everything, just sort the largest 3 elements to the top
    std::ranges::partial_sort(ary, ary.begin() + 3, std::greater{});
    std::print("Part 1: {}\n", ary[0].second * ary[1].second * ary[2].second);

    // Now sort the smallest 3 elements to the top
    std::ranges::partial_sort(ary, ary.begin() + 3);
    std::print("Part 2: {}\n", ary[0].second * ary[1].second * ary[2].second);
  }
}
