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
