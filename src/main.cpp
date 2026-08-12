// SPDX-License-Identifier: GPL-3.0-or-later OR MIT

#include "MaterialBounds.h"

namespace {
using MaterialResolver = const std::uint8_t *(*)(RE::hkpCompressedMeshShape *,
                                                 RE::hkpShapeKey);

constexpr std::uintptr_t kMaterialLookupRva = 0xE564D0;
constexpr std::uintptr_t kMaterialResolverRva = 0xE97490;
constexpr std::array<std::uint8_t, 16> kExpectedLookupEntry{
    0x48, 0x83, 0xEC, 0x28, // sub rsp, 28h
    0x48, 0x8B, 0x49, 0x10, // mov rcx, [rcx + 10h]
    0x48, 0x85, 0xC9,       // test rcx, rcx
    0x74, 0x17,             // je native neutral return
    0x83, 0xFA, 0xFF        // cmp edx, -1
};

MaterialResolver g_materialResolver = nullptr;
std::atomic<std::uint32_t> g_recoveries{0};
std::uint32_t g_reportedRecoveries = 0;

void RecordRecovery() noexcept {
  // Havok can call this on worker threads while the main thread is waiting.
  // Keep the fault path lock-free; do not log or allocate here.
  g_recoveries.fetch_add(1, std::memory_order_relaxed);
}

void ReportRecoveriesAtSafePoint() {
  const auto recoveries = g_recoveries.load(std::memory_order_relaxed);
  if (recoveries != g_reportedRecoveries) {
    logger::warn(
        "Recovered {} invalid compressed-mesh material lookup(s) this session.",
        recoveries);
    g_reportedRecoveries = recoveries;
  }
}

void OnSKSEMessage(SKSE::MessagingInterface::Message *a_message) {
  switch (a_message->type) {
  case SKSE::MessagingInterface::kDataLoaded:
  case SKSE::MessagingInterface::kNewGame:
  case SKSE::MessagingInterface::kPreLoadGame:
  case SKSE::MessagingInterface::kPostLoadGame:
  case SKSE::MessagingInterface::kSaveGame:
    ReportRecoveriesAtSafePoint();
    break;
  default:
    break;
  }
}

std::uint32_t GuardedMaterialLookup(const void *a_shapeWrapper,
                                    RE::hkpShapeKey a_shapeKey) noexcept {
  if (!a_shapeWrapper || a_shapeKey == RE::HK_INVALID_SHAPE_KEY ||
      !g_materialResolver) {
    return 0;
  }

  RE::hkpCompressedMeshShape *shape = nullptr;
#if defined(_MSC_VER)
  __try
#endif
  {
    shape = *reinterpret_cast<RE::hkpCompressedMeshShape *const *>(
        static_cast<const std::uint8_t *>(a_shapeWrapper) + 0x10);
  }
#if defined(_MSC_VER)
  __except (EXCEPTION_EXECUTE_HANDLER) {
    RecordRecovery();
    return 0;
  }
#endif

  if (!shape) {
    return 0;
  }

  // Intentionally outside SEH: another collision plugin may detour the
  // resolver entry. We do not hide faults in third-party decoder code.
  const auto *material = g_materialResolver(shape, a_shapeKey);
  if (!material) {
    return 0;
  }

  std::uint32_t materialID = 0;
  bool validEntry = false;
#if defined(_MSC_VER)
  __try
#endif
  {
    const auto base = reinterpret_cast<std::uintptr_t>(shape->meshMaterials);
    const auto address = reinterpret_cast<std::uintptr_t>(material);
    const auto stride = static_cast<std::uintptr_t>(shape->materialStriding);
    const auto count = static_cast<std::uintptr_t>(shape->numMaterials);

    if (material_guard::IsEntryInBounds(base, address, stride, count)) {
      materialID = *reinterpret_cast<const std::uint32_t *>(material + 0x04);
      validEntry = true;
    }
  }
#if defined(_MSC_VER)
  __except (EXCEPTION_EXECUTE_HANDLER) {
    validEntry = false;
  }
#endif

  if (!validEntry) {
    RecordRecovery();
    return 0;
  }

  return materialID;
}

bool InstallGuard() {
  static_assert(sizeof(RE::bhkMeshMaterial) ==
                material_guard::kMaterialEntrySize);
  static_assert(offsetof(RE::hkpCompressedMeshShape, meshMaterials) == 0xF8);
  static_assert(offsetof(RE::hkpCompressedMeshShape, materialStriding) ==
                0x100);
  static_assert(offsetof(RE::hkpCompressedMeshShape, numMaterials) == 0x102);

  if (!REL::Module::IsVR() ||
      REL::Module::get().version() != SKSE::RUNTIME_VR_1_4_15) {
    logger::critical("Unsupported runtime; Skyrim VR 1.4.15 is required.");
    return false;
  }

  const auto moduleBase = REL::Module::get().base();
  const auto materialLookup = moduleBase + kMaterialLookupRva;
  if (!std::equal(kExpectedLookupEntry.begin(), kExpectedLookupEntry.end(),
                  reinterpret_cast<const std::uint8_t *>(materialLookup))) {
    logger::critical(
        "Material lookup signature mismatch. Another plugin or an unsupported "
        "executable modified the patch site; refusing to install.");
    return false;
  }

  g_materialResolver =
      reinterpret_cast<MaterialResolver>(moduleBase + kMaterialResolverRva);
  SKSE::GetTrampoline().write_branch<5>(materialLookup, GuardedMaterialLookup);
  logger::info("Installed compressed-mesh material guard at SkyrimVR.exe+{:X}.",
               kMaterialLookupRva);
  return true;
}
} // namespace

SKSEPluginLoad(const SKSE::LoadInterface *a_skse) {
  SKSE::Init(a_skse);
  logger::init();
  logger::info("Skyrim VR Havok Material Guard 1.0.0 loading.");

  SKSE::AllocTrampoline(64);
  if (!InstallGuard()) {
    return false;
  }

  auto *messaging = SKSE::GetMessagingInterface();
  if (!messaging || !messaging->RegisterListener(OnSKSEMessage)) {
    logger::critical("Unable to register the deferred recovery reporter.");
    return false;
  }
  return true;
}
