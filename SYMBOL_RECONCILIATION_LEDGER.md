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

**Historical next action:** approval was subsequently granted and the results are recorded below.

## Phase One follow-up — approved include-order correction

- Local engine commit: `9c768723`. `extradatalist.cpp` includes the canonical `NiTMapBase.h` (and transitively `NiTMapItem.h`) before `layout_support.h`. No layout assertions, pack pragmas, implementation bodies, or architecture conditionals changed. Independently reviewed against blob `dffab59d4a32fcbf3e6ed28572255e3f6a486421` before applying.
- Original reports remain in their original directories. Five historical compilation/link report and log hashes used as controls remained unchanged. New logs, responses, object reports, frontier files, the exact x86 set delta, and `summary.json` live under `verified-include-order/`, alongside the baseline worktree. Full builds and links ran serially, x64 then x86, six compile jobs. Native strict WinMain links used no override reports, diagnostic stubs or forced-link flags.

| Target | Compiled / retained | Strict linker result | Distinct unresolved | Duplicate names | Depth-six frontier |
|---|---:|---|---:|---:|---:|
| x86 | 2,989 / 2,979 | LNK1120, no executable | 122,961 | 613 | 1,436 |
| x64 | 2,989 / 2,979 | LNK1120, no executable | 123,045 | 613 | 1,437 |

`x86-exact-symbol-delta.json`: zero names added or removed from either the unresolved or duplicate-definition set. The x64 row is the first complete fresh strict linker result, after the corrective prerequisite, not a successful link or a claim about the unmodified checkpoint.

- MSVC compiled both real native generated TUs (`extradatalist` and `extradataobjects`) without forced map preincludes. In both TUs `(m_map, pTarget, sizeof)` now agrees: x64 `(0x18, 0x38, 0x40)`; x86 `(0xC, 0x1C, 0x20)`, identical before and after. The original x64 consumer `(0x18, 0x30, 0x38)` and C2338 failures remain captured.
- Six append-only layout probes from the same generated TUs passed, with the historical x86 source copies used for the before controls. Map `(hash size, table, count, size)` is x86 `(4,8,12,16)` before/after and x64 `(8,16,24,32)` after; node `(next,key,value,size)` is x86 `(0,4,8,12)` unchanged and x64 `(0,8,16,24)` after. x64 node alignment is eight. No probe assertions were added to tracked source.
- Win32 water-zone fixture passed (lookup, collisions, signed counts, target selection and teardown); Win32 LOS passed (3 cycles, 2,049 handles, zero live objects); Win32 projected shadows passed (shared ownership, cleanup and 15 selectors). LOS does not validate the four unresolved call edges. No x64 runtime test or game launch.
- Local test-only commit `382938ce` fixes the Lighting30 fixture's assumption that the namespace directly precedes the pixel-shader table. Independent review reproduced the old failure, and the entire repaired fixture matched the old extractor after removing only the unrelated light-limit insertion in memory. Providers and oracle unchanged. Win32 native fixture passed (114 pass codes, 112 pairs and masks, 679 stages, 110 commands, four filter modes).
- Native workers requested as GPT-6.2 Astra / ultra: layout patch author, independent reviewer, Lighting30 harness author, original PC pathing ABI investigator, fresh COFF/pathing ownership audit. Separate author and investigation worktrees; review was read-only and pathing workers coordinated directly. No runtime echo independently authenticated model/effort. Root applied reviewed blobs and performed all Windows compilation and linking.

### Fresh pathing evidence (no engine patch)

The four x86 names above remain unresolved, and the following x64 names are unresolved. Each architecture has zero duplicates and zero depth-six startup stops for this group. Original PC disassembly was limited to this ordinary game code using a read-only reference that passed 16/16 repository reference checks. No raw reference bytes, game executable, or original assets are included.

| Address | Exact x64 unresolved name / referencing object | Existing x64 `0863-pathfind.obj` provider |
|---|---|---|
| `0x006D8A00` | `?CollectMeshes@@YAXPEAUPathActor@@MPEAUMeshList@@@Z` / `0862-pathbuilder.obj`, once | Section 203, `?Pathing_FindPotentialNavmeshesForLocation@fnv_006d8a00@@YAXHMH@Z` |
| `0x006D8A20` | `?Pathing_FindConnectedNavmeshesForLocation@@YAXPEAVNiPoint3@@MPEAX@Z` / `0863-pathfind.obj`, once | Section 193, `?Pathing_FindConnectedNavmeshesForLocation@@YAXPEAXMH@Z` |
| `0x006D8A20` | `?Pathing_FindConnectedNavmeshesForLocation@@YAEPEAXMPEAULoc14@@@Z` / `0872-pathinglosgridmap.obj`, once | Same section 193 |
| `0x006D8A40` | `Pathing_FindNavmeshesForLocation` / `0863-pathfind.obj`, twice | Section 194, `?Pathing_FindNavmeshesForLocation@@YAEPEAUSearchObject@@MPEAV?$BSSimpleArray@UNavMeshPtr@@$0EAA@@@_N@Z` |

The PC wrappers take caller-cleaned x86 stack slots at +8/+0xC/+0x10 (address, float, address), delegate to `0x006D8A40` with the same arguments and a fourth 0/1 (provider reads a byte), clean their 16-byte outgoing stack and return without clobbering AL. The inner routine produces 0/1 in AL; the original LOS grid caller tests AL at `0x006E0394`. This proves byte behavior, not a unique C++ spelling. In the connected branch, PC `0x006D8DAA` / `0x006D8DCC` call `0x006DD6F0` / `0x006DD610` through the input object. The location logic can mutate fields; a const `NiPoint3` is not a substitute for the mutable `PathingLocation` owner.

| Original PC call site -> target | Input / output slot | Original output lifetime | Return use |
|---|---|---|---|
| `0x006D41A1` -> `0x006D8A00` | incoming `[ebp+8]`; output `[ebp-0x34]` | plain `BSSimpleArray<NavMeshPtr,1024>`, `0x0042F800` -> `0x0042F830` | ignored |
| `0x006D648B` -> `0x006D8A20` | request getter `0x0048D150`; output `[ebp-0x108]` | scratch array, `0x006DB7A0` -> `0x006C6CE0` | ignored |
| `0x006E038C` -> `0x006D8A20` | `this+0x1C`; output `[ebp-0x20]` | scratch array, `0x006C6C60` -> `0x006C6CE0` | tests AL |
| `0x006D94D2` -> `0x006D8A20` | incoming `[ebp+8]`; output `[ebp-0x3C]` | plain array, `0x0042F800` -> `0x0042F830` | ignored |

Fresh x64 COFF confirms pointer loss: `IsPathingLocationClear` computes the full stack address then passes `mov r8d,eax` (section 121, call relocation +0x42). The potential wrapper loads ECX/R8D and the connected wrapper loads R8D from 32-bit slots. The grid still consumes AL. Current grid/cover scratch placeholders (`Loc14`, `MeshCollection`) are five ints (20 bytes); the native x64 plain array layout alone needs 24 bytes before any scratch allocator state. The independently declared `BSScrapArray` header does not establish native substitute/derived layout or safe ownership. Grid also has an untyped location slot and a literal lock offset.

**Status:** original ABI and specific x64 mismatches verified; no corrected signature signed off, no replacement providers or aliases. Next isolate the original scratch constructor/destructor and location storage owners and verify typed offsets, vtables and handle lifetime on both architectures. Then reconcile the smallest coherent caller/provider group; gate on AL propagation, full-width pointers, independent review and exact link deltas.

### Renderer follow-up (no production changes)

Both arches have actual Lighting30 and projected texture storage providers. x64 `0180-lighting30shader.obj` defines `?CreateLighting30@BSShaderFactories@@YAPEAVNiShader@@XZ` (section 79) and `??_7Lighting30Shader@@6B@` (396). `0133-bsshadermanager_nogf_variant.obj` owns both projected slots (253) and getters (75/76). None is in either architecture's missing or duplicate set. Do not change these providers.

The real separate depth-three startup stop is `?InvalidateCanopyShadowMasksForDeviceReset@FnvStartup@@YAXXZ` from `0577-main.obj` (x86 section 235 +0x47; x64 section 268 +0x5B). This spelling is the native port adapter, not a separate original function. The existing decompiled PC callback `0x00872570` has the inline loop; original PC calls `0x00457050` at `0x0087264C` and `0x005477F0` at `0x00872667`, then clears state+4 at `0x00872684` if both returned pointers and the flag are nonzero. That is not the standalone projected-shadow texture clear at `0x004BAEC0`. The only exact-name definition discovered is the aborting diagnostic stub, which stays out of strict links. Next verify typed grid owner, cell lookup, output-state ownership and reset order on both targets before restoring the existing inline sequence through the native route.

No pushes; no game installation or save changes.
