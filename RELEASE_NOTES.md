> **Pre-release:** builds and passes its automated tests (including an end-to-end test against the website), but hasn't been played in a live MCC match yet. Try it before a Halo night, not during one.

**For Halo MCC 1.3528.0.0 (Steam).** Install: download `AlphaRing-RingChief-*.zip`, unzip,
double-click `Install.bat` (or copy `WTSAPI32.dll` into
`Halo The Master Chief Collection\MCC\Binaries\Win64\`). Full steps: [INSTALL.md](https://github.com/Adam-Jackson-Engineer/AlphaRing/blob/ringchief/INSTALL.md).

Launch MCC with **Anti-Cheat Disabled**, then press **Sign in with a code** in the Ring Chief
window and enter the code on your phone at `halo.dronedude.app/code`.

### In this build
- **Controller layouts are now MCC's own, per game.** Each layout (Universal Default, Reclaimer, Zoom & Shoot, Bump & Jump, Green Thumbs, Infinite) now comes from MCC's own layout files for the game being played, so Halo CE, 2, 3, ODST, Reach and 4 each get their own correct version. Before, one hand-written table served every game and every button it didn't list (vehicle tricks, Banshee bomb, Hornet up/down, grenade cycling, Halo CE walking) ended up on Left Trigger, so LT did several things at once, especially in vehicles. Unused actions are now unbound. Buttons changed on the website are applied on top; if a change lands on a button another action uses in the same situation, that action moves to the freed button.
- **Save buttons to file** (overlay, each player's page): writes MCC's own buttons and the player's current buttons to `alpha_ring\layouts\` for checking.
- **Teams no longer reset by themselves:** the website's teams were re-applied whenever anything about the night changed (a score, a player joining, a reconnect), undoing teams picked in game. Now a player's team only changes when it changes on the website, or when the host presses Set teams / Balance / Shuffle.
- **Controller layouts fixed:** since September every layout bound actions after #10 two places off, so Scoreboard sat on Left Trigger (Zoom in Zoom & Shoot) and vehicle buttons were wrong. Layouts now use MCC's real action numbers, and layouts saved on the website are converted when loaded.
- **Nucleus Co-op: Ring Chief now connects.** Under Nucleus, MCC also loads Goldberg's Xbox Live emulator (`xlive64.dll`), which intercepts every web request in the game and answered Ring Chief's with a fake "404". Ring Chief now uses its own private copy of Windows' web library (`alpha_ring\rc_winhttp_*.dll`, copied from System32), which the emulator doesn't touch. Set `RINGCHIEF_SHARED_WINHTTP=1` to turn this off.
- **Diagnostics:** if the website refuses the in-game connection, the error now shows the address that answered, and the full reply is saved to `alpha_ring\hub-refused.txt` next to the DLL.
- **Join a group with its code:** type the group's add code (the one friends use on the website) in the Ring Chief window under "Join group". No password. When signed in, "Switch group" moves the PC to another group the same way.
- **Nucleus Co-op fix:** MCC could crash about 20-60 seconds after starting under Nucleus with "native split-screen" on. Cause: while installing its hooks, AlphaRing listed threads through a Windows call that MCC's built-in browser had half-hooked at that moment. AlphaRing now builds MinHook from source and lists threads another way.
- The live connection retries once without a proxy if the site answers 404.
- **Safer split-screen changes:** changing the number of players or turning AlphaRing on/off during a match now asks first ("Change during a match?"), and only one change is allowed every 3 seconds. Changes from the website or phone are refused during a match. (Changing these mid-match, or quickly in a row, could crash Halo.)
- Ring Chief sign-in (code from your phone, or Group ID and password; remember on this PC, play offline).
- Profiles, armor, controls and teams come from the group on halo.dronedude.app; phone edits apply live.
- One PC connection shared by every MCC window on that PC (works with Nucleus Co-op), with failover.
- Players can pick their screen in the overlay or tap "That's me" on their phone.
- Local backups of the group's profiles on each PC (Ring Chief window → Local backups): play offline from any of the last 20.

### New in pre5
- **Sign in with a code** from your phone. No group or password needed.
- **Phone remote:** turn AlphaRing on/off, set the number of players, and choose who sits where
  and which controller they use, per screen.
- Friends enter the code on the screen: their Spartan loads on that PC.
- In the game: switch group, see the group's join code, add and remove players (group hosts).
- Choose the controller for every player in the Ring Chief window.

### New in pre4
- Double-click `Install.bat` / `Uninstall.bat` in the zip: no PowerShell steps, and Windows' block on
  downloaded scripts no longer stops the installer. Same mod DLL as pre3.

### New in pre3
- Default: player N uses controller N, keyboard & mouse off (choose per screen in the Ring Chief window).
- Ring Chief and Session Details open at launch; "Splitscreen" is now "Advanced settings".
- Fixed controller layouts binding Sprint, Equipment, Scoreboard and left-weapon to the wrong actions.
- Layouts changed on the website ("Modded Zoom & Shoot") apply in game.
- Mouse: the multi-window blur fix only runs with Nucleus; overlay only keeps clicks on its own windows.

### Known limits
- Kills/deaths aren't read from the game yet; the host records scores on the website.
- Armor item numbers from the website haven't been confirmed in every game yet.

Check the download against `SHA256SUMS.txt`.
