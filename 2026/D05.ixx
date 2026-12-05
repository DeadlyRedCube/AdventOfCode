export module D05;

import Util;

export namespace D05
{
  void PushButton(const std::string &button, u64 &value)
  {
    u64 origValue = value;

    if (button[0] == 'o')
    {
      // octal
      auto str = std::format("{:o}", value);
      value = AsU64(str);
    }
    else if (button[0] == 'b')
    {
      // bksp
      value /= 10;
    }
    else if (button[0] == '*')
    {
      // multiply
      value *= button[1] - '0';
    }
    else if (button[0] == '/')
    {
      // divide
      value /= button[1] - '0';
    }
    else if (button.contains('-'))
    {
      // A->B
      auto str = std::format("{}", value);
      std::replace(str.begin(), str.end(), button[0], button[3]);
      value = AsU64(str);
    }
    else
    {
      // digit
      value = value * 10 + (button[0] - '0');
    }

    if (value >= 10000)
      value = origValue;
  }

  void Run(const char *path)
  {
    u64 p1 = 0;

    auto buttons = Split(ReadEntireFile(path), "[] ", KeepEmpty::No);

    std::set<u64> values;
    for (auto b0I = 0u; b0I < buttons.size(); b0I++)
    {
      u64 value = 0;
      PushButton(buttons[b0I], value);
      for (auto b1I = 0u; b1I < buttons.size(); b1I++)
      {
        u64 v2 = value;
        PushButton(buttons[b1I], v2);
        for (auto b2I = 0u; b2I < buttons.size(); b2I++)
        {
          u64 v3 = v2;
          PushButton(buttons[b2I], v3);
          values.emplace(v3);
        }
      }
    }

    for (auto v : values)
    {
      std::print("{}\n", v);
      p1 += v;
    }

    values.clear();
    values.emplace(0u);
    std::set<u64> newValues;
    while (true)
    {
      for (auto v : values)
      {
        for (auto b : buttons)
        {
          auto v2 = v;
          PushButton(b, v2);
          newValues.insert(v2);
        }
      }

      auto initialCount = values.size();
      values.insert(newValues.begin(), newValues.end());
      if (values.size() == initialCount)
        break;
      newValues.clear();
    }

    u64 p2 = 0;
    for (auto v : values)
    {
      p2 += v;
    }

    std::print("Part 1: {}\n", p1);
    std::print("Part 2: {}\n", p2);
  }
}
