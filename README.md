# Skyrim VR Havok Material Guard

A narrowly scoped SKSEVR crash fix for an invalid compressed-mesh material lookup in Skyrim VR 1.4.15.

During collision processing, Skyrim VR can decode a material pointer outside the live `hkpCompressedMeshShape` material table and immediately dereference it. The confirmed crash was at `SkyrimVR.exe+E564EC`; the decoder returned `base + 0xFFFF * 8` even though a 16-bit material count can never contain index `0xFFFF`.

This plugin intercepts only that material-ID lookup, validates that the decoder result is a complete and aligned entry in the current table, and returns Skyrim's existing neutral material value when it is invalid. Coherent collision geometry is left unchanged.

## Requirements

- Skyrim VR 1.4.15
- SKSEVR 2.0.12 or later

The plugin refuses to load on another runtime or if the exact patch-site signature has changed.

## Installation

Install the release archive with a mod manager. The DLL belongs at:

`Data/SKSE/Plugins/SkyrimVRHavokMaterialGuard.dll`

No configuration is required. Recoveries are counted without locks on the Havok worker thread and reported later, at a safe SKSE lifecycle checkpoint, in `SkyrimVRHavokMaterialGuard.log`. The plugin never edits game or save files.

The recovery log cannot identify a faulting material by name. At the guarded boundary Skyrim provides a shape key and an untrusted decoded table pointer, not an asset/material name. Reading through that invalid pointer or walking retiring Havok ownership merely for attribution would reintroduce the crash risk this plugin removes.

## Compatibility

This is complementary to Collision Sentinel, not a replacement. Collision Sentinel protects broader collision/shape lifetime paths; this plugin validates the post-decoder material-table boundary that was still exposed in the observed crash.

The native decoder call is deliberately made through its live entry point, so a decoder detour installed by another plugin is preserved. The plugin patches only `SkyrimVR.exe+E564D0` and fails closed if that site was already modified.

## Building

The project is pinned to the Skyrim VR CommonLibSSE-NG v6.1.1 source (`alandtse/CommonLibVR` `ng`, commit `5ae93ea9059aae23990ad7f2cbf3a2624d85c117`). Visual Studio 2022 or newer, CMake 3.25+, and vcpkg are required.

```powershell
cmake -S . -B build -A x64 `
  -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows-static-md `
  -DVCPKG_HOST_TRIPLET=x64-windows-static-md
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix dist/package
```

For an existing CommonLibSSE-NG v6.1.1 checkout, add:

```powershell
-DCOMMONLIBSSE_NG_SOURCE_DIR="C:/path/to/CommonLibSSE-NG"
```

## Scope and evidence

The fix addresses the evidenced bad material-table result used by `bhkCharacterController::ProcessHurtfulBody`. It does not attempt to repair unrelated actor animation, collision geometry, or arbitrary Havok corruption. Invalid results are counted with a lock-free atomic; the worker-thread recovery path performs no logging, allocation, or locking. Aggregate reporting is deferred to a main-thread SKSE message.

The fault is confirmed only in Skyrim VR 1.4.15. The compressed-mesh material machinery also exists in flat Skyrim SE/AE, so a related defect is possible there, but no equivalent bad lookup or vulnerable SE/AE call site has been demonstrated. The standalone plugin therefore remains deliberately VR-only.

## Upstream integration

This narrowly scoped fix is suitable for inclusion in Engine Fixes VR. If it is accepted and released there, this standalone mod will be archived after users have had a reasonable migration path; it will not be archived merely because a pull request exists. Until then, this remains the supported distribution of the guard.

## License

Dual-licensed under your choice of:

- GPL-3.0-or-later; see [LICENSE](LICENSE). This is the preferred licence for standalone reuse because it keeps source and adaptations available to the community.
- MIT; see [LICENSE-MIT](LICENSE-MIT). This option is expressly provided so the fix can be incorporated into MIT-licensed community infrastructure such as Engine Fixes VR without imposing incompatible terms.

The MIT option is a full permission grant, not an exception limited to one repository.
