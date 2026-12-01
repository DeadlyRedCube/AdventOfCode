export module D01;

import Util;

export namespace D01
{
  void Run(const char *path)
  {
    std::map<u64, u32> ids;
    for (auto id : ReadFileLines(path) | std::views::transform(&AsU64))
      ids[id]++;

    // Reverse the pair order for the vector to make the sort simpler
    UnboundedArray<std::pair<u32, u64>> ary;
    for (auto [id, count] : ids)
      ary.Append({count, id});
    std::ranges::sort(ary, std::greater{});

    std::print("Part 1: {}\n", ary[0].second * ary[1].second * ary[2].second);
    std::print("Part 2: {}\n", ary[Wrapped{-1}].second * ary[Wrapped{-2}].second * ary[Wrapped{-3}].second);
  }
}
