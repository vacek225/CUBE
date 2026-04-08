# CODEX Interview / Project Handoff

Last updated: 2026-04-08
Workspace used by Codex: `C:\Users\stud\Desktop\VR Codex Experemental`
Primary project: `C:\Users\stud\Desktop\VR Codex Experemental\CUBE-2`
Engine target: Unreal Engine 5.7.2

## 1. What this project is

This is a VR/multiplayer university prototype called `KUB_KiberUniversitetBudushego`.

Current goals of the project:
- stable VR + desktop compatibility in one build;
- LAN room creation and join by code;
- VOIP support;
- world-space UI panels for lobby/classroom control;
- separate levels for lobby, classroom, and panel showroom;
- future design iteration on panels, keyboard, cursor, central lobby, student heads, 3D object system, etc.

## 2. Workspace structure

### Active project
- `CUBE-2` is the active technical base.
- This is the project that already contains teammate work: room join flow, virtual keyboard, VOIP bootstrap, classroom control flow, lecture screens, overhead moderation panels.

### Reference project
- `vrwork` is a reference-only project for older/stable VR behavior.
- It is useful for comparing headset behavior and input expectations.
- It is not the current integration base.

### Generated build artifacts
- `_build` contains build outputs used during earlier plugin validation.

### Planning doc
- `rework.md` contains backlog / design task notes in English and Russian.

## 3. Current project state

### Levels that should now be treated as the canonical project levels
Under `Content/KUB/Levels`:
- `Lobby.umap`
- `Auditorium_3Block.umap`
- `PlatesShowroom.umap`

Absolute paths:
- `C:\Users\stud\Desktop\VR Codex Experemental\CUBE-2\Content\KUB\Levels\Lobby.umap`
- `C:\Users\stud\Desktop\VR Codex Experemental\CUBE-2\Content\KUB\Levels\Auditorium_3Block.umap`
- `C:\Users\stud\Desktop\VR Codex Experemental\CUBE-2\Content\KUB\Levels\PlatesShowroom.umap`

### Old duplicated VRTemplate maps
Old maps under `Content/VRTemplate` were removed as duplicates:
- `VRTemplateMap.umap`
- `3_Block.umap`
- `Auditorium.umap`
- `NewWorld.umap`

### Important note about `KUB/3_Block`
`Content/KUB/3_Block` is NOT a level folder.
It contains static meshes/materials/textures for the classroom environment.
Do not delete it as a duplicate map.

## 4. Default map configuration

Project startup is now configured to the new lobby map.

Files:
- `Config/DefaultEngine.ini`
- `Config/DefaultGame.ini`

Relevant config values:
- `EditorStartupMap=/Game/KUB/Levels/Lobby.Lobby`
- `GameDefaultMap=/Game/KUB/Levels/Lobby.Lobby`
- `LobbyMapPath=/Game/KUB/Levels/Lobby`
- `ShowroomMapPath=/Game/KUB/Levels/PlatesShowroom`
- `ParticipantPanelHeight=220.0`

## 5. VR / desktop / LAN work already done

### VR / desktop fallback
The project previously fell back to desktop too early and broke VR startup.
This was stabilized inside `KemSUinVR`.

Key file:
- `Plugins/KemSUinVR/Source/KemSUinVR/Private/Actors/KemWorldActors.cpp`

What was changed:
- desktop fallback is delayed;
- XR readiness is checked more conservatively;
- local control mode switch is safer.

### LAN / room join stability
LAN session handling was tightened for `OnlineSubsystemNull`.

Key file:
- `Plugins/KemSUinVR/Source/KemSUinVR/Private/Core/KemRoomSubsystem.cpp`

What was changed:
- safer Null subsystem settings;
- fixed `BuildUniqueId` behavior for LAN search consistency;
- better host/search/join logs;
- leave-room flow now returns to the lobby map, not an old template map.

### VOIP
VOIP was already present in `CUBE-2` teammate work.
No full manual voice validation was completed in this Codex session.
Commandlet runs showed expected headless warnings about missing audio capture.
Manual test in actual runtime/editor is still required.

## 6. Main plugin / gameplay system involved

The main custom logic that was edited is in the plugin:
- `Plugins/KemSUinVR`

Most important source files:
- `Plugins/KemSUinVR/Source/KemSUinVR/Public/Actors/KemWorldActors.h`
- `Plugins/KemSUinVR/Source/KemSUinVR/Private/Actors/KemWorldActors.cpp`
- `Plugins/KemSUinVR/Source/KemSUinVR/Public/Core/KemSettings.h`
- `Plugins/KemSUinVR/Source/KemSUinVR/Private/Core/KemSettings.cpp`
- `Plugins/KemSUinVR/Source/KemSUinVR/Public/Core/KemRoomSubsystem.h`
- `Plugins/KemSUinVR/Source/KemSUinVR/Private/Core/KemRoomSubsystem.cpp`
- `Plugins/KemSUinVR/Source/KemSUinVR/Private/UI/KemWidgets.cpp`

## 7. How world-space panels currently work

There are two layers:

### A. Actor shell in C++
Actors define the physical shell, world transform, helper geometry, and widget component.
Examples:
- `AKemHubActor`
- `AKemRoomCodeDisplayActor`
- `AKemTeacherControlPanelActor`
- `AKemBrowserDeskActor`
- `AKemSharedLectureScreenActor`
- `AKemLocalLectureScreenActor`
- `AKemParticipantModeratorActor`

### B. Internal UI in C++ widgets
The inner UI is still code-built in `KemWidgets.cpp`, not Widget Blueprints.

Panel UI builders:
- `UKemHubMenuWidget::BuildUI()`
- `UKemRoomCodeWidget::BuildUI()`
- `UKemTeacherControlWidget::BuildUI()`
- `UKemBrowserDeskWidget::BuildUI()`
- `UKemLectureScreenWidget::BuildUI()`
- `UKemParticipantModeratorWidget::BuildUI()`

This means:
- component placement can now be edited in Blueprint children;
- inner button layout/styling is still mostly code-driven unless migrated later to UMG Widget Blueprints.

## 8. New Blueprint-based panel source of truth

To make design iteration reusable across levels, Blueprint children were created here:
- `Content/KUB/Blueprints/Panels`

Current assets:
- `BP_KemHubActor`
- `BP_KemRoomCodeDisplayActor`
- `BP_KemTeacherControlPanelActor`
- `BP_KemBrowserDeskActor`
- `BP_KemLocalLectureScreenActor`
- `BP_KemSharedLectureScreenActor`
- `BP_KemParticipantModeratorActor`
- `BP_KemHostModeratorManagerActor`

Absolute folder:
- `C:\Users\stud\Desktop\VR Codex Experemental\CUBE-2\Content\KUB\Blueprints\Panels`

### Why this matters
If the designer edits component transforms inside one of these Blueprint assets, every level/runtime path that uses that Blueprint class should pick up the change.

### Important caveat
This is true only where the project is using the BP classes.
That has now been wired up in two ways:
- placed panel actors in `Auditorium_3Block` and `PlatesShowroom` were replaced with BP versions;
- `KemClassroomBootstrapActor` instances in `Lobby` and `Auditorium_3Block` were configured to spawn BP classes instead of native C++ actor classes.

## 9. Bootstrap actor configuration

`AKemClassroomBootstrapActor` is the key runtime spawner for the local panel layout.

File:
- `Plugins/KemSUinVR/Source/KemSUinVR/Public/Actors/KemWorldActors.h`
- `Plugins/KemSUinVR/Source/KemSUinVR/Private/Actors/KemWorldActors.cpp`

It now has editable class properties for:
- `HubActorClass`
- `RoomCodeActorClass`
- `TeacherControlPanelActorClass`
- `BrowserDeskActorClass`
- `SharedLectureScreenActorClass`
- `HostModeratorManagerActorClass`

`Lobby` and `Auditorium_3Block` bootstrap actors were configured so these point to the `BP_Kem...` classes.

## 10. Shared screen and overhead moderator BP propagation

### Shared lecture screen
`AKemSharedLectureScreenActor` now has:
- `LocalLectureScreenActorClass`

The BP child `BP_KemSharedLectureScreenActor` was configured to spawn:
- `BP_KemLocalLectureScreenActor`

### Host moderator manager
`AKemHostModeratorManagerActor` now has:
- `ParticipantModeratorActorClass`

The BP child `BP_KemHostModeratorManagerActor` was configured to spawn:
- `BP_KemParticipantModeratorActor`

This means the overhead participant panel can also become globally design-editable through BP.

## 11. Panel placement logic

### Local classroom layout spawn
Main function:
- `AKemClassroomBootstrapActor::EnsureLocalLayoutInitialized()`

This is where local panel actors are created around the player.

### Relative offsets
These offsets are defined on `AKemClassroomBootstrapActor` and are editable:
- `HubOffset`
- `RoomCodeOffset`
- `TeacherPanelOffset`
- `BrowserDeskOffset`
- `SharedScreenOffset`

These are good candidates for per-level composition tuning.

### Auditorium spawn anchor
The teleport target uses actor tag:
- `Kem_Auditorium_Spawn`

In `Auditorium_3Block`, `TargetPoint_0` already has this tag.

## 12. Height of the panel above another student

This is now configurable in project settings.

Setting:
- `ParticipantPanelHeight`

Config file:
- `Config/DefaultGame.ini`

Code usage:
- `Plugins/KemSUinVR/Source/KemSUinVR/Private/Actors/KemWorldActors.cpp`

This affects:
- where the overhead moderator panel is spawned;
- how it follows the observed pawn in Tick.

## 13. Why some panels look strange in the level editor

This is important for future Codex sessions.

The designer noticed that `KemSharedLectureScreenActor` looked flipped / like a gray plane with an extra square nearby.
This is expected from the current architecture because:
- the actor is composed from several components, not a single mesh;
- the internal UI is initialized at runtime (`BeginPlay` / widget init), not fully represented as a polished editor preview;
- some helper/backdrop meshes are literal cube-based placeholders used as technical geometry.

Therefore:
- editor viewport != final runtime appearance;
- for reusable visual editing, it is better to open the BP child asset and move components there;
- for final UX validation, run Play/Simulate/Standalone.

## 14. Best workflow for the designer right now

Recommended workflow:
1. Use `PlatesShowroom` as the main world-space panel sandbox.
2. Open BP assets from `Content/KUB/Blueprints/Panels` to edit component placement.
3. Use Play/Simulate to check the actual runtime look.
4. Keep design references in 2D first.

Best asset pipeline for the designer:
- full panel mockups in Figma or Illustrator;
- icons in SVG;
- texture/backdrop pieces in transparent PNG when needed;
- 3D only for frames, holders, physical buttons, shells, decorative structures.

## 15. Build status

Verified successful project build target:
`Build.bat KUB_KiberUniversitetBudushegoEditor Win64 Development -Project="C:\Users\stud\Desktop\VR Codex Experemental\CUBE-2\KUB_KiberUniversitetBudushego.uproject" -NoHotReloadFromIDE -Progress`

Also previously validated:
`Build.bat KUB_KiberUniversitetBudushego Win64 Development -Project="C:\Users\stud\Desktop\VR Codex Experemental\CUBE-2\KUB_KiberUniversitetBudushego.uproject" -NoHotReloadFromIDE -Progress`

Do not validate this project using a generic `UnrealEditor` target.
Use the project target `KUB_KiberUniversitetBudushegoEditor`.

## 16. Testing notes for LAN

### Important rule
Cross-machine tests should not rely on ordinary PIE / VR Preview.
Use:
- `Standalone Game`
- or `Launch Game`
- or packaged builds

### Intended LAN flow
- Host machine launches, creates room, gets code.
- Client machine launches, enters code via virtual keyboard, joins room.
- After host travels to the classroom level, listen-session continuity must still be checked manually.

### Why office LAN may still fail while home LAN worked
Most likely possibilities:
- Windows Firewall rules
- network profile / isolation policy in office LAN
- router / AP client isolation
- null subsystem LAN broadcast visibility
- editor mode mismatch during tests

### Helpful logs
Project log path:
- `C:\Users\stud\Desktop\VR Codex Experemental\CUBE-2\Saved\Logs\KUB_KiberUniversitetBudushego.log`

Search for `KemSUinVR:` entries when debugging room creation/join/travel.

## 17. Known unresolved / still manual-check items

These were not fully closed in this Codex session and still need runtime/manual validation:
- real VR headset startup on the exact target machine;
- office LAN join reliability between two real computers;
- VOIP quality and microphone capture in real runtime;
- classroom transition stability after host travels;
- final runtime appearance of all panel BP edits;
- whether direct-IP fallback should be added next to join-by-code.

## 18. Good next steps for another Codex

Most useful next actions:
1. Open the project in UE 5.7 and verify the new panel Blueprints appear in `Content/KUB/Blueprints/Panels`.
2. Confirm `Lobby`, `Auditorium_3Block`, and `PlatesShowroom` all open correctly after refresh/restart.
3. Let the designer edit one BP panel component and verify the change propagates:
   - in `PlatesShowroom`
   - in `Auditorium_3Block`
   - at runtime through bootstrap spawning in `Lobby`
4. Run a 2-machine LAN test in Standalone mode.
5. If LAN discovery still fails in office conditions, add a conservative direct-IP fallback.
6. If designers need deeper UI control, consider migrating panel internals from code-built widgets to Widget Blueprints.

## 19. Files changed during this migration phase

Core code/config changes happened in:
- `Config/DefaultEngine.ini`
- `Config/DefaultGame.ini`
- `Plugins/KemSUinVR/Source/KemSUinVR/Public/Core/KemSettings.h`
- `Plugins/KemSUinVR/Source/KemSUinVR/Private/Core/KemSettings.cpp`
- `Plugins/KemSUinVR/Source/KemSUinVR/Public/Core/KemRoomSubsystem.h`
- `Plugins/KemSUinVR/Source/KemSUinVR/Private/Core/KemRoomSubsystem.cpp`
- `Plugins/KemSUinVR/Source/KemSUinVR/Public/Actors/KemWorldActors.h`
- `Plugins/KemSUinVR/Source/KemSUinVR/Private/Actors/KemWorldActors.cpp`
- `Plugins/KemSUinVR/Source/KemSUinVR/Private/UI/KemWidgets.cpp`
- `Plugins/KemSUinVR/Source/KemSUinVR/Private/Actors/KemClassroomStateActor.cpp`
- `Plugins/KemSUinVR/Source/KemSUinVR/Public/Actors/KemClassroomStateActor.h`
- `Plugins/KemSUinVR/Source/KemSUinVR/Private/Actors/KemDesktopCharacter.cpp`

Content added/changed:
- `Content/KUB/Levels/Lobby.umap`
- `Content/KUB/Levels/Auditorium_3Block.umap`
- `Content/KUB/Levels/PlatesShowroom.umap`
- `Content/KUB/Blueprints/Panels/*`

Old duplicate maps removed:
- `Content/VRTemplate/VRTemplateMap.umap`
- `Content/VRTemplate/3_Block.umap`
- `Content/VRTemplate/Auditorium.umap`
- `Content/VRTemplate/NewWorld.umap`

## 20. Git situation before the final push step

At the start of this session, the outer workspace had a `.git` repository, but `CUBE-2` itself was not its own git repo.
The requested target remote is:
- `https://github.com/vacek225/CUBE`

Remote branches observed:
- `main`
- `v2`

The correct push plan is to treat `CUBE-2` as the project root for the pushable branch and publish the current state to `v3`.

## 21. Short plain-English summary for the next Codex

If you are the next Codex:
- continue from `CUBE-2`, not from `vrwork`;
- do not resurrect old `VRTemplate` maps;
- use `Content/KUB/Levels` as the canonical level location;
- use `Content/KUB/Blueprints/Panels` as the new editable panel source;
- keep changes conservative and production-minded;
- prioritize VR stability + LAN reliability + designer-friendly panel workflow.
