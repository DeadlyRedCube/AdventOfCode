module;

#include <cassert>
export module D05;

import Util;

export namespace D05
{
  enum class ButtonType
  {
    Digit,
    Mul,
    Divide,
    Replace,
    Oct,
    Bksp,
  };

  struct Button
  {
    ButtonType type;
    u8 digit;
    u8 replaceWith;
  };

  u32 PushButton(const Button button, u32 value)
  {
    using enum ButtonType;

    switch (button.type)
    {
    case Digit:
    default:
      return (value >= 1000)
        ? value
        : value * 10 + button.digit;

    case Mul:
      {
        auto res = value * button.digit;
        return (res >= 10000) ? value : res;
      }

    case Divide:
      return value / button.digit;

    case Replace:
      if (value != 0)
      {
        auto outputMultiplier = 1u;
        auto output = 0u;
        while (true)
        {
          auto digit = value % 10;

          if (digit == button.digit)
            digit = button.replaceWith;
          output += digit * outputMultiplier;
          value /= 10;
          if (value == 0)
            return output;
          outputMultiplier *= 10;
        }
      }

      return (button.digit == 0) ? button.replaceWith : value;

    case Oct:
      if (value < 4096 && value != 0)
      {
        auto output = 0u;
        auto outputMultiplier = 1u;
        while (true)
        {
          output += (value & 7) * outputMultiplier;
          value >>= 3;
          if (value == 0)
            return output;
          outputMultiplier *= 10;
        }
      }
      return value;

    case Bksp:
      return value / 10;
    }
  }

  void Run(const char *path)
  {
    std::vector<Button> buttons;
    {
      auto fileText = ReadEntireFile(path);

      // Parse the buttons out of the input file.
      for (auto i = 1u; i < fileText.size();)
      {
        switch (fileText[i])
        {
        case '*':
          buttons.push_back({ .type = ButtonType::Mul, .digit = u8(fileText[i + 1] - '0') });
          i += 5;
          break;
        case '/':
          buttons.push_back({ .type = ButtonType::Divide, .digit = u8(fileText[i + 1] - '0') });
          i += 5;
          break;
        case 'o':
          buttons.push_back({ .type = ButtonType::Oct });
          i += 6;
          break;
        case 'b':
          buttons.push_back({ .type = ButtonType::Bksp });
          i += 7;
          break;
        default:
          assert(fileText[i] >= '0' && fileText[i] <= '9');
          if (fileText[i + 1] == '-')
          {
            buttons.push_back({ .type = ButtonType::Replace, .digit = u8(fileText[i] - '0'), .replaceWith = u8(fileText[i + 3] - '0')});
            i += 7;
          }
          else
          {
            buttons.push_back({ .type = ButtonType::Digit, .digit = u8(fileText[i] - '0') });
            i += 4;
          }
          break;
        }
      }
    }

    bool found[10000] {};
    found[0] = true;
    auto p1 = 0u;

    // For part 2, keep a list of values we haven't tried to continue from yet. We'll start with all the values we find
    //  wile doing part 1.
    std::vector<u32> untried;

    // For part 1, just try every combination of 3 button presses.
    for (const auto &b0 : buttons)
    {
      auto v1 = PushButton(b0, 0);
      for (const auto &b1 : buttons)
      {
        auto v2 = PushButton(b1, v1);
        for (const auto &b2 : buttons)
        {
          auto v3 = PushButton(b2, v2);
          if (!found[v3])
          {
            found[v3] = true;
            p1 += v3;
            untried.push_back(v3);
          }
        }
      }
    }

    std::print("Part 1: {}\n", p1);

    auto p2 = p1;

    // Keep pushing buttons from values until we stop having values we've never tried.
    while (!untried.empty())
    {
      auto v = untried.back();
      untried.pop_back();

      // For this untried value, try every button press
      for (auto b : buttons)
      {
        if (auto newV = PushButton(b, v); !found[newV])
        {
          // This button resulted in a value we hadn't seen, mark it as found, add to the untried list, and add to our
          // sum.
          found[newV] = true;
          untried.push_back(newV);
          p2 += newV;
        }
      }
    }

    std::print("Part 2: {}\n", p2);
  }
}
