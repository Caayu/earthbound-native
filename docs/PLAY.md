# SNES Runtime 0.3.0 for Windows x64

Extract the whole ZIP to one folder. Keep `SDL3.dll` beside
`earthbound-native.exe`. If Windows reports a missing MSVCP or VCRUNTIME
DLL, install the Microsoft Visual C++ x64 Redistributable.

## Start

Double-click the executable and choose one uncompressed `.sfc` or `.smc`
file. Cancel to exit. You can also drag a file onto the executable or run
this command in PowerShell from the extracted folder.

```powershell
.\earthbound-native.exe --rom "C:\Homebrew\My program.sfc"
```

Use only trusted, legally obtained local files. The player includes no
cartridges or firmware. It reads your file into memory and never modifies
it. **In-game saves last only until you exit.** There are no save states.

## Controls

| SNES | Keyboard | Gamepad |
| --- | --- | --- |
| Directions | Arrow keys | D-pad |
| B / A | Z / X | Bottom / right |
| Y / X | A / S | Left / top |
| L / R | D / C | Left / right shoulder |
| Start / Select | Enter / Right Shift | Start / Back |

Press P or Space to pause and resume. R resets the console. F2 switches
between square pixels and 8:7. F3 toggles VSync. F11 toggles borderless
fullscreen. Escape leaves fullscreen or quits the window. Q always quits.
Reopen the player to change cartridges.

## Compatibility

Basic LoROM, HiROM and ExHiROM, in whole 32 KiB banks up to 8 MiB, with
an optional 512-byte copier header. The header selects NTSC or PAL timing.
The native x64 application interprets guest instructions through LakeSnes.
Classic uses nearest-neighbor scaling. The first connected gamepad is used.
Audio playback is optional when a device is unavailable.

Special cartridge chips, archives and nonstandard SPC startup routines can
prevent a program from working. The interpreter runs in process. Compatibility
was tested with original homebrew. See the bundled licenses for attribution.

To test the display without a cartridge, run
`.\earthbound-native.exe --scene native`. The experimental scene runs a small
synthetic program translated to C++ during the build. It should end at 42.
