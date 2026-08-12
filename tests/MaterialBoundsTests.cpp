// SPDX-License-Identifier: GPL-3.0-or-later OR MIT

#include "MaterialBounds.h"

#include <cstdint>
#include <limits>

int main() {
  using material_guard::IsEntryInBounds;

  constexpr auto max = (std::numeric_limits<std::uintptr_t>::max)();
  const bool passed =
      IsEntryInBounds(0x1000, 0x1000, 8, 1) &&
      IsEntryInBounds(0x1000, 0x1008, 8, 2) &&
      IsEntryInBounds(0x1000, 0x1010, 16, 2) &&
      !IsEntryInBounds(0, 0x1000, 8, 1) &&
      !IsEntryInBounds(0x1000, 0x1000, 7, 1) &&
      !IsEntryInBounds(0x1000, 0x1000, 8, 0) &&
      !IsEntryInBounds(0x1000, 0x0FF8, 8, 1) &&
      !IsEntryInBounds(0x1000, 0x1004, 8, 2) &&
      !IsEntryInBounds(0x1000, 0x1010, 8, 2) &&
      !IsEntryInBounds(0x1000, 0x1000 + 0xFFFF * 8, 8, 0xFFFF) &&
      !IsEntryInBounds(0x1000, 0x1000, 8, max);
  return passed ? 0 : 1;
}
