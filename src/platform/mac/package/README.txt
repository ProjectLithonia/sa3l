Sonic Advance 3 (sa3mac) — Native macOS Port
============================================

Note: This is a native macOS port forked from the independently maintained
GBA decompilation. It targets macOS only (not GBA compilation).

Setup (ROM Assets Required):
  Place your legally dumped Sonic Advance 3 (Europe) GBA ROM
  (matching sa3.sha1, 16 MiB) at:
    ~/Library/Application Support/sa3mac/SonicAdvance3/baserom_sa3.gba
  (You can also place baserom_sa3.gba right beside Sonic Advance 3.app.)

Controls (Default Keyboard / Gamepad — all remappable in Options or Start -> Select):
  D-Pad:            WASD               |  D-Pad / Left Stick
  Jump / Confirm:   J                  |  South Button (A)
  Attack / Back:    K                  |  East Button (B)
  L / Prev:         Q                  |  Left Shoulder
  Partner (R):      E                  |  Right Shoulder
  Select:           Right Shift        |  Back
  Start / Pause:    Enter              |  Start

In-Game Config & Options:
  During gameplay: Press Start (Enter) to pause, then Select (Right Shift / Pad Back)
  to open the In-Game Config menu ("SELECT FOR GAME" exits back to pause).
  From Title -> Options: Configure Display/FOV, Keyboard, Controller, In-Game Actions,
  and Mods (Mod Loader is Options-only).

Hotkeys:
  F2:                                Cycle Aspect Ratio (3:2 .. 21:9, Auto)
  [ / -  and  ] / =  (or Wheel):     Zoom Out / In (0.50x .. 2.00x)
  0:                                 Reset Camera Zoom (1.00x)
  Alt + Enter:                       Toggle Fullscreen
  Ctrl + R:                          Soft Reset

Mods (.zip Patch Archives):
  Open Options -> Mods and choose "OPEN MOD FOLDER" to inspect your mods directory:
    ~/Library/Application Support/sa3mac/SonicAdvance3/mods/
  Included sample .zip mods:
    - 100% Save (100_percent_save.zip): Generates a 100% completed save file
    - All Chao  (all_chao.zip):         Unlocks all Chao on your next new game
  Toggle mods On/Off, drop new .zip mods into the folder, and choose "RESET GAME"
  to restart with your selected mods active.
