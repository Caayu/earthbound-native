# SNES core selection, 2026-12-17

Inspected the canonical trees and license files with Git in temporary,
single-commit clones, without checking out submodules. No reference clones
from this workspace were used.

## [LakeSnes](https://github.com/angelo-wf/LakeSnes/tree/9db90b86e46a377609305e298dd92d71cd1d4c8a)

- Full snapshot `9db90b86e46a377609305e298dd92d71cd1d4c8a`, 2023-12-02.
  Archived. No gitlinks. [LICENSE.txt](https://github.com/angelo-wf/LakeSnes/blob/9db90b86e46a377609305e298dd92d71cd1d4c8a/LICENSE.txt)
  grants MIT rights with copyright and permission notice retention. No
  conflicting notices in the selected C modules. Only the C standard library
  is required. No additional runtime DLL.
- Use CPU, bus, cartridge mapping, DMA, input, PPU, SPC, DSP, state helper
  and APU logic. Exclude the embedded APU boot array, whose separate origin
  is unclear. Only the filtered sources enter the build. Exclude the
  permissive file loader, front end, SDL2, ZIP/miniz, tracing, icons and
  packaging. No prebuilt emulator or game images required.
- Approved within [ADR-0008](../decisions/ADR-0008-snes-runtime.md).
  Pin the codeload tarball by SHA-256
  `9cddcb8ebf233856b02c27d2b79e9e4d115ca866c114ab6a8e0bf31184249cfb`.
  Keep upstream's complete notice in the bundle. Restrict inputs to trusted
  local software. This archived C core has no sandbox or completeness guarantee.

## [Snes9x](https://github.com/snes9xgit/snes9x/tree/e466fef5b122825090097eb78370638d554fd492)

- Blobless snapshot `e466fef5b122825090097eb78370638d554fd492`, 2026-12-13.
  [LICENSE](https://github.com/snes9xgit/snes9x/blob/e466fef5b122825090097eb78370638d554fd492/LICENSE)
  imposes personal/noncommercial restrictions and notice retention.
  Commercial permission would be needed and some authors exclude it.
  Rejected before integration or transitive license clearance.
- The root license also lists special terms for JMA, snes_ntsc and xBRZ.
  Six uninitialized gitlinks cover SPIRV-Cross, cubeb, glslang, Vulkan
  headers, libpng and zlib. Other external trees include fmt, glad, ImGui,
  stb and VulkanMemoryAllocator-Hpp. PNG resources present. No source,
  assets, ports, build tools or runtime dependencies selected.
