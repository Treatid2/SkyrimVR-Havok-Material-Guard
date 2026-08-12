// SPDX-License-Identifier: GPL-3.0-or-later OR MIT

#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

namespace material_guard {
inline constexpr std::uintptr_t kMaterialEntrySize = 8;

[[nodiscard]] constexpr bool
IsEntryInBounds(std::uintptr_t a_materialBase, std::uintptr_t a_materialAddress,
                std::uintptr_t a_materialStride,
                std::uintptr_t a_materialCount) noexcept {
  if (a_materialBase == 0 || a_materialStride < kMaterialEntrySize ||
      a_materialCount == 0 ||
      a_materialCount >
          (std::numeric_limits<std::uintptr_t>::max)() / a_materialStride ||
      a_materialAddress < a_materialBase) {
    return false;
  }

  const auto tableBytes = a_materialStride * a_materialCount;
  const auto entryOffset = a_materialAddress - a_materialBase;
  return entryOffset % a_materialStride == 0 &&
         entryOffset <= tableBytes - kMaterialEntrySize;
}

static_assert(IsEntryInBounds(0x1000, 0x1000, 8, 1));
static_assert(IsEntryInBounds(0x1000, 0x1008, 8, 2));
static_assert(!IsEntryInBounds(0x1000, 0x1004, 8, 2));
static_assert(!IsEntryInBounds(0x1000, 0x1000 + 0xFFFF * 8, 8, 0xFFFF));
} // namespace material_guard
