# Native Windows builds for x86 and x64

Build and run Fallout: New Vegas from one maintained source tree using modern
Visual C++ tools on Windows, targeting both **Win32 (x86)** and **x64**.
Prioritize working native builds over matching the retail executable byte for byte.

## What counts as done

For **each** architecture, independently verify:

1. **Compile:** A clean checkout builds all game and support sources from
   Visual Studio and the command line using documented, architecture-matched
   dependencies. No hand-edited temporary sources are required.
2. **Link:** A normal Windows executable links with no unresolved symbols,
   duplicate definitions, forced links, or placeholder implementations used
   to bypass missing behavior.
3. **Launch:** The newly built executable loads the user's installed game
   data and reaches the main menu without launching the retail executable.
4. **Play:** Start a new game or load an isolated test save, enter the world,
   and verify player input and a menu interaction. Preserve the installed
   game and existing saves.

## How to work

Keep shared logic in one implementation. Use native pointer and allocation
sizes in memory, keep file formats and IDs fixed-width, and check layouts
on both targets. Isolate architecture-specific code at the boundaries that
require it. Fix callers and implementations together, test the affected
section on both targets, then check the full link. Report compile, link,
launch, and gameplay results separately; a passing object build is not a
runnable game.
