# CopyStringToBuffer evidence and disposition

Three low-risk call sites were selected for independent review and native verification; all other spellings stayed open.

Evidence: PC 1.4.0.525 ordinary x86 call sites on the validated reference image (16/16 identity probes). Current strict native COFF/link artifacts: post-shared-reconciliation-v1. The reference executable was not modified, launched, or included in the evidence.

Retail 0x00406d30 has a plain RET and forwards ABI slots [EBP+8], [EBP+0xC], [EBP+0x10] to the original CRT routine `_strcpy_s` at `0x00EC65A6`. All 24 original calls push the three argument dwords and immediately reclaim 0xC bytes. Native x86 has the same caller cleanup; native x64 uses RCX, EDX and R8. The bounded instruction audit found no use of the copy return register before a clobber/void return; the function's C++ prototype is static void __cdecl(char*, unsigned int, const char*). x64 flags in the held rows flag upstream bad input, not a different copy interface.

Canonical object is retained 0607-taskqueueinterface.obj. Both the canonical static method and the existing FnvStartup bridge are defined and not duplicated. The bridge has a native direct REL32 relocation to the canonical method in 0607. The helper still calls the target CRT strcpy_s, with the count widened by the existing x64 native CRT declaration rewrite, not by altering the game API.

| PC caller | Unit | Original direct call site(s) | Native x86 section+reloc | Native x64 section+reloc | Destination and count | Disposition |
|---|---:|---|---|---|---|---|
| 0x005636e0 | 1083 | 0x005637cf, 0x00563809 | 436+0x103, 436+0x13d | 481+0x101, 481+0x133 | stack char[260]; 260 | Held: unrelated global queue shadow in 1083. |
| 0x005afeb0 | 1115 | 0x005aff0b | 42+0x6b | 44+0x81 | stack ScriptVariableData::pText[512]; 512 | Stage: matching bound, typed source. |
| 0x005b6b50 | 1118 | 0x005b6b74, 0x005b6bbf | 832+0x25, 832+0x70 | 875+0x3f, 875+0xb3 | stack char[512]; 512 | Held: unrelated global queue shadow using directive; archiver scope. |
| 0x005b72f0 | 1118 | 0x005b731e, 0x005b736f, 0x005b73c0 | 361+0x2f, 361+0x81, 361+0xd3 | 364+0x4a, 364+0x97, 364+0xea | three local char[260]; 260 each | Held: unrelated global queue shadow using directive; INI scope. |
| 0x005ba7c0 | 1118 | 0x005ba87b | 878+0xf8 | 924+0x144 | stack char[260]; 260 | Held: unrelated global queue shadow; debug/profile scope. |
| 0x00650780 | 0738 | 0x0065080f | 116+0x9a | 147+0x97 | stack char[260]; 260 | Held: surrounding receiver +4 and pointer-as-unsigned carrier. |
| 0x00653520 | 0738 | 0x00653557 | 130+0x3b | 173+0x56 | stack char[260]; 260 | Stage: matching bound, typed source, correctly sized pointer return. |
| 0x00653620 | 0738 | 0x00653654 | 161+0x38 | 213+0x51 | stack char[260]; 260 | Held: surrounding return narrows pointer to unsigned int. |
| 0x006536d0 | 0738 | 0x00653707 | 132+0x3b | 175+0x56 | stack char[260]; 260 | Held: surrounding return narrows pointer to unsigned int. |
| 0x00653880 | 0738 | 0x006538ce | 83+0x5b | 95+0x7c | stack char[260]; 260 | Held: surrounding return narrows pointer to unsigned int. |
| 0x00653c40 | 0738 | 0x00653c74 | 131+0x38 | 174+0x51 | stack char[260]; 260 | Held: surrounding return narrows pointer to unsigned int. |
| 0x00705420 | 0433 | 0x0070549e | 174+0x7f | 176+0x8c | AttachMsg::name[260]; 260 | Held: downstream HUD packet ownership/layout not independently established. |
| 0x007073d0 | 0433 | 0x0070745a | 183+0x94 | 186+0xb7 | stack char[260]; 0x104 | Stage: matching bound, typed source + original offset. |
| 0x008300c0 | 0412 | 0x00830267, 0x0083038a | 23+0x1e8, 23+0x30f | 23+0x201, 23+0x33c | DAT_011dd0f0 and DAT_011dd1f8; 0x104 each | Held: no native array owner; incompatible scalar/array spellings. |
| 0x00851f60 | 2690 | 0x00851f7a | 72+0x1b | 72+0x26 | receiver +0x164; 0x100 | Held: unverified receiver field span, source x64 zero-extends 32-bit integer into R8. |
| 0x00851f90 | 2690 | 0x00851faa | 74+0x1b | 74+0x26 | receiver +0x265; 0x80 | Held: unverified receiver field span, source x64 zero-extends 32-bit integer into R8. |
| 0x00852030 | 2690 | 0x0085204a | 70+0x1b | 70+0x27 | receiver +0x8f4; 0x100 | Held: unverified receiver field span, source x64 sign-extends 32-bit integer into R8. |
| 0x00862150 | 1110 | 0x00862213, 0x0086227d | 196+0xdf, 196+0x17b | 211+0xf1, 211+0x173 | stack char[260] and allocated member; 0x104 and allocation size | Held: legacy receiver offset plus allocator/lifetime unknown; one raw spelling covers both calls. |

The separate `TaskQueueAttachHelper::CopyStringToBuffer` spelling in unit 2644 also reaches the original target at `0x004F8ADD`. Native x64 uses `this+4` and a sign-extended 32-bit source in R8. Its actual native buffer and sibling file owner are not established; it is excluded from the changes.

The exact raw linker keys, referring COFF symbols, argument setup, cleanup, return-use evidence, input hashes, and provider bridge edge are in the local `cross-arch-evidence/copy-abi-evidence.json`.

Candidate (three staged rows only): tools/x64_startup_calls.py, existing bridge; no new implementation or ordinary-source/manifest edit. Gate integration on full per-function native code equality modulo exactly one old-to-bridge REL32 symbol; ensure only the 3 named unresolved keys disappear in each strict linker run, no added unresolveds/duplicates, other caller sections unchanged, including held rows.
