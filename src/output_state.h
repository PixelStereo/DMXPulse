#pragma once

#include <algorithm>
#include <array>
#include <bitset>
#include <cstdint>
#include <map>
#include <string_view>
#include <tuple>

// One editable output, with independent last external frames per universe.
class OutputState {
public:
  struct Universe {
    bool sacn;
    int address;
    bool operator<(const Universe &other) const {
      return std::tie(sacn, address) < std::tie(other.sacn, other.address);
    }
  };
  using Levels = std::array<std::uint8_t, 512>;

  const Levels &levels() const { return values; }
  const auto &overrides() const { return mask; }

  void set(int channel, std::uint8_t level) {
    if (channel < 1 || channel > 512)
      return;
    mask.set(channel - 1);
    values[channel - 1] = level;
  }

  // The next follow pass replaces the zero if a baseline is available.
  void release(int channel) {
    if (channel < 1 || channel > 512)
      return;
    mask.reset(channel - 1);
    values[channel - 1] = 0;
  }

  void blackout() {
    values.fill(0);
    mask.set();
  }

  void clearHistory() { held.clear(); }

  void follow(Universe key, std::string_view external) {
    if (external.size() == values.size()) {
      auto &frame = held[key];
      std::copy(external.begin(), external.end(), frame.begin());
    }
    const auto it = held.find(key);
    if (it == held.end())
      return;
    for (std::size_t i = 0; i < values.size(); ++i)
      if (!mask[i])
        values[i] = it->second[i];
  }

  void restore(std::string_view saved, std::string_view flags) {
    if (saved.size() != values.size() || flags.size() != mask.size())
      return;
    std::copy(saved.begin(), saved.end(), values.begin());
    for (std::size_t i = 0; i < mask.size(); ++i)
      mask.set(i, flags[i] != 0);
  }

private:
  Levels values{};
  std::bitset<512> mask;
  std::map<Universe, Levels> held;
};
