# Skyrim VR Havok Material Guard

> [!IMPORTANT]
> **This standalone mod is obsolete.** Its fix is incorporated into
> [Engine Fixes VR 7.4.9](https://www.nexusmods.com/skyrimspecialedition/mods/62089)
> and later as `bHavokMaterialLookupGuard`. Install the official Engine Fixes VR
> release and remove `Data/SKSE/Plugins/SkyrimVRHavokMaterialGuard.dll`. Do not
> run both implementations.

The source remains available for technical reference and future maintenance. No
source code has been removed.

## Migration

1. Install or update to Engine Fixes VR 7.4.9 or newer, including its required
   Part 2 component.
2. Uninstall this standalone mod, or otherwise remove
   `Data/SKSE/Plugins/SkyrimVRHavokMaterialGuard.dll`.
3. Leave `bHavokMaterialLookupGuard = true` in Engine Fixes VR's generated
   configuration (it is enabled by default).

The standalone plugin and Engine Fixes VR target the same Skyrim VR patch site.
Keeping both is unnecessary and can make the later-loading implementation fail
closed because the site has already been modified.

## Historical scope

This was a narrowly scoped SKSEVR crash fix for an invalid compressed-mesh
material lookup in Skyrim VR 1.4.15.

During collision processing, Skyrim VR can decode a material pointer outside the live `hkpCompressedMeshShape` material table and immediately dereference it. The confirmed crash was at `SkyrimVR.exe+E564EC`; the decoder returned `base + 0xFFFF * 8` even though a 16-bit material count can never contain index `0xFFFF`.

This plugin intercepts only that material-ID lookup, validates that the decoder result is a complete and aligned entry in the current table, and returns Skyrim's existing neutral material value when it is invalid. Coherent collision geometry is left unchanged.

## Historical requirements

- Skyrim VR 1.4.15
- SKSEVR 2.0.12 or later

The plugin refuses to load on another runtime or if the exact patch-site signature has changed.

Recoveries were counted without locks on the Havok worker thread and reported
later, at a safe SKSE lifecycle checkpoint, in
`SkyrimVRHavokMaterialGuard.log`. The plugin never edited game or save files.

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

## License

GPL-3.0-or-later. See [LICENSE](LICENSE).

