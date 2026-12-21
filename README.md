# Xbox 360 Emulator Research (Clean-Room)

An independent, clean-room C++17 research project whose long-term goal is a **general-purpose Xbox 360 emulator for PS4 homebrew**, capable of investigating compatibility with multiple Xbox 360 titles—not a Minecraft-only converter or launcher. Minecraft Xbox 360 Edition is one planned early compatibility target, alongside other legally obtained, user-provided titles where testing is permitted. The emulator must be built as reusable console infrastructure: Xenon CPU, memory/bus, devices, GPU, audio, storage, and documented system services.

## Important status

This repository is **not yet an Xbox 360 emulator** and does not run Minecraft or any other Xbox 360 game. The voxel renderer is an independent graphics/software-rendering experiment, not a Minecraft port. The current GitHub Actions workflow builds a desktop research executable and a PPM preview; it does **not** create a PS4 executable or PKG. Minecraft is a first planned test case, not the project's only intended title.

The project deliberately avoids leaked or proprietary source code. A successful desktop build does not prove PS4 compatibility.

## Implemented
- Experimental clean-room PowerPC interpreter subset: `addi`, `addis`, `subfic`, `addic`/`addic.`, `mulli`/`mulld`/`mullw` (including `mullwo` overflow flags)/`mulhd`/`mulhw`/`mulhwu`, `ori`, `oris`, `xori`, `andi.`, `lwz`, `lbz`, `lhz`, `lha`, `lwzu`, `ld`/`ldu`/`lwa`, `stw`, `stwu`, `std`/`stdu`, `stb`, `sth`, selected X-form integer operations including `isel` conditional selection, `mcrxr`/`mcrf`/`mfcr`/`mtcrf` transfers and CR logical operations (`crand`, `cror`, `crxor`, and related forms), `mfspr`/`mtspr` transfers for XER, LR and CTR, `neg`/`nego`, `popcntb`/`popcntw`, `cntlzw`/`cntlzd`, `addc`/`subfc`/`adde`/`addeo`/`subfe`/`subfeo`/`addze`/`addzeo`/`addme`/`addmeo`/`subfze`/`subfzeo`/`subfme`/`subfmeo`/`addic`/`addic.` carry and overflow handling and `rlwinm`/`rlwimi`/`rlwnm` word rotate-mask operations and limited `addo`/`subfo` overflow handling, `cmp`/`cmpl` (including 64-bit unsigned `cmpld`), `cmpi`/`cmpli` (including 64-bit unsigned `cmpldi`), unconditional `b`, limited `bc`, and selected `bclr`/`bcctr` link-register/count-register branches; conditional branch BO fields use the PowerPC CTR-decrement/zero and CR-condition bit positions, and `bcctr` rejects encodings that request CTR testing.
- Bounded 1 MiB big-endian guest RAM model with alignment and bounds checks for byte, halfword, word, and doubleword access; 64-bit effective addresses outside the 32-bit guest RAM address window, including arithmetic wraparound, are rejected instead of being truncated; checked halfword/word APIs report success, out-of-bounds, or misalignment separately. CPU stepping returns `StepResult` categories for executed instructions, invalid instructions/forms, and memory range/alignment faults.
- Metadata-only XEX2 header inspector with bounded optional-header parsing (no decryption or execution).
- Big-endian 32-bit instruction decoding; compare instruction forms reject the reserved encoding bit and are covered by state-preservation tests; basic CR-field, CTR, and partial XER SO/OV/CA state (including selected carry-in arithmetic); smoke tests for arithmetic (including OE overflow, sticky SO, and record-form CR0 behavior for extended carry operations), 32-bit and 64-bit signed/unsigned register/immediate comparisons, record behavior, conditional/unconditional/link-register/count-register branches, byte/halfword/word memory access including zero-extension and sign-extension load semantics and tested update-form word operations, classified memory faults, fault-state preservation (failed loads/stores do not advance PC or corrupt registers/memory), and invalid/out-of-range operations.

- PPC64 `mullw` result semantics: the low 32-bit product is sign-extended into the 64-bit GPR; regression tests cover negative word results and overflow.
- C++17/CMake project structure.
- Procedural voxel chunk generation with grass, soil, and stone block IDs.
- Visible-face mesh generation to omit hidden internal faces.
- First-person movement and camera look math.
- Grid-based voxel raycasting for selecting blocks.
- Block placement and removal helpers.
- CPU software renderer with perspective projection, depth buffering, face lighting, and a simple sky background.
- GitHub Actions smoke test that generates and uploads `voxel-preview.ppm`.

## Build locally

Requires CMake 3.20+ and a C++17 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/legacy_voxel
```

The program writes `voxel-preview.ppm` in its working directory. Open it with an image viewer that supports PPM, or convert it to PNG with an image tool.

The special-register transfer subset supports `mfspr` and `mtspr` for XER (32-bit), LR, and CTR only; unsupported SPR numbers and reserved record-form encodings are rejected without changing CPU state. This is not a complete privileged-register implementation. The condition-register transfer subset supports `mcrf`, `mfcr`, and field-masked `mtcrf`; the `mtcrf` W form and record-form encodings are rejected. The implemented CR logical subset includes `crand`, `crandc`, `cror`, `crorc`, `crxor`, `crnand`, `crnor`, and `creqv`.

## General-purpose Xbox 360 emulation research status

The `x360::PpcCpu` module is only an instruction-interpreter experiment with a tiny bounded RAM model. It is intended to become a reusable Xenon CPU component for a multi-title emulator, rather than code tailored to one game. A separate XEX2 inspector reads only the public container header and optional-header table; it does not decrypt, unpack protected content, or execute the file. It does not load or execute `Default.xex`, and it is not an Xbox 360 emulator. It lacks the full Xenon CPU (including multiple hardware threads/VMX), complete PowerPC instruction coverage, full XER/FPSCR behavior and accurate exception semantics, complete PowerPC compare coverage (only selected signed and unsigned 32-bit/64-bit register and immediate variants are implemented), complete and hardware-validated branch-to-count-register support, a complete memory/MMIO map, guest operating system/kernel services, GPU/Xenos command processing, audio, storage devices, and title-specific runtime support. Its CR/CTR handling is intentionally partial and is not validated against real Xbox 360 execution traces. The uploaded archive was inventoried by filename and size only; proprietary game contents are not incorporated into this repository.

## Current limitations

- The renderer is a CPU proof-of-concept, not a GPU renderer.
- No keyboard/controller input loop or interactive game window yet.
- No collision physics, inventory, crafting, save/load, audio, or multiplayer.
- Chunk boundaries are currently handled as exposed faces; neighboring-chunk culling is not implemented.
- No PS4 SDK/toolchain integration and no installable PKG.

## Next milestones

1. Expand and validate the Xenon/PowerPC CPU core, including accurate state, exceptions, threads, and the VMX/vector unit.
2. Design a reusable guest address space, memory map, bus, and device interfaces instead of game-specific shortcuts.
3. Research documented Xbox 360 executable/container formats and implement a lawful loader path without bypassing access controls or using leaked source.
4. Build system/runtime compatibility layers and progressively model GPU (Xenos), audio, storage, timers, and input.
5. Create a multi-title test framework: small synthetic CPU/runtime tests first, then compatibility investigations across several legally testable games. Minecraft Xbox 360 Edition is one candidate, not the sole target.
6. Evaluate a legitimate PS4 homebrew backend only after the desktop emulator architecture is stable and the required development access/toolchain is available.

## Legal and technical boundaries

- Do not add leaked, proprietary, or decompiled Minecraft code.
- Do not include Minecraft textures, sounds, maps, branding, or other copyrighted game assets.
- Use original code and assets, or materials with licenses that permit the intended use.


The clean-room PowerPC interpreter also includes a limited word-shift subset (`slw`, `srw`, `sraw`, and `srawi`), with basic carry recording for arithmetic right shifts.

The interpreter also includes the selected sign-extension operations `extsb`, `extsh`, and `extsw`, including the record-form CR0 update. This remains partial instruction coverage, not a complete Xenon CPU implementation.

The partial PowerPC subset also covers `sld` and `srd` doubleword logical shifts. Shift amounts outside the supported low-five-bit range produce zero as specified by these instruction forms. It also includes `srad`, a 64-bit arithmetic right shift with sign extension and partial XER[CA] recording.

Additional memory regression tests verify that `stb` truncates to the low byte without changing adjacent memory, byte accesses permit unaligned addresses, `lbz` clears all upper GPR bits, and `sth` writes the low halfword in big-endian byte order with a matching `lhz` readback.

Byte-memory boundary tests also cover the final valid guest-RAM byte, rejection of the first out-of-range byte, preservation of a failed load's destination and PC, and preservation of memory after a failed byte store.

Update-form word-instruction tests also verify that `lwzu` and `stwu` reject `RA=0`, that `lwzu` rejects `RA=RT`, and that these invalid encodings leave guest registers and the program counter unchanged.

Selected XL-form `bclr`/`bcctr` decoding now rejects reserved bits 13-15 while preserving the architecturally separate `BH` field; regression tests verify invalid encodings do not alter `LR`, `CTR`, `CR`, or `PC`.
Conditional-branch tests additionally cover a not-taken linked `bc` (including CTR decrement and LR update) and a negative BD displacement to verify backward-branch sign extension. Relative `bc` target calculation uses unsigned 64-bit address arithmetic, avoiding signed-overflow undefined behavior for high guest addresses and preserving architectural wraparound; regression tests cover both cases. Relative unconditional `b` targets use the same modulo-64-bit arithmetic, with regression coverage for high-bit guest PCs and wraparound at the 64-bit boundary. Absolute `b` and conditional `bc` displacement sign extension and link-register return-address updates are also covered by regression tests. Conditional-branch regression coverage also verifies 64-bit CTR decrement wraparound from zero to `UINT64_MAX`. The `bc` BO-field truth table is additionally tested for unconditional branching, CTR-zero/nonzero outcomes, and both true/false CR-bit conditions, including checks that ignored state fields remain unchanged. The selected XL-form `bclr` and `bcctr` paths also have regression coverage for CTR-zero and CR predicates, aligned target selection, and preservation of CTR when it is used as the `bcctr` target.


The selected PowerPC `isel` instruction is implemented as a conditional GPR select using the indexed CR bit; regression tests cover both selection outcomes, CR bit 0/31 indexing, GPR0 as an ordinary source, and rejection of the unsupported record bit.


The selected `mcrxr` X-form instruction transfers XER[SO, OV, CA] into the requested CR field and clears those three modeled flags. Regression tests cover all three flags set, a partial flag combination, preservation of unrelated modeled XER bits, and rejection of reserved encodings.


The isolated CPU subset now includes DS-form `ld`/`ldu` and `std`/`stdu` with big-endian 64-bit memory access, 8-byte alignment and bounds checks, and update-form register validation. The `lwa` DS-form variant is implemented with signed 32-to-64-bit extension; tests cover positive/negative values, bounds faults, reserved encodings, and destination-register preservation. The CPU can also fetch one aligned big-endian instruction from guest RAM at `pc` via `step_from_memory()`, with explicit misalignment/out-of-bounds results. A bounded `run_steps(max_steps, executed_steps)` loop now executes sequential guest instructions up to a caller-supplied budget and stops at the first fetch/decode/memory fault, reporting how many instructions completed. This remains a partial single-threaded harness, not a complete execution runtime.


The DS-form load subset also implements `lwa` (load word algebraic): it reads a big-endian 32-bit word with word alignment and sign-extends it into the 64-bit GPR. Regression cases cover positive and negative values, alignment faults, and rejection of the reserved DS XO encoding.

`GuestMemory` also exposes checked byte reads/writes alongside the checked halfword, word, and doubleword APIs. Byte accesses intentionally have no alignment restriction; all checked widths distinguish out-of-bounds accesses, and multi-byte widths additionally report alignment faults. The byte-load/store instruction paths use these checked APIs.
