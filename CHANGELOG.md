# Changelog

## Unreleased

- License the project under GPL-3.0-or-later, aligned with Engine Fixes VR.
- Document that the crash is VR-confirmed but not proven VR-exclusive.
- Document the intended Engine Fixes VR integration and post-Nexus-release archival policy.

## 1.0.0

- Guard Skyrim VR 1.4.15 compressed-mesh material lookup results.
- Return the engine's neutral material for null, misaligned, stale, or out-of-range entries.
- Refuse unsupported runtimes and modified patch sites.
- Keep the Havok worker recovery path lock-free.
- Report cumulative recoveries later at safe SKSE lifecycle checkpoints.
