# KUB KiberUniversitetBudushego UE 5.7 Project

Unreal Engine 5.7 project for the VR classroom prototype.

Bundled plugins:
- `Plugins/NodeToCode` - Blueprint-to-code editor plugin ported for UE 5.7
- `Plugins/KemSUinVR` - classroom / room / LAN / VOIP / world-space UI prototype systems

## Open

- Project file: `KUB_KiberUniversitetBudushego.uproject`
- Recommended engine: `Unreal Engine 5.7.2`

## Canonical Levels

Use levels from `Content/KUB/Levels`:
- `Lobby`
- `Auditorium_3Block`
- `PlatesShowroom`

## Current Quick Start

1. Open `KUB_KiberUniversitetBudushego.uproject` in UE 5.7.
2. Open `Content/KUB/Levels/Lobby` for the default project entry point.
3. Open `Content/KUB/Levels/PlatesShowroom` to inspect and iterate on panel actors.
4. Use `Standalone Game` for real LAN tests between machines.

## Panel Editing

Reusable panel Blueprint assets are located in:
- `Content/KUB/Blueprints/Panels`

Main assets:
- `BP_KemHubActor`
- `BP_KemRoomCodeDisplayActor`
- `BP_KemTeacherControlPanelActor`
- `BP_KemBrowserDeskActor`
- `BP_KemLocalLectureScreenActor`
- `BP_KemSharedLectureScreenActor`
- `BP_KemParticipantModeratorActor`
- `BP_KemHostModeratorManagerActor`

## Networking Notes

- LAN join-by-code currently uses `OnlineSubsystemNull`.
- Cross-machine testing should be done with `Standalone Game`, `Launch Game`, or packaged builds.
- Ordinary PIE / VR Preview is not a reliable target for multi-PC LAN validation.

## Useful Docs

- `CODEX_interview.md` - full Codex handoff and current technical state
- `rework.md` - backlog / design task notes

## Notes

- `Content/KUB/3_Block` is an asset folder for classroom meshes/materials, not a duplicate map folder.
- Old `Content/VRTemplate` duplicate maps were removed in favor of `Content/KUB/Levels`.
- Generated folders like `Saved`, `Intermediate`, `Binaries`, and `DerivedDataCache` should stay out of git.
