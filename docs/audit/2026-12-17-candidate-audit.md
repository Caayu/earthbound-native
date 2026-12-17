# Candidate Dependency, License & Provenance Audit — 2026-12-17

- **Date:** 2026-12-17
- **Milestone:** `v0.1.0-B`
- **Repository license (original works only):** `MIT` (approved by copyright
  holder `Caayu` on 2026-12-17; see [ADR-0004](../decisions/ADR-0004-repository-license.md))
- **Scope:** All five local, git-ignored reference clones under `candidates/`.
  Inspection was read-only against repository metadata, license/notice files,
  `.gitmodules`, build manifests, and `README.md` headers.
- **Outcome:** **None** of the five candidates are incorporated in `v0.1.0-B`.
  Zero files, snippets, binaries, or gitlinks were copied from `candidates/`.
- **Disclaimer:** This is a technical engineering record of observed license
  texts and provenance metadata, not formal legal advice.

## 1. Summary Matrix

| Candidate | Observed `HEAD` (short) | Root License | Transitive / Embedded Concerns | Submodules (Local State) | Verdict |
| --- | --- | --- | --- | --- | --- |
| `BrianPugh-earthbound` | `228e9391` | None (all rights reserved) | `lakesnes` (`MIT`), `incbin.h` (no vendored license file), `asm/` disassembly, README calls project "open-source" without a license | 1 (`tamp`, uninitialized) | **Do not incorporate** |
| `EarthBoundRecomp` | `fe1155dc` | None (all rights reserved) | 5 committed game screenshots; pins `snesrecomp` and `Yoshifanatic1/EarthBound-Disassembly` | 1 (`snesrecomp`, uninitialized) | **Do not incorporate** |
| `Herringway-ebsrc` | `89535178` | None (all rights reserved) | Full 65816 disassembly of *EarthBound* / *Mother 2* (not a native PC engine) | 0 | **Do not incorporate** |
| `Phase-Distorter` | `d6b5802b` | `MIT` *(root only; see caveat)* | `generated/` derives from unlicensed `Herringway/ebsrc`; bundles `spc_dsp` (`LGPL-2.1-or-later`), `imgui` (`MIT`), `sdl2` (`zlib`), `crt-lottes-fast` (`Unlicense`), GCC runtimes (`GPL-3.0` + exception), prebuilt binaries, 7 release ZIPs, 6 game screenshots | 0 | **Do not incorporate** |
| `snesrecomp` | `5307c635` | `PolyForm-Noncommercial-1.0.0` + `PERMISSIONS.md` | Non-OSI, noncommercial; mixed `MIT`/`ISC`/`PD`/`PolyForm` attributions; duplicated/conflicting `S-DD1` section in `THIRD_PARTY_ATTRIBUTION.md`; game screenshots in `docs/`; rejects MSVC on Windows | 6 (all uninitialized) | **Do not incorporate** |

---

## 2. Detailed Candidate Evaluations

### 2.1 `candidates/BrianPugh-earthbound`

- **Upstream URL:** `https://github.com/BrianPugh/earthbound.git` *(local partial clone: `[blob:none]`)*
- **Full `HEAD`:** `228e93914f7d7859ac39caae8aa5259c754f2068` (2026-11-10)
- **Root license observed:** **None.** No `LICENSE`, `COPYING`, or `NOTICE` file
  exists at the repository root, and `git grep -i SPDX-License-Identifier`
  returned no matches. Although `README.md` describes the repository as "an
  open-source reimplementation," an unqualified README statement is not a valid
  license grant; by default all rights remain reserved.
- **Provenance & scope:** C11 reimplementation and asset extractor (`ebtools`)
  alongside an `asm/` 65816 disassembly sharing the `ebsrc` lineage (`README.md`
  title is `# ebsrc`, with `earthbound.yml`, `mother2.yml`, and
  `earthbound-1995-03-27.yml`). Desktop port (`port/unix/`) targets SDL2; also
  includes an embedded RP2040 port and SNES scaffolding.
- **Transitive dependencies & submodules:**
  - `src/vendor/lakesnes/` — `MIT` (`src/vendor/lakesnes/LICENSE.txt`,
    `Copyright (c) 2021-2023 angelo_wf and contributors`).
  - `src/vendor/incbin/incbin.h` — authored by Dale Weiler; **no** license file
    is present under `src/vendor/incbin/` (upstream license would need direct
    verification prior to any reuse).
  - Submodule `src/vendor/tamp` -> `https://github.com/BrianPugh/tamp`, pinned
    at `32034abf367d6bf2ee7a25cce8f64482cb955a65` (**uninitialized** in local
    clone; license not locally verified).
  - External runtime/build tooling: SDL2 (system/`find_package`), Python >=3.10
    (`pyproject.toml`: `pyyaml>=6.0`, `cyclopts>=3.6`, `Pillow>=9.0`,
    `pydantic>=2.0`, `hatchling`, `hatch-vcs`); ROM reassembly requires `ca65`
    v2.19+, `spcasm` v1.1.0+, and GNU Make.
- **Restrictions & permissions required:** Written/explicit license grant from
  all repository copyright holders and upstream `ebsrc` contributors, local
  license verification of `tamp` and `incbin.h`, and legal review of the
  disassembly/C derivation chain.
- **Verdict:** **Do not incorporate.** Keep strictly ignored as an external
  reference.

### 2.2 `candidates/EarthBoundRecomp`

- **Upstream URL:** `https://github.com/nickclyde/EarthBoundRecomp.git`
- **Full `HEAD`:** `fe1155dc26ffc40df36a8003dd0e639e17af3349` (2026-07-31)
- **Root license observed:** **None.** No `LICENSE`, `COPYING`, or `NOTICE` file
  and zero `SPDX-License-Identifier` tags. All rights reserved by default.
- **Provenance & scope:** Early bring-up static-recompilation host targeting
  *EarthBound (USA)* on top of `snesrecomp` (LLE interpreter tier booting to
  title/file select per `README.md`). Uses C11, CMake >=3.16, Ninja, Python 3,
  and SDL3 (with SDL2 fallback). Note: `CMakeLists.txt` disables compiler
  warnings on non-MSVC (`-w -Wno-implicit-function-declaration`).
- **Transitive dependencies, submodules & embedded files:**
  - Submodule `snesrecomp` -> `https://github.com/mstan/snesrecomp.git`, pinned
    at `27197198522b1ddec502be2fc8d76401a8cbe238` (**uninitialized** locally;
    see section 2.5 for `snesrecomp`'s `PolyForm-Noncommercial-1.0.0` terms).
  - External reference pin `refs/eb-disasm.pin` ->
    `https://github.com/Yoshifanatic1/EarthBound-Disassembly`
    (`313657d1f74888b4d8c619c602581673883bd15a`, 2021-01-11, not locally cloned
    or verified).
  - Optional (disabled) `recomp-ui` Dear ImGui launcher referenced in
    `CMakeLists.txt`.
  - **Committed proprietary-game screenshots:** `docs/screenshots/` contains 5
    PNGs (`01-nintendo.png`, `02-halken.png`, `03-intro.png`, `04-title.png`,
    `05-file-select.png`), which violate `earthbound-native` policy
    ([ADR-0001](../decisions/ADR-0001-repository-security-and-pre-commit.md)).
- **Restrictions & permissions required:** Explicit license grant from the
  author, explicit approval/compliance for `snesrecomp` and its transitive
  submodules, and exclusion of all committed game screenshots.
- **Verdict:** **Do not incorporate.**

### 2.3 `candidates/Herringway-ebsrc`

- **Upstream URL:** `https://github.com/Herringway/ebsrc.git` *(local partial clone: `[blob:none]`)*
- **Full `HEAD`:** `895351780572079d6afec606d870960b42fe4b8a` (2026-12-09)
- **Root license observed:** **None.** No license files and zero
  `SPDX-License-Identifier` tags. All rights reserved by default.
- **Provenance & scope:** Complete 65816 assembly disassembly of *EarthBound*
  (US retail, US 1995-03-27 prototype) and *Mother 2* (Japan) that reassembles a
  SNES ROM using user-extracted assets. It is **not** a native desktop host or
  renderer.
- **Transitive dependencies (external build tools only):** `ebbinex`, `ca65`
  v2.19, `spcasm` v1.1.0+, GNU Make, Git. Zero submodules.
- **Restrictions & permissions required:** Explicit license from all disassembly
  contributors and independent legal clearance regarding copyright in the
  disassembly of original game code.
- **Verdict:** **Do not incorporate.**

### 2.4 `candidates/Phase-Distorter`

- **Upstream URL:** `https://github.com/TheRunaway5/Phase-Distorter.git`
- **Full `HEAD`:** `d6b5802b4e6fec5c1f3c6781e31037d299870e24` (2026-10-19)
- **Root license observed:** `MIT` (`LICENSE`, `Copyright (c) 2026 TheRunaway5`).
  **Critical provenance caveat (`NOTICE.md`):** explicitly declares that the CPU
  program translation derives from `Herringway/ebsrc` commit
  `0197d6c13ef11ad3280e9388e08a646ab1030d15` (which had **no** top-level
  license) and that the repository *"does not assign a new blanket license to
  upstream or third-party work."*
- **Provenance & scope:** Standalone C++20 (`CMakeLists.txt` >=3.20) desktop
  port using SDL2 and an OpenGL 2.1 presenter, with CTest verification. Ships
  pre-generated C++ instruction sites under `generated/` (`145,774` US and
  `138,660` JP 65816 sites, `2,163` shared SPC700 sites, plus `808` US / `783`
  JP continuation routines) derived from the unlicensed `Herringway/ebsrc`
  checkout, plus debug teleport labels/coordinates derived from source.
- **Transitive dependencies (vendored under `cpp/external/` & `launchers/`):**
  - `cpp/external/imgui` — `MIT` (`Copyright (c) 2014-2025 Omar Cornut`).
  - `cpp/external/spc_dsp` — `LGPL-2.1-or-later` (Shay Green, standalone S-DSP
    from `snes_spc`; imposes source availability and relinkability obligations
    when redistributed).
  - `cpp/external/sdl2` — `zlib` (`Copyright (C) 1997-2025 Sam Lantinga`).
  - `cpp/external/crt-lottes-fast` — `Unlicense` / Public Domain (Timothy Lottes
    / hunterk). Note: CRT shaders are also outside `earthbound-native`'s initial
    scope ([ADR-0002](../decisions/ADR-0002-initial-graphics-direction.md)).
  - Bundled Linux GCC runtime libraries (`launchers/linux/lib/licenses/`):
    `GPL-3.0` + `GCC Runtime Library Exception`.
  - Submodules: None (`.gitmodules` absent).
- **Embedded binaries & media (incompatible with `ADR-0001`):** Commits prebuilt
  executables and shared libraries (`launchers/windows/bin/eb_cpp.exe`,
  `SDL2.dll`, `launchers/linux/bin/eb_cpp`, `libSDL2-2.0.so.0`), 7 release ZIP
  archives (`releases/*.zip`), app icons, and 6 gameplay screenshots
  (`docs/screenshots/*.png`).
- **Restrictions & permissions required:** Cannot incorporate `generated/` or
  any `ebsrc`-derived code without licensing clearance on `Herringway/ebsrc`.
  Reusing `spc_dsp` requires `LGPL-2.1-or-later` compliance. Prebuilt binaries,
  archives, and screenshots must never enter tracked paths. Even purely
  original `MIT`-licensed frontend files would require documented provenance
  isolation and preservation of the `MIT` copyright notice.
- **Verdict:** **Do not incorporate.**

### 2.5 `candidates/snesrecomp`

- **Upstream URL:** `https://github.com/RetroPortingToolKit/snesrecomp.git` *(local partial clone: `[blob:none]`)*
- **Full `HEAD`:** `5307c635483a65ed007d696549e7ed7af9a90a81` (2026-12-10)
- **Root license observed:** `PolyForm-Noncommercial-1.0.0` (`LICENSE`),
  accompanied by `PERMISSIONS.md` (`Copyright (c) 2026 Matthew Stanley`).
  - **Not OSI-approved open source:** restricts use, modification, and
    distribution to noncommercial purposes; prohibits sublicensing/transfer;
    includes a patent license with a patent-defense termination clause.
  - **`PERMISSIONS.md`:** standing additional permission allowing voluntary
    donations, tips, crowdfunding, sponsorships, and advertising revenue
    **only** while the software, built games, and updates remain strictly free
    of payment (no paid access, paid early access, or subscriptions). Any
    distribution relying on it must include `PERMISSIONS.md` or its URL
    alongside `LICENSE`. Commercial uses outside those terms require separate
    permission (inquiries via `<https://1379.tech>`).
- **Submodules (6 — all uninitialized in local clone; licenses NOT verified):**
  1. `lib/recomp-net` -> `RetroPortingToolKit/recomp-net.git` (`7a4d330ecf995b881d167234da3c0b01675fd512`)
  2. `lib/retcomm-rbengine` -> `RetroPortingToolKit/rbengine.git` (`2a03e73693acee0fb78076ea058642c931bef12e`)
  3. `external/shared-cores/recomp-mod-core` -> `mstan/recomp-mod-core.git` (`7bf874d692243bba04edba9c277bb6b28153a5d8`)
  4. `external/shared-cores/recomp-persistence-core` -> `mstan/recomp-persistence-core.git` (`6d5d4a17284a1871087d6c06575c505b8de29ba2`)
  5. `external/shared-cores/recomp-input-core` -> `mstan/recomp-input-core.git` (`9eb46f920365d14f544c28b653cfe07e21687670`)
  6. `external/shared-cores/recomp-diagnostics-core` -> `mstan/recomp-diagnostics-core.git` (`d68c0783fa2b0c262ef36323b6abb54ce6417211`)
- **Transitive/attributed components (`THIRD_PARTY_ATTRIBUTION.md` & `recompiler-rs/Cargo.toml`):**
  - `snesrev/zelda3` & `snesrev/smw` C runner/PPU — `MIT` (must ship notice in
    binary redistributions; upstream stays `MIT`, derivative code is
    `PolyForm-Noncommercial-1.0.0`).
  - `LakeSnes` (`angelo-wf/lakesnes`) 65816 CPU interpreter — `MIT`.
  - `ares` Cx4, DSP-1, and SA-1 coprocessor cores — `ISC` *(not used by
    EarthBound, which is HiROM + FastROM + SRAM)*.
  - `libretro.h` — `MIT`.
  - `glLoadGen` (`third_party/gl_core`) — `MIT` (unencumbered generated loader).
  - `stb_image` (`third_party/stb`) — `MIT` OR Public Domain.
  - `psxrecomp_color_lut` (`third_party/psxrecomp_color_lut`) — upstream lineage
    `MIT OR Apache-2.0`; PSXRecomp C adaptation `PolyForm-Noncommercial-1.0.0`.
  - `recompiler-rs/` — Rust 2021 (MSRV `1.85`), depends on `serde_json = "1"`,
    derived from `MIT`-licensed `perplexes/snesrecomp`, licensed under
    `../LICENSE` (`PolyForm-Noncommercial-1.0.0`).
  - Optional non-vendored `snesref` developer dependencies: SDL2 (`zlib`),
    bsnes libretro core (`GPL-3.0`), Snes9x libretro core (Snes9x
    non-commercial license).
  - **Internal attribution discrepancy observed:**
    `THIRD_PARTY_ATTRIBUTION.md` contains a duplicated `S-DD1 decompression
    implementation` section. Lines 361–412 classify `sdd1.{c,h}` as cleared
    Public Domain (Andreas Naive), whereas lines 413–436 state *"License status:
    review required... non-commercial and GPL-family emulator code."* (Although
    *EarthBound* does not use S-DD1, this discrepancy would need resolution
    before trusting the shared runner tree as a whole.)
- **Embedded media:** `README.md` embeds gameplay screenshots stored under
  `docs/assets/games/`.
- **Toolchain constraints:** Multi-language stack (C11, Python, Rust 1.85+,
  CMake). Per `README.md` line 24, **Windows source builds use MinGW GCC/G++;
  MSVC is rejected at configure time.**
- **Restrictions & permissions required:** Adopting `snesrecomp` is **not**
  compatible with keeping `earthbound-native` purely `MIT`. It would require an
  explicit policy decision to adopt `PolyForm-Noncommercial-1.0.0` +
  `PERMISSIONS.md` (and propagate `LICENSE`, `PERMISSIONS.md`, and
  `THIRD_PARTY_ATTRIBUTION.md` in all distributions), auditing all 6
  uninitialized submodules, resolving or excluding the `S-DD1` discrepancy, and
  accepting the MinGW/Rust/C11 toolchain footprint instead of MSVC on Windows.
- **Verdict:** **Do not incorporate.** Remains a non-incorporated external
  reference only.

---

## 3. Architectural & Licensing Implications

1. **Three candidates (`BrianPugh-earthbound`, `EarthBoundRecomp`,
   `Herringway-ebsrc`) lack any license** and cannot be copied or linked without
   explicit authorization from their rights holders.
2. **`Phase-Distorter` has an `MIT` root license, but its generated game
   program depends on unlicensed `Herringway/ebsrc`**, plus `LGPL-2.1-or-later`
   (`spc_dsp`), prebuilt binaries, and game screenshots.
3. **`snesrecomp` has a clear license (`PolyForm-Noncommercial-1.0.0` +
   `PERMISSIONS.md`),** but it is non-OSI/noncommercial, has 6 unaudited
   submodules, contains an internal `S-DD1` attribution conflict, and rejects
   MSVC on Windows.
4. **Conclusion for `ADR-0003`:** `earthbound-native` proceeds as an
   **independent, clean-room C++20 codebase** with **zero** candidate code
   incorporated. Future standalone, permissively licensed libraries (such as
   `SDL3` under `zlib` or `Catch2` under `BSL-1.0` in `v0.1.0-C`) must be added
   directly from upstream with their own provenance record in
   [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) and a dedicated ADR.
   *(Note: if any standalone permissive upstream library such as `LakeSnes`
   [`MIT`] or `ares` [`ISC`] is ever considered in `v0.2.0+`, it must be audited
   directly from its canonical upstream repository rather than copied out of
   `candidates/`.)*
