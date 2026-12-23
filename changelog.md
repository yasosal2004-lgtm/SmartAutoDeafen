# v0.4.2

- Text fields: no right-click menu (Select All, Clear...) and no text selection (double click, dragging, Ctrl+A).
- "Ignore noclip / speedhack" is now "Speedhack detection". Noclip and Ignore Damage are no longer checked.
- Editing a Start %: the check mark is replaced by a "Save" button, so it is not confused with the on/off checkbox.

# v0.4.1

- Bigger pencil, slightly smaller pause button.
- A Start % typed back to the startpos's own number is no longer green (it counts as automatic again).
- More space between headers, buttons and lists, so text no longer touches other parts of the window.
- Lists have a dark frame around them.

# v0.4.0

- New look: the game's own green settings button, GD-style brown lists, round pause button with the mod icon, mod logo.
- Explanations moved from text lines into the game's "i" buttons.
- Simpler headers ("%" and "Deafen"), the Preview window is now called "Percentages".
- The pause button goes into the right button column of the pause menu (needs the Node IDs mod, installed automatically).

# v0.3.1

- Fix: "Ignore noclip / speedhack" blocked the mod even with no cheats. The detection is rewritten (same idea as Blitzkrieg Tracker):
  - speedhack: real time is compared with game time, time warp triggers of the level are allowed;
  - noclip: two different hazards touched without dying (one is not enough, the game itself can call it once);
  - the game's own "Ignore Damage" option counts too.
- The Settings window shows what is detected right now ("Detected right now: ..."), even when the switch is off.

# v0.3.0

- Fix: switching "Deafen on pause" while the game is paused now takes effect at once (you are undeafened / deafened right away).
- Fix: turning "Active" on in the middle of an attempt now works. If the deafen point is already behind you, the mod deafens on the next frame.
- Changing Deafen at %, Start %, 2.1 / 2.2 or any switch while playing re-checks the running attempt. Turning "Mod enabled" off undeafens you.
- New setting "Undeafen at %" (100 by default): the sound comes back when you reach it. It must be higher than the Deafen at % of the startpos.
- New setting "Ignore noclip / speedhack" (off by default). Speedhack is found by the game speed. Noclip is found when you touch a hazard and survive, so it is noticed only after the first hit.
- The deafen key is pressed faster: one permanent worker thread, all keys of a combination sent in a single call, key held for 20 ms (was 40).

# v0.2.0

- Deafen key can be several keys pressed together (up to 4), recorded in the "Set" window.
- New option "Deafen on pause" (off by default). When it is off, pausing undeafens you and resuming deafens you again.
- "Deafen in practice" is now off by default.
- You are undeafened when you die (as before).

# v0.1.0

- First version.
- Per-startpos "Deafen at %" with automatic startpos detection.
- Pause menu button, settings window and Preview window (2.1 % / 2.2 %).
