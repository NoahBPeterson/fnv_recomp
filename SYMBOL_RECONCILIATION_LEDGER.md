# SugarBombs symbol reconciliation ledger

## Phase One · 2026-12-19

- Pinned baseline: `832cfa4f396625bc868eab16f0bed4d2f11496a1`, `windows-x64`.
- Windows MSVC 14.44.35207, Windows SDK 10.0.26100.0, Python 3.12.10. x86 and x64 full builds ran serially with six compiler jobs each. Both used fresh output directories and architecture-matched shared FFmpeg. No historical output, installed game or saves were changed.
- Data location: the Phase One directory alongside the original checkout contains `baseline-summary.json`, `objects-x86/report.json`, `objects-x64/report.json`, `strict-x86/{report.json,link.log,link.rsp,startup-frontier.json}`, `x86-vs-saved-routing-symbol-delta.json`, and `regression-baseline/`. Reports and compiled objects are not committed.

| Target | Objects | Strict link | Distinct unresolved | Duplicate names | Depth-six frontier |
|---|---|---|---:|---:|---:|
| x86 | 2,989/2,989; 2,979 retained inputs | LNK1120, no image | 122,961 | 613 | 1,436 |
| x64 | 2,988/2,989; unit 722 failed | Driver rejected incomplete inputs before Microsoft LINK | Not measured | Not measured | Not measured |

x86 exact set comparison versus the historical strict routing report: 76 unresolved names removed, 12 added; zero duplicate names removed or added. Historical routing used overrides, so this is a comparison of input sets, not an edit delta. The fresh x86 set is the comparator for future patches. Historical x64 reports are not substitutes for a fresh x64 link.

## Build blocker: ExtraWaterZoneMap

- **Original address/provider evidence:** `0x00437750` constructor and `0x00437850` `SetInWaterZone` already exist in `src/fallout_shared/extradataobjects.cpp`; `0x004383B0` supplies map construction evidence (vtable `0x01015FBC`). No missing engine body is alleged.
- **Referencing unit:** build recipe 722, `src/fallout_shared/extradatalist.cpp`. MSVC emits C2338 for `offsetof(ExtraWaterZoneMap, pTarget)` and `sizeof(ExtraWaterZoneMap)` using the unmodified generated header. This is a compiler blocker; there is no fresh x64 unresolved linker name or corrected signature.
- **Cause:** `extradatalist.cpp:98` includes `layout_support.h` before it reaches the water-zone map header. `layout_support.h:21,286–287,360` first imports `NiTMapBase.h` via the map headers inside `pack(4)`. The provider TU first sees the canonical map headers in native packing, via `ExtraWaterZoneMap.h`.
- **Verification:** MSVC reports (map/target/total size) x86 consumer `0xC/0x1C/0x20`; x64 failing consumer `0x18/0x30/0x38`; x64 successful provider `0x18/0x38/0x40`. A separate **syntax-only diagnostic** adding an early canonical `NiTMapBase.h` include produced `0x18/0x38/0x40` on x64 and unchanged x86 dimensions; both probes exited 0. No source edits, compile objects, linker overrides, or production configuration were involved in that diagnostic.
- **Pending correction:** keep the canonical map definitions out of the first packed include in this consumer; leave the layout assertions, storage and existing implementation intact. Await explicit approval to unblock the missing clean-checkpoint x64 strict baseline. Then confirm both real translation units' field/node layouts with the normal compiler command; run Win32 water-zone regression, establish strict x64, and compare x86 against the fresh set. Audit other consumers separately rather than broadening the include change.

## Pathing: confirmed x86 dependencies, no changes

These four names are present in both fresh and saved-routing x86 unresolved sets; none is duplicated or in the fresh depth-six frontier. COFF sections listed below are from fresh strict input objects. Original-address matches are candidate evidence only, not permission to alias incompatible ABIs. No corrected signatures are accepted yet.

| Original PC address | Fresh unresolved decorated name and referring unit | Existing candidate provider | Evidence and verification |
|---|---|---|---|
| `0x006D8A00` | `?CollectMeshes@@YAXPAUPathActor@@MPAUMeshList@@@Z`, `0862-pathbuilder.obj`; caller `0x006D4120` | `0863-pathfind.obj` SECT84, `?Pathing_FindPotentialNavmeshesForLocation@fnv_006d8a00@@YAXHMH@Z` | Pointer–float–pointer caller vs int–float–int definition. Hold pending verified pointee layouts and ABI. |
| `0x006D8A20` | `?Pathing_FindConnectedNavmeshesForLocation@@YAXPAVNiPoint3@@MPAX@Z`, `0863-pathfind.obj`, caller `GetCoverPoints` at `0x006D62E0` | `0863-pathfind.obj` SECT7F, `?Pathing_FindConnectedNavmeshesForLocation@@YAXPAXMH@Z` | Caller ignores return, last slot differs in width/type. A separate existing resolving caller at `0x006D9480` narrows an output pointer to int. |
| `0x006D8A20` | `?Pathing_FindConnectedNavmeshesForLocation@@YAEPAXMPAULoc14@@@Z`, `0872-pathinglosgridmap.obj`, caller `0x006E0320` | Same SECT7F provider | Grid initializer consumes byte result; provider returns void. A rename would hide a real return-value problem. Verify original PC wrapper/caller and list ownership first. |
| `0x006D8A40` | `_Pathing_FindNavmeshesForLocation`, two undefined references in `0863-pathfind.obj` | Same unit SECT80, `?Pathing_FindNavmeshesForLocation@@YAEPAUSearchObject@@MPAV?$BSSimpleArray@UNavMeshPtr@@$0EAA@@@_N@Z` | Existing C++ implementation returns an unsigned byte and takes typed location and mesh-array pointers plus a Boolean. Existing wrappers' return propagation and placeholder layout need independent verification. |

## Renderer: no evidence for the proposed aliases

- **Factory/vtable:** `0x00BBD0D0` `?CreateLighting30@BSShaderFactories@@YAPAVNiShader@@XZ`, referred to by `0131-bsshadermanager.obj`, defined by strict input `0180-lighting30shader.obj` (section 73). `0x010BA0F8` `??_7Lighting30Shader@@6B@` also defined (169). Constructor `0x00BBC640`, destructor `0x00BBC9C0`, scalar-deleting destructor `0x00BBEF60` all have x86 COFF definitions. Not unresolved or duplicate candidates; no changes.
- **Projected textures:** `0x011F95E4` `?projectedShadow@BSProjectedShadows@@3V?$NiPointer@VNiTexture@@@@A` and `0x011F95E8` `?projectedShadowMask@BSProjectedShadows@@3V?$NiPointer@VNiTexture@@@@A` are present in `0133-bsshadermanager_nogf_variant.obj`, through `bsprojectedshadows.inl`. Getter references from strict units 0139, 0206, 2756, 2762 resolve to 0133. Existing raw getters `?BSShaderManager_GetProjectedShadowTexture@@YAPAVNiTexture@@XZ` and `?BSShaderManager_GetProjectedShadowMaskTexture@@YAPAVNiTexture@@XZ` are not missing or duplicate. Do not alias raw address spellings to storage. Native x64 and runtime ownership are unverified.
- **Separate real frontier candidate:** `?InvalidateCanopyShadowMasksForDeviceReset@FnvStartup@@YAXXZ` unresolved in the x86 frontier from `0577-main.obj`, section 235 +0x47 (`TESMain_ResetDeviceCallback`). Original address/provider unknown. This does not justify touching either projected-texture slot. Hold until an existing provider is demonstrated.

## Regression and integration gates

- Win32 LOS: passed; 3 cycles, 2,049 handles, zero live objects. It does not test wrapper signatures.
- Win32 water-zone map: passed; typed lookup, collision handling, signed counts, target selection and teardown. No x64 runtime coverage.
- Win32 projected shadows: original harness hit a temporary executable cleanup lock. The same fixture, rerun with preserved output and fresh staged sources, exited 0; shared owner and all 15 selectors passed.
- Win32 Lighting30 fixture: blocked before native compilation by Python's expected shader-table declaration substring not matching the pinned source. No behavior pass claimed.
- Three native workers requested as GPT-6.2 Astra / ultra: independent layout review, pathing caller/provider audit, renderer ownership audit. Each had a separate detached Git worktree. Root ran the native builds and probes centrally. No engine source changes or verified integration corrections in this phase.
- Acceptance for an eventual edit: verify the original mapping and native pointee layouts; show intended caller still references the correct externally visible symbol and exactly one real provider is in that architecture's strict inputs. Run applicable regressions and compare raw added/removed unresolved and duplicate sets independently per target. No stubs, forced links or false-green caller removal.

**Next action:** request approval for one include-order-only x64 build unblock, then complete the clean strict baseline and gate further patches. No push.
