# Changelog

All notable changes to Olduvai. Versioning follows semver once 1.0.0
lands; 0.x releases were beta through 0.9.7, and from 0.9.8 are release
candidates for 1.0.0.

## Unreleased

## 0.9.13 — 2026-12-28

- **Added: margin enemies walk** (*Options → Video → Margin enemies*,
  `--margin-enemies`).  In Enhanced widescreen the margins show the
  neighbouring screens, whose monsters used to stand at their posts.  Now
  the ones already woken on an earlier visit walk their platforms there; a
  screen not yet visited shows none walking, since nothing spawns before you
  reach it.  **Walk**, the default, only shows them.  **Live** also hands
  them to play when you walk into their screen: a monster carries on from
  where it was walking, unless it is near the edge you arrive at or not at
  your height, where it waits hidden as in the original.  **Still** keeps
  them standing.  Classic is unchanged, and a replay plays as recorded
  unless `--margin-enemies` is given.
- **Added: Vivid colour** (*Options → Video → Colour*, `--colour`).
  Enhanced draws the art with more saturation and a little more contrast,
  by default; Original keeps the game's palette.  Classic is unchanged.
  On the slowest handheld it costs about a tenth of a millisecond a frame.
- **Added: De-dither** (*Options → Video → De-dither*, `--dedither`).  Much
  of the art is shaded with checkerboard dither, which the upscalers turned
  into a wormy pattern, most of all on level 3's rock walls.  Enhanced now
  turns that dither into the tone between its two colours before upscaling.
  Strict, the default, takes only checkerboards and alternating lines; Loose
  also takes their edges; Off draws the art as it was.  Classic is unchanged.
- **Changed: Widescreen has its own row** under *Options → Video*.  Aspect
  now offers the picture shapes (Keep, 4:3, Stretch), and Widescreen, which
  is a different layout that needs Enhanced, is switched on and off on its
  own row; in Classic it says so instead of falling back without a word.
  Turning it off returns to the shape you had.  `play.json` and `--aspect`
  are unchanged.
- **Changed: an Xbox pad's buttons are named as printed** in the Controls
  menu and on the Shortcuts screen: LB, RB, LT, RT, Back and Start, where
  every pad used to read L1, R1, Select and Start.  A pad the system cannot
  name keeps the neutral names.
- **Changed: `--window WxH` is the window's size in pixels on a high-DPI
  screen too.**  On a Retina Mac `--window 640x480` opened a window with
  four times the pixels; it now has 640x480, so a handheld's panel can be
  tried at its real size, and a handheld profile's automatic scale and
  aspect take that size as the panel.
- **Changed: a game over exits 0** in one-pass runs (`--replay`,
  `--record-inputs`, `--play-frames`), as a boss-level game over already
  did.  Exit 1 now means only that the game stopped on an error.
- **Fixed: starting the KNULLI port no longer freezes the TrimUI Smart Pro.**
  The launcher script could set off a bug in that firmware's storage layer,
  and the whole device stopped on a black screen until a forced restart.
  The launcher no longer does what sets it off.
- **Fixed: smooth motion on handhelds, and on every vsync display.**
  Handhelds with KMSDRM displays (the A12, A13, R36S) drew two pictures a
  tick: the check that keeps vsync on there never matched SDL's name for the
  driver.  They now draw one each refresh, about 58 a second instead of 37
  on the A13, with the CPU busier (28% against 19%).  Where the game's own
  step takes time the fill also ran the game slow, 15 ticks a second instead
  of 18 on a handheld; each tick now ends a tick after the last.  And every
  picture is now placed by when it is shown, on one timeline across ticks:
  a move shows sooner, and on the A13 98% of steps between pictures are even
  instead of 87% (99% instead of 98% on a 144 Hz desktop).
- **Fixed: a recorded run plays the same game in Enhanced as in Classic.**
  `--replay` (and the timedemo built on it) fed its inputs by loop, and
  Enhanced's level-start arrival, teleport clouds and cave emerge add
  loops in which game time stops, so a run recorded in one mode went
  astray in the other: the level 1 timedemo died early in Enhanced.
  Inputs now count the ticks that ran, in recording and in playback.
- **Fixed: Enhanced's cave-sign teleport no longer takes an extra step.**
  On the tick the player touches the sign, Classic teleports at once and
  the walk does not run; Enhanced, which plays its departure clouds first,
  let the player walk one more step there, which shifted the walk cycle
  from then on.
- **Fixed: level 7's sleeping dinos sleep in the margins too.**  In
  Enhanced widescreen a neighbouring screen's sleeping dino was drawn
  standing awake (margin enemies Still), or not at all (Walk and Live), so it
  changed or appeared as you walked over.  It now lies asleep at its post, as
  on its own screen; Walk and Live show it once you have been on its screen.
- **Fixed: the level 2 boss's small dinos come and go at the edge of a
  wide screen.**  On a screen wider than 16:9 the widescreen arena's margins
  showed them appear and vanish halfway across the margin, where the game
  starts and drops them.  They are now drawn walking in from beyond the
  screen's edge and flying out past it.  The fight itself is unchanged.
- **Fixed: the F5 bug-report form keeps the widescreen margins.**  While
  the form was open the picture fell back to the 320-wide view with black
  side bars; it now draws over the full widescreen picture, as the pause
  menu does, on platform levels and in boss fights.  The saved report was
  not affected.
- **Fixed: on macOS the first level no longer waits for the MIDI system.**
  Starting a level asked macOS for its MIDI ports, which can take most of a
  second when the system's MIDI service is not yet running.  The game now
  asks only when you change *Options → Audio → Sound card*.
- **Fixed: the mouse pointer is hidden from the game's first picture.**  It
  showed over the window for about two seconds after launch, because where
  it rested at the start counted as a move.  It still shows when you move
  the mouse and hides again 1.5 s after.
- **Fixed: when the game has to stop, it says why.**  Damaged game files
  used to end the game without a word on screen, from a handheld's Ports
  menu as if nothing had started; now it names the game folder and what is
  wrong in a message box, or on a page where the system has no box.  Any
  other error says what failed instead of blaming the game files.
- **Fixed: a setting the game does not know no longer stops it.**  A value
  in `play.json` that this build does not take, in any of ten settings
  (`aspect`, `banner_fx`, `colour`, `dedither`, `display_mode`, `hd_font`,
  `hd_profile`, `margin_enemies`, `output_filter`, `transitions`), ended
  the game at start-up, so a file written by a newer version, or one typo,
  kept it from running.  It now says so in the log and uses the default.  A
  wrong value given on the command line is still an error.

## 0.9.12 — 2026-11-25

- **Changed: the xBRZ upscaler is now xBRF, Olduvai's own code**
  (`--hd-profile xbrf`, *Options → Video → Upscaler: xBRF*; a saved `xbrz`
  or `xbr` reads as `xbrf`).  Written in a clean room, it draws the same
  pictures as xBRZ to the byte.  Zenju's xBRZ, which is GPL-3.0 only, is no
  longer compiled in, so the binaries are GPL-3.0-or-later like the source.
  It is also faster on the 32-bit handhelds: on the Powkiddy A12 a 320x200
  page at x3 takes 41 ms instead of 58.
- **Fixed: the licence notices of two upscalers ship with every package.**
  OmniScale comes from SameBoy's shader and MMPX from its authors'
  reference code, both MIT-licensed; their notices are now in
  `THIRD-PARTY-NOTICES.md` and in every package's `licenses/` folder.
- **Added: commercial licensing.**  Olduvai stays GPL for everyone; for use
  under other terms, for example in a closed-source product, the README says
  how to ask the author for a commercial licence.
- **PortMaster: the port is listed as "Prehistorik (Olduvai)"**, so a
  search for the game finds it, and its README says where to report a
  problem: the bug report Select + left saves, the GitHub issues page, or
  the Olduvai thread on the PortMaster Discord.

## 0.9.11 — 2026-10-21

- **Fixed: the 32-bit handheld build runs on Cortex-A8 and A9 chips.**
  0.9.10's armhf binary assumed a hardware divide those chips lack and
  stopped at start on them; it now runs on every ARMv7 handheld with NEON,
  and is still faster than 0.9.10's on the A12.
- **Changed: the Linux AppImage is `olduvai-<version>-x86_64.AppImage`**,
  without `linux` in the name, as AppImages are usually named.
- **Added: the AppImage updates itself.**  It carries update information and
  each release publishes a `.zsync` beside it, so
  [AppImageUpdate](https://github.com/AppImageCommunity/AppImageUpdate)
  fetches only what changed.
- **Added: AppStream metadata in the AppImage** (author, homepage, licence),
  so software centres and AppImage catalogs say who makes Olduvai.
- **Faster handheld builds:** the ARM binaries clear and copy memory with
  the system library's fast routines; they had been using a simple
  byte-at-a-time version from the build toolchain.  Their build no longer
  downloads anything either: a vendored header library was being fetched
  from the internet when cross-compiling.
- **Changed: one handheld profile pair fits every panel.**  `hd-handheld`
  now picks its scale (x2 to x4) and aspect (4:3 fill on a panel narrower
  than 16:10, widescreen otherwise) from the panel it runs on, so the
  `-43`, `-x2` and `-x4` profiles are gone: pass `hd-handheld` or
  `dos-handheld`.  A 1024x768 panel is now filled at 4:3 instead of
  letterboxed.  Your own choices in Options still win: if Enhanced stutters,
  *Options → Video → Render scale* now steps 4 → 3 → 2 (x3 was missing from
  the menu).
- **Added, for benchmarking: a timedemo.**  `OLDUVAI_UNTHROTTLED=1` with
  `--replay` plays a recorded run as fast as the machine can, the same run,
  and `OLDUVAI_FRAME_STATS=1` reports the ticks per second it reached.
- **Removed: `--viewer`**, the old asset browser.  It had not been used for
  a long time; the game itself is unchanged.
- **Added: render scale x5 and x6 for big screens** (*Options → Video →
  Render scale*, desktop only, with the xBRZ or OmniScale upscaler).  On a
  4K screen the picture is drawn at up to 1920x1200 before the final
  stretch, so curves come out a little crisper.
- **Changed: handheld music picks Roland, then Sound Blaster.**  With no
  Roland ROMs, a handheld now plays the Sound Blaster's FM music even when a
  SoundFont is in the port: General MIDI costs a small chip too much.  Pick
  it under *Options → Audio → Sound card*, or set `"music_auto_gm": true`.
- **Lighter Enhanced HUD, most on the handhelds:** the HUD text is drawn
  again only when it changes in every display mode and in the boss fights,
  and only its own rows are copied to the screen.  On the A12 a boss fight's
  frame costs a quarter of what it did.
- **Smoother screen changes in Enhanced**, most on the handhelds: most of
  the picture work a screen change did now happens earlier, while the game
  has time to spare, or a little at a time during the scroll or fade (one
  piece of it was being done twice, another not needed at all).
- **Added: a sharp output filter** (*Options → Video → Filter*, or
  `--output-filter sharp`).  In a window that is not a whole multiple of the
  picture, Enhanced pixels came out in two widths; Sharp keeps them one size
  and softens only their edges.  Nearest stays the default.
- **Added: a quicksave says so on screen.**  "Saved" shows under the HUD for
  a moment, or "Save failed" when the file could not be written (a read-only
  folder, a full card); the sound alone said neither.
- **Fixed: closing the window on the loading card or a boss tally quits**,
  as it already did on the level tally.
- **Fixed (Classic): skipping the ending cuts to black while the music
  fades**, as the original does; the last frame used to stay on screen.
- **Fixed: with a PlayStation-style pad, the Gamepad controls screen's text
  overlapped.**  Its buttons now read "Cross", "Circle", "Square" and
  "Triangle"; Xbox and Nintendo pads keep the position ("A - bottom"), since
  their letters sit in different places.
- **Changed: the PortMaster package follows PortMaster's conventions**: a
  shorter launcher that leaves to PortMaster what it already does, a 640x480
  screenshot, and every licence in one `licenses/` folder (the KNULLI bundles
  too).  On the Powkiddy A12, PortMaster's own `gptokeyb` is built for the
  wrong architecture; the launcher no longer works around it, so its
  Start+Select quit waits for a PortMaster fix there (the game still plays,
  and the pause menu still quits).
- **Under the hood:** the saved settings are one struct shared by the
  settings resolver and the game, and the key and pad binding tables name the
  setting each binding fills, so a new setting or binding is written once.

## 0.9.10 — 2026-10-06

**PortMaster, a sharper upscaler, and animations that stop the clock.**
Olduvai now installs on the handhelds PortMaster supports, the Enhanced
upscaler got a much better scaler and an honest menu, and the Enhanced-only
animations no longer let the game run underneath them.

- **Added: a PortMaster package** (`olduvai-<version>-portmaster.zip`, 64-bit
  and 32-bit ARM).  Drop it into PortMaster's `autoinstall` folder; the game
  files go in `ports/olduvai/game/`.  It starts Enhanced HD at the largest scale that fits the
  panel (x2 from 400 lines, x3 from 600, x4 from 800), filling a 4:3 panel
  at 4:3, and Classic on panels shorter than 400 lines, and keeps your settings, saves and bug reports inside the port
  folder so an update leaves them alone.  Played on the TrimUI Smart Pro and
  the Powkiddy A12 (KNULLI) and on a 640x480 R36S clone (ArkOS).  Steps:
  [docs/HANDHELD.md](https://github.com/ksokolowski/olduvai/blob/main/docs/HANDHELD.md).
- **Added: the xBRZ upscaler** (`--hd-profile xbrz`, *Options → Video →
  Upscaler*), native at x2, x3 and x4 and aware of transparency, so sprite
  outlines round off like the rest.  It replaces the old simple `xbr` blender
  (a saved `xbr` now reads as `xbrz`) and uses every core: a full 320x200
  frame takes about 10 to 13 ms on the Powkiddy A12 and about 6 ms on the
  TrimUI, against 45 to 50 ms and 16 to 19 ms on one core.  **It is now the
  scaler of the handheld Enhanced profiles** (x3 on 720p and 600p panels, x2
  on 640x480).  Measured on the R36S, the A12 and the TrimUI it costs the
  steady frame what Scale2x/3x does and about 1% of the effective rate; the
  price is a longer burst when a new screen's graphics are built.
- **Changed: the Powkiddy A12 now starts in Enhanced HD** (xBRZ x3), in the
  KNULLI package and through PortMaster alike.  It was Classic while Enhanced
  there ran well under the original's pace; with the cheaper present and the
  xBRZ scaler it is very playable, a little slower than the original.  Classic
  is one menu choice away.
- **Changed: honest upscaler names.**  *HD profile* is now *Upscaler*, with
  plain names (Off, Nearest, Scale2x/3x, Eagle, xBRZ, MMPX, OmniScale), and a
  *Runs* row under *Render scale* says what is really running: at x3, Eagle
  and MMPX use Scale3x because they have no 3x form, and at x4 the 2x scalers
  run twice.  `--help` and [docs/SETTINGS.md](https://github.com/ksokolowski/olduvai/blob/main/docs/SETTINGS.md) say the same.
- **Added: controls round 2.**  Two buttons per action (a primary and an
  alternate), a capture row for each under *Options → Controls*, L2 and R2,
  and Select-held shortcuts: quicksave, quickload, cheats and the bug report.
  On a Nintendo-style layout B also backs out of menus.  A **Quit** key (F10,
  rebindable under *Options → Controls → Keyboard*) asks "Exit game?" and
  opens on No, so no single key press ends a run.
- **Added: 640x480 handheld profiles** (`dos-handheld-43`, `hd-handheld-43`):
  Enhanced HD fills the 4:3 panel at x2 with no black bars.
- **Added: handheld profiles by panel height** (`dos-handheld-x2`,
  `hd-handheld-x2`, `dos-handheld-x4`, `hd-handheld-x4`): PortMaster starts a
  wide panel of 400 lines and up at x2 and of 800 lines and up at x4, both with
  xBRZ; a 1280x800 panel is exactly 4x.  Neither is tried yet on a device of
  its class; a 1280x720 handheld measured at x4 costs the scaler under 2 ms a
  tick more than at x3.
- **Fixed (Enhanced): the teleport clouds, the cave emerge and the level-start
  arrival stop game time.**  They used to freeze only the caveman, so the
  timer, the monsters and any held key kept going: pressing DOWN just after
  the first teleport of level 1 dropped you into the next cave before the
  arrival had finished.  Now nothing moves until the animation is done, and
  the timer holds.  Classic is unchanged.
- **Improved (Enhanced): less work per frame.**  The steady frame uploads only
  what changed, including the boss victories, the pan strip, the L3 trunk
  descent and the ending rise; on the Powkiddy A12 the present work fell from
  23 to 12 ms, and the boss fights run at the game's full speed there.
- **Fixed: the quit signal ends the program from a level.**  A handheld's
  PortMaster quit hotkey (Start + Select) and a window's close button used
  to abort the level to the "THE END" screen first and only left on a second
  press; now one press leaves, in the levels and the boss fights alike.  ESC
  still opens the pause menu.
- **Fixed:** the L3 and L7 warps play their descent and the L7 fake cave is
  staged; a first visit's monsters show through the pan with the cave
  dwellers hidden; in Enhanced, skipping the ending fades out over 3 seconds.
- **Changed: FluidSynth is compiled in**, like the MT-32 emulation, so
  General MIDI needs only a SoundFont and no separate library.
- **Changed: the video start-up falls back driver by driver** and says which
  one it ended on, so a handheld with an unusual display stack still starts.
- **Licence note:** the xBRZ scaler is GPL-3.0 only, so the binaries are
  conveyed under GPL-3.0; the project's own files stay GPL-3.0-or-later.  See
  [THIRD-PARTY-NOTICES.md](https://github.com/ksokolowski/olduvai/blob/main/THIRD-PARTY-NOTICES.md).
- **Under the hood:** CI runs on Node 24 actions and a single MSVC toolset;
  one scaler table now states what every profile runs, and the menu, the
  docs and the tests are held to it.

## 0.9.9 — 2026-09-27

**Controls, and an engine to match.** The handhelds now play with the
buttons printed on them, a display change in the pause menu no longer throws
you out of the level, and the code underneath was untangled from end to end
without moving a single frame of the game.

- **Added: *Options → Controls*.** One *Button layout* row (Xbox or
  Nintendo) and a row per action (jump, attack, back, pause) to move one
  button at a time; picking a taken button swaps the two.  The handhelds
  start in the Nintendo layout, so **A** jumps and **B** attacks as printed.
  Each row names the button the way your pad prints it and where it sits
  (*A - right*): Nintendo letters on a Nintendo-style pad or a handheld,
  PlayStation symbols on a PlayStation pad, Xbox letters otherwise.
- **Fixed:** on a Nintendo Switch Pro controller, SDL reported the face
  buttons by their labels, so every layout was rotated; buttons are now
  read by position on every pad.
- **Changed: display and audio changes in the pause menu keep you in the
  level.**  A new render scale, Style, HD profile, music device or effects
  backend used to reload the level behind a loading card (3 s) and restart
  the music; the display is now rebuilt in place (about 40 ms), in the
  levels and the boss fights alike.
- **Improved (Enhanced, handhelds): sprites draw faster.**  A sprite that
  is already upscaled no longer gets decoded and hashed again on every
  frame: 41-55% less sprite drawing time on the handhelds.  The handheld
  builds are also compiled for their exact CPUs, which speeds up the
  TrimUI's upscaling by 12%.
- **Fixed:** the AdLib card's FM sound effects were silent (0.9.8).
- **Fixed:** with a smooth-motion sub-frame cap set (`smooth_subframes`),
  the boss fights ran faster than the game's 18.2 Hz.
- **Fixed:** leaving Widescreen live in the pause menu fell back to the
  aspect the level started with (Keep → Widescreen → 4:3 showed Keep).
- **Fixed:** in Classic, switching Stretch → Keep live scaled the picture by
  a fraction (uneven pixel columns) instead of whole pixels.
- **Fixed (Enhanced):** the paused widescreen frame's HUD bars were blurred
  by the upscaler; the secret-room exit moved every rising bubble on its
  first frame.
- **Fixed:** a long line in a confirm dialog ran past its edge.
- **Fixed:** the music after the final cave stopped dead instead of fading
  out.
- **Under the hood:** the code is held by a complexity ratchet, whole-tree
  static analysis with a wide check set, and a per-layer coverage read; the
  L3 trunk descent and the enhanced secret slide gained their first tests.
- **Docs:** a shorter README, and [docs/SETTINGS.md](docs/SETTINGS.md) for
  everything `play.json` can hold.

## 0.9.8 — 2026-09-22

**Release candidate.** Olduvai leaves beta: it is feature-complete, with
no known bugs. The road to 1.0.0 is confirmation, not features — anything
that plays differently from the 1991 original is a bug worth reporting.

- **Changed: one Quit, and it asks first.** The pause menus had *Quit to
  Title* and *Quit to Desktop* side by side; there is now one **Quit** entry
  (*Quit to Title* / *Exit Game*), and every quit asks "Are you sure?" with
  **No** selected, so a double press never quits by accident. Closing the
  window still exits at once.
- **Added: About** on the title menu — the version and exact build, the
  system it runs on, the optional parts built in, the licence and the
  project's GitHub address.
- **Added: Sound card** under *Options → Audio* (and `--sound-card`): Sound
  Blaster, AdLib, Roland MT-32, General MIDI, MIDI out or Off — the sound
  setup named after the card a 1991 player would recognise, in place of two
  rows about music devices and effect backends (still there, under
  *Audio → Advanced*). Only the cards your machine can play are listed.
- **Fixed: HD text now stays inside the picture at every aspect.** With
  *Aspect 4:3* — or *Keep* in a window that is not 16:10 — the HUD text and
  the menus were drawn across the whole window while the picture sat
  pillarboxed inside it: menu values landed outside the slab, and "Energy"
  was drawn over the food gauge. Only widescreen had been told where the
  picture is.
- **Changed: `--aspect widescreen` now opens a widescreen window.** Given
  without `--window`, it used to open the usual 16:10 window, in which
  widescreen has no margins to show, and said nothing. The default window
  now takes the desktop's own shape (up to 21:9); on a display that is 16:10
  or narrower — where there is genuinely nothing to widen into — the engine
  says so instead of appearing to do nothing.
- **Fixed:** a saved MT-32 or General MIDI choice whose ROMs or SoundFont had
  gone left the game without music; it now falls back to the AdLib music.
- **Fixed:** in a confirm dialog with a note under the changes (the title
  menu's), the note was drawn across the buttons.
- **Fixed:** the confirm dialogs' buttons read "? Apply ?  ? Discard ?" in
  Classic mode (the game's font has no square brackets); they now read
  *Apply* / *Discard*.
- **Added (Enhanced): the balloons float away when a ride ends**, rising
  off-screen the way they already did when you lose a life in flight,
  instead of vanishing with the landing.
- **Added: the bug-report form (F5) now works in the boss fights too**, and
  its report carries the display setup and the state of the fight.
- **Improved (Enhanced): text and the animated banners are much cheaper to
  draw**, which is felt most on the handhelds — GET READY / NOT ENOUGH FOOD
  no longer slow the game down, and the score tally no longer jitters while
  it counts.
- **Fixed: a crash when switching Style from Enhanced to Classic** in the
  pause menu (seen on the TrimUI on level 3), which then misleadingly
  reported the game files as unreadable.
- **Fixed:** one frame of the finished level flashed between the score tally
  and the next level's loading screen.
- **Fixed (Enhanced):** the NOT ENOUGH FOOD banner stayed on top of the pause
  menu, and rode along with the screen slide when leaving or entering the
  food-gate screen.
- **Fixed (macOS):** if the system refused a MIDI connection, the game
  closed instead of carrying on without MIDI out.
- **Fixed: damaged game files are rejected cleanly.** A corrupt packed game
  executable (the GOG / CD releases' `PREH.SQZ`) could crash the engine, and
  a corrupt compressed archive entry could stall it for seconds; both are now
  refused with an error. Genuine files are unaffected. A quick-save with an
  impossible score is likewise refused instead of being read wrongly.
- **Fixed (Windows):** input recordings and traces written on Windows now
  match, byte for byte, the ones written on the other systems.
- **Fixed (Enhanced):** pausing a boss fight could nudge the player by a
  fraction of a pixel — up to four HD pixels on screen — because the paused
  frame was redrawn at a whole-pixel position the smooth motion had not
  reached.
- **Fixed (Linux):** the AppImage now reports the exact build it is —
  `olduvai --version` and the About screen said `(unknown)` in every Linux
  release so far, because the release build had no git history to read.
- **Added: screenshots in the README** — the classic DOS mode and the
  enhanced widescreen mode, on level 1. They are frames of this engine's
  own output from a legitimately owned copy, and a small curated set lives
  in `assets/screenshots/` with its rules and a removal-on-request promise
  (see its README and `LEGAL.md`).

## 0.9.7 — 2026-09-16

Olduvai leaves the desk: the first handheld builds, and the enhanced mode
made fast enough to matter there.

- **Added: handheld builds for KNULLI** — the TrimUI Smart Pro (64-bit ARM)
  and the Powkiddy A12 (32-bit ARM), the two devices the game has been played
  through on. On the TrimUI the full Enhanced HD mode — smooth motion,
  widescreen, HD graphics — runs close to full speed; the A12 starts in
  Classic, which runs there at full speed. Install steps, controls and music:
  [docs/HANDHELD.md](docs/HANDHELD.md). PortMaster support, for many more
  handhelds, is the next goal.
- **Added: device profiles.** `dos-handheld` / `hd-handheld` beside `dos` /
  `hd`, and `--default-profile` for launchers: a device's defaults sit BELOW
  your own settings, so Classic/Enhanced chosen in the menu sticks across
  launches. The Style menu picks the right member for the device.
- **Added: `smooth_subframes` and `smooth_vsync` settings keys** for
  smooth-motion pacing (the `OLDUVAI_*` env vars stay as debug overrides).
- **Added: a build ID.** `--version` — and the first line of every log and bug
  report — names the exact build: `olduvai 0.9.7 (<commit>, <time>)`, with
  `-dirty` for a build from uncommitted changes.
- **Added: missing game files are explained ON SCREEN** where no dialog can be
  shown (handhelds): which files, and the exact folder searched. Before, the
  game returned to the menu with the reason only in a log.
- **Faster HD, everywhere:** the upscalers are threaded (omniscale's worst
  frame 73.5 ms → 23.1 ms), the sprite cache warms up behind the loading
  screen on all cores, and the HUD overlay is no longer rebuilt when nothing
  in it changed. Render scale 3 is now selectable.
- Changed: smooth-motion transitions follow the wall clock, so a slow device
  plays a fade or pan in its real duration instead of stretching it.
- Changed: the Linux AppImage now needs GCC 12's C++ runtime (libstdc++
  with `GLIBCXX_3.4.30`) — the threaded upscaler requires it. Ubuntu 22.04 /
  Mint 21 and every newer distro already have it, as does every distro that
  meets the existing glibc 2.35 requirement.
- Fixed: after switching Classic ↔ Enhanced (or loading a save) inside a cave
  or secret room, the widescreen margins beside the first and last screens of
  a level showed stray scenery — floating boulders at the end of level 1.
- Fixed: on KMSDRM displays, `smooth_vsync = off` made every page flip fail;
  it now keeps vsync there, and says so in the log.
- Fixed: the Video → Aspect row could not select widescreen, and cycling it
  lost the setting; F5 bug-report screenshots were cropped in pillarboxed
  modes.
- Fixed: a bare terminal run printed "Engine not yet implemented" instead of
  the help text.

## 0.9.6 — 2026-09-05

- Fixed: the L4 boss arena now spawns the fighter where the original does
  (found by the new cross-engine fight scenarios; `boss_l4_victory`'s golden
  was re-baselined with the reason in its header).
- Fixed: `--render-audio` with `--music-device opl` rendered silence — the
  offline path never handed the OPL player a track. It now renders real FM.
- Added: L4 and L6 boss-fight replay gates, both verified frame-identical
  against the reference engine, plus a smooth-motion L6 slam gate.
- Added: `--render-sfx <id|all>` renders AdLib sound effects offline (digest
  or WAV) — the SFX counterpart of `--render-audio`.
- Added: `--aspect 4:3` and `--aspect stretch` render coverage; the win
  ending's climb animation is now photographable (`OLDUVAI_ENDING_SHOT_FRAME`)
  and gated at two points.
- Changed: CLI parsing reorganized internally; no flag or message changed.
- Changed: in-session display switches re-derive the present path reliably in
  both directions (classic↔enhanced), verified by an extended reinit gate.

## 0.9.5 — 2026-07-29

Audio reaches every platform for the first time, and the things that were
supposed to prove it started actually proving it.

- **There are two presentation styles now, not three.** "Enhanced 4:3" is
  gone from the Style menu; there is Classic DOS and Enhanced HD, and the
  aspect is chosen in Video where the other display settings live. It was
  never really a third style — it was Enhanced HD with one display setting
  changed. `--profile hd-43` still works and does what it always did.

  Picking Enhanced no longer overrides an aspect you chose deliberately: if
  you had 4:3 or Stretch set, it stays. Coming from Classic it still gives you
  widescreen.

- **Fixed: switching from Enhanced to Classic mid-game kept the smooth
  motion**, and with it suppressed the classic VGA scanout that Classic mode
  is supposed to use. Starting the game in Enhanced and switching to Classic
  from the Options menu left it in a half-and-half state; starting in Classic
  was always correct. Both are right now.

- **The menus are built into the game rather than read from a file.** The
  engine no longer looks for `data/menus.json` at startup, and the packages no
  longer ship it — the menu layout is compiled in when the game is built. If a
  menu definition is ever wrong, the build now fails instead of the game
  starting up without menus. (The file is still how menus are authored, and is
  where translations would go; it is simply read when the game is built rather
  than when you run it.)

- **Fixed: the main menu was missing on a bare install.** If the game ran
  without its `data` folder beside it, the title screen had no main menu at
  all and the game would not get past the intro — while the in-game pause menu
  and the boss pause menu both worked fine, because only the main menu had
  been left without its built-in fallback copy.

- **Fixed: six command-line options were silently ignored when you had a
  saved setting.** `--music-device`, `--sfx-backend`, `--display-mode`,
  `--transitions`, `--hd-font` and `--banner-fx` lost to `play.json` whenever
  the value you typed happened to be the default one — so there was no way to
  say, for example, "ignore my saved AdLib setting and pick the best audio
  device" (`--music-device auto`), because that request looked identical to
  not asking at all. The command line now wins whenever you actually type the
  option, and your saved settings still apply when you do not.

- **Fixed: a corrupt or truncated game file crashed instead of explaining
  itself.** If one of your game files was damaged — a partial copy, a bad
  download — the engine aborted with `libc++abi: terminating due to uncaught
  exception` and nothing else. It now exits cleanly and tells you which file
  and what is wrong with it, for example *"archive truncated: data for entry
  BONUS.VOC"*, and suggests re-copying it from your original media.

- **Enhanced mode is now all-or-nothing.** The seven per-effect toggles
  (smooth motion, HD text, HUD overlay, cinematic cue, fluid bubbles, secret
  slide, descent pan) are gone from the Options menu, and `--enhance <list>`
  no longer picks a subset — any name you list simply turns enhanced mode on.
  If you had some effects off, they come back on; nothing else changes, and
  classic DOS mode is untouched.

  The reason is the entry above. Seven switches is 128 combinations, and only
  two were ever tested: everything off and everything on. The other 126
  shipped with no coverage at all, and at least one of them visibly broke the
  pause menu. Offering a choice we could not check was worse than not
  offering it. If you want HD without the smooth sub-frame motion,
  `--transitions classic` still does exactly that.

- **Fixed: the Level 6 victory drop was not smoothed in enhanced mode.** After
  the giant is beaten, the caveman slides down to the floor — and that slide
  stepped in visible jerks while everything else in enhanced mode moved
  smoothly. The interpolation was in fact running; it just could not be seen,
  because it moved the sprite in whole original-resolution pixels. At the
  enhanced render scale that is sixteen screen pixels per step, so the three
  in-between frames it drew could only land on three of them. It now positions
  the falling sprite the same way the boss fight positions the player, which
  has always been smooth, so the drop finally looks like the rest of the game.

- **Fixed: the Dark Woods trunk-descent cinematic ran slowly in enhanced mode.**
  The level-end sequence where the platform grinds down the giant trunk played
  noticeably slower than it should, then snapped back to normal speed the
  moment it finished. In enhanced mode the two descent phases were drawing
  every frame **three times over** — the same image, pixel for pixel, each one
  re-running the full HD upscale of the whole widescreen picture. Three times
  the most expensive work in the renderer, for something already on screen.
  On a fast machine that was merely wasteful; on a real display each redundant
  redraw missed the screen refresh it was aiming at, and the delay tripled.

  Nothing about how the cinematic looks has changed — the frames it shows are
  the same frames, in the same order, for the same total time. It simply stops
  drawing each of them twice more. The camera pan in the middle genuinely does
  move between sub-frames, and it still renders every one of them.

- **Fixed: in widescreen, the ending was stretched — and stayed stretched.**
  Finishing the game in widescreen showed the win ending horizontally
  distorted, and the distortion did not stop there: it carried on through the
  logo intro that follows, all the way back to the main menu. The ending and
  the game-over screen are drawn at the original picture width, but the game
  had left the display on the wider widescreen canvas, so that narrow picture
  was pulled across the full width instead of being placed inside it. Nothing
  reset the canvas until the main menu did, which is why it outlasted the
  ending itself. The boss fights already restored the picture shape before
  their own end sequences; now the rest of the game does too.

- **Fixed: the Level 4 triceratops lost its rider for one frame.** After
  beating the Level 4 boss, the caveman rides the triceratops off — and on the
  very last frame before the screen faded out, he vanished while the dinosaur
  carried on alone. That frame is also the image the fade works from, so the
  fade began from a picture with nobody on the mount. The rider is now held on
  through the final frame, so the ride reads continuously into the fade.

- **Fixed: things near the screen edges disappeared during cave transitions in
  widescreen.** Entering or leaving a cave with widescreen enabled made
  scenery close to the left and right edges — the spikes on Level 1's second
  screen are the clearest example — flicker away or come out clipped for the
  length of the fade, then return correctly once it finished. In widescreen
  the game rebuilds the strips either side of the main picture from the level
  layout, and during a transition that rebuild painted over the objects
  already drawn there. Those strips now keep their contents for the whole
  transition.

- **Fixed: the pause menu could come out shredded in widescreen.** With
  widescreen on and enhanced HD text off — reachable by unticking "HD text" in
  the Options menu, or with `--enhance smooth-motion` — the pause menu's text
  was drawn diagonally across the screen instead of inside its panel. The menu
  is drawn into a wider-than-normal buffer in widescreen, and the bitmap text
  routine still assumed the standard 320-pixel width, so every line of pixels
  landed in the wrong place and anything past the old width was cut off. The
  boss pause menu had the same fault. Nothing was wrong with your settings —
  the combination simply had no test covering it, because every existing
  screenshot test runs with HD text on, which uses a different text path.
- **MT-32 and General MIDI now work on macOS and Windows.** Both synths were
  loaded at runtime and only ever shipped in the Linux AppImage, so macOS and
  Windows users silently fell back to AdLib — music still played, so nothing
  looked wrong. MT-32 emulation is now built into the binary on every
  platform, and General MIDI ships beside it. The Linux build carries the same
  self-contained FluidSynth as the others instead of the distribution's, which
  also makes the AppImage smaller (49 bundled libraries down to 39).
- **General MIDI now finds your SoundFont on macOS and Windows.** The search
  only ever looked in Linux locations, so installing a SoundFont the
  documented way (`brew install scummvm`) left GM silent with no explanation.
- **MT-32 now finds your ROMs on Windows.** The search looked in `$HOME`,
  which Windows does not normally set, so the only place that worked was a
  `mt32-roms` folder next to `olduvai.exe` — fine for the portable zip, but
  there was nowhere to put ROMs that survived unzipping a new version over the
  old one. It now looks in `%LOCALAPPDATA%\olduvai\mt32-roms` first, the same
  place it already looked for SoundFonts. The folder beside the executable
  still works, and nothing changes on macOS or Linux.
- **MT-32 now works on Linux with mixed-case ROM filenames.** The lookup
  required every ROM in a set to share one letter case; combining a legacy
  dump with a MAME-versioned one — the common case — matched nothing, and
  MT-32 was simply unavailable. macOS and Windows were unaffected only
  because their filesystems ignore case.
- **You can now choose the MT-32 model**, and the game says which it loaded:
  `--mt32-model auto|cm32l|mt32`. With both ROM sets present it used to pick
  CM-32L silently, so two machines could sound different with nothing to
  explain why.
- **When a music backend cannot start, the game now says why** — whether the
  synth is missing or only the SoundFont/ROMs are, and where it looked. The
  old message listed every possibility at once, which made a broken install
  indistinguishable from an unconfigured one.
- **Switching Enhanced ↔ Classic while fullscreen is now instant.** It used to
  drop out of fullscreen to a black window for several seconds on every
  switch.
- **The macOS app is simpler and starts reliably on current macOS.** It no
  longer carries a separate SDL2 library, and the packaging step that produced
  an app which would hang on macOS 26 is gone.
- **The HD upscale cache no longer fills your disk.** Enhanced mode wrote
  every upscaled asset to a cache directory that had no size limit, no
  eviction and no expiry, so it only ever grew: one machine reached **411 MB
  across 2680 files** simply by trying the different HD profiles, of which the
  actual prepared game data was 4 KB.

  It is gone, and the reason is that it was never earning its place. The cache
  existed to avoid repeating the upscale on every launch — worth doing when
  that work is slow, as it was in the Python reference implementation this
  behaviour was proven against first. It is not slow here. Starting with a
  completely empty cache, using the most expensive upscaler at widescreen, the
  worst single frame took **25 ms against a 55 ms budget** and no frame was
  ever late; upscaling as you go simply does not cost you anything you can
  see. The engine already keeps each upscaled asset in memory for the rest of
  the session, so the disk copy was only ever saving work between runs — work
  that turns out to be free.

  Removed with it: `--prepare`, `--verify-cache`, `--purge-cache` and
  `--decode-sfx`, which existed only to manage or fill that directory. If you
  have a cache directory from an earlier version, this release deletes it for
  you on first start — for some people that is several hundred megabytes.
- The Linux AppImage keeps a **stated compatibility floor** (glibc 2.35 —
  Ubuntu 22.04, Mint 21, Debian 12 and newer), now enforced by the build
  rather than inherited from whichever machine happened to build it.

## 0.9.4 — 2026-07-26

- **Pause overlay in Enhanced widescreen** now shows the game properly
  behind it. The menu used to black out the widescreen side margins and
  drop the HUD entirely; on boss arenas the frozen fight also fell back to
  unfiltered classic pixels while the menu above it stayed sharp. The
  paused frame now keeps its margin scenery, its HUD, and its HD
  filtering, and the boss HUD is drawn across the wide band as it is
  during play.
- Pausing mid-swing no longer eats the club. The frozen frame was still
  advancing the swing counter once per rendered frame, so holding the
  menu open — or opening the F5 report form — made the club vanish.
- **Dark Woods (L5) end screen** had black widescreen bars instead of
  forest and floor. It is the one surface screen with no neighbour on
  either side, and it fell out of the widescreen path entirely.
- Leaving a **cave** briefly painted widescreen scenery onto the cave
  screen itself for the length of the fade. Affected every regular cave,
  L1 through L7.
- Changing the **HD profile** from Options now applies everywhere at once.
  The pause overlay, loading and tally screens kept upscaling with the
  previous profile until the next level.
- `--god` now applies to boss fights (99 lives), and toggling god from the
  pause Cheats menu survives a level change instead of silently reverting
  at the next level.
- **The HD cache on disk is roughly 40x smaller.** The upscaled bake stored
  16-colour artwork as uncompressed 32-bit pixels; it is now compressed
  (~2% of the former size — a 400 MB cache becomes ~10 MB). Existing
  caches stay readable and shrink as entries are rewritten; no re-prepare
  is needed.
- Problems reading gameplay tables from the game executable are now
  reported instead of being swallowed, so a corrupt file says so rather
  than surfacing later as a confusing loader error.
- Internal: the Dark Woods trunk-descent sequence moved into its own unit
  and shared helpers replaced several copied ones — behaviour-preserving
  and verified frame-for-frame. New regression gates cover the boss arena,
  the HD/widescreen pause frames, the cave transitions and the trunk
  descent; the tree also gained a clang-tidy configuration.

## 0.9.3 — 2026-07-23

- Terminal launches now print a one-line style hint when no Classic /
  Enhanced choice has been made yet (`pick a style with --profile dos|hd`).
  The one-time question is GUI-only, so a plain `olduvai --play` from a
  shell used to start classic DOS with no sign that a choice existed.
- Internal: substantial engine cleanup with **no change to how the game
  plays.** The largest source files were untangled into focused units —
  sprite blitting, boss-arena rendering, static-background compose, the
  score subsystem, the collision resolver's phases, and the CLI argument
  parser — each moved behaviour-preserving and verified frame-for-frame
  against the reference. The code is cleaner; play is byte-identical to
  0.9.2.
- Windows: the executable now carries version metadata (Explorer →
  Properties → Details: product name, version, description, copyright) —
  embedded from the CMake project version on both the MinGW and MSVC
  builds.
- Added a code-signing policy ([SIGNING.md](SIGNING.md)). Windows binaries
  remain unsigned for now (SignPath Foundation application pending) —
  verify downloads against each release's `SHA256SUMS.txt`.

## 0.9.2 — 2026-07-19

- The Windows zip and the Linux AppImage now ship `data/menus.json`
  beside the binary (user-customisable menu model; the compiled-in copy
  remains the fallback) — silences the startup "no data/menus.json on
  disk" notice.
- Config saves are no longer silent on failure: any problem writing
  play.json reports the exact path and reason to the console, and the
  one-time style choice prints where it was saved.
- Windows: settings now actually persist — play.json lives in
  `%APPDATA%\olduvai` (plain Windows launches set no HOME, so the config
  path degraded to a launch-dir-relative `.config` that never
  round-tripped; first Windows field test).
- GOG auto-discovered installs now get the one-time Classic DOS /
  Enhanced HD question too — it previously existed only inside the
  missing-files dialog, so a found GOG copy silently started classic.
- Host-MIDI / GM music (the Windows Microsoft GS default) no longer
  plays 15-25% slow: the MIDI pump discarded sub-millisecond remainders
  every iteration, compounding at fine timer resolutions.  OPL music was
  unaffected (audio-sample-clocked).
- First-run dialog fix: choosing "Enhanced HD" now applies to the session
  that answered the dialog — previously the choice was only saved for the
  NEXT launch, so the first session ran classic DOS (AppImage report).
- In-game Style → Enhanced now takes effect on Apply: the settings
  classifier evaluates the preset's keys as a set (no single key crosses
  the classic↔HD boundary alone, so the whole preset used to classify as
  "persist-only" and visibly did nothing), and the pause-menu reinit now
  carries the enhanced master flag through the rebuild.
- Settings that do only apply on the next launch now say so in the
  confirm dialog ("Saved - takes effect on next launch") instead of
  applying silently.
- CLI fix: an explicit `--aspect keep` no longer loses to a saved
  widescreen config.
- Docs: AppImage flag passthrough clarified (flags work from a terminal;
  a double-click launch passes none by desktop design).
- Style preset / Cave Painting toggles now respect Apply & Discard: the
  `enhance.*` flags used to be written to play.json the moment the Style
  row changed (before the confirm dialog), so Discard kept them — a
  discarded "Enhanced HD" click still booted fully enhanced on the next
  launch. They now stage with the rest of the settings session at all
  three Options sites (pause, title, boss pause): nothing is saved until
  Apply, Discard reverts cleanly, and a preset click that matches the
  current style stages nothing at all.
- Applying `enhance.*` changes also updates the running session (the
  flags used to only be saved for the next launch); features latched at
  level entry catch up on the next reload.
- The granular save no longer overwrites the enhanced master flag when
  both change in one Apply (the "enhanced=false" companion write is
  suppressed while the master rides the same session).
- Title menu: vector text/HUD glyphs now switch immediately when a Style
  Apply rebuilds the window (previously classic bitmap glyphs lingered
  until Start Game).

## 0.9.1 — 2026-07-19

- F5 bug reports now land in `~/olduvai/bug_reports` by default instead of
  whatever directory the game was launched from; override with the
  `bug_report_dir` key in play.json or the `OLDUVAI_BUG_DIR` environment
  variable. The mid-descent WS-SHOT capture follows the same root.
- Gameplay data tables (cave widths, secret-food scores, AdLib SFX voice
  patches) are now read from the user's own executable at startup instead
  of being compiled into the engine — content-policy hardening; behaviour
  is bit-identical (golden-trace verified).
- Build system moved to CMake presets: one tree per flavour under `build/`
  (`release`, `asan`, `fuzz`; packaging uses `build/universal` and
  `build/appimage`). Test binaries land in `build/<preset>/tests/`, dev
  tools in `build/<preset>/tools/`. Source layout: app code lives in
  `src/app/`, platform packaging in `packaging/`, the menu model in
  `assets/data/`.
- Bug reports are a single self-sufficient report.md (Markdown) per capture:
  the machine-readable state.json is gone (its only consumer was the private
  triage tool; it was orphaned in public clones). report.md carries the state
  summary, F5 annotations, embedded screenshots and entity table; score/timer/
  frame added so nothing was lost. Fixed the engine version in reports
  (OLDUVAI_VERSION was only defined on the exe, not the library where the
  report writer lives — every report said 0.0.0).
- F5 bug capture gained an in-engine form: tag + reproducibility (left/right
  choice rows, per-tag description templates) and a multi-line description
  edited in a full-canvas text editor with soft word-wrap (Tab focus ring: text / Save / Cancel;
  Esc cancels; caps at 2000 chars / 60 lines). Leaving the form opens the
  same confirm dialog as Options-Apply — Save writes the report (the
  annotations land in report.md), Discard drops it. Built on a new reusable `text` menu-row type + a pure,
  unit-tested TextEditor model + SDL_StartTextInput plumbing.

- One-click presentation preset: a "Style" row (Classic DOS / Enhanced HD /
  Enhanced 4:3) at the top of Options — title menu, pause and boss pause
  alike — fans the full profile through the normal staging/confirm/apply
  machinery. This also makes the classic↔HD switch actually possible from
  the GUI (the enhanced master flag was previously CLI/config-only), and
  the first-run dialog now asks the question once, right after the game
  folder is picked.

- Windows builds now use MSVC (the shipped toolchain): static `/MT` CRT (no
  VC++ redistributable), SDL2 shipped as `SDL2.dll`. A small dynamic-loader
  shim (`dynlib.hpp`) gives the optional MT-32/FluidSynth backends a
  `LoadLibrary` path on MSVC (MinGW/POSIX keep `dlopen`); the backends also
  gained Windows `.dll` names so they load on Windows at all. Both the gitea
  private Windows runner lane and the GitHub release job build with MSVC.

- The missing-game-files report is always emitted to the console too (the
  GUI dialog is additional, not a replacement) — a debugging/log trail for
  every launch mode. Build instructions moved from the README to a proper
  per-platform docs/BUILDING.md (Linux/macOS/Windows-MSYS2, packaging
  scripts, build options); the README keeps a quick-start pointer.

- First-run GUI experience: double-clicking the app now defaults to playing
  (it previously ran the terminal-only detection report — "nothing
  happened"), and when game files are missing it opens a native dialog:
  locate your game folder (native picker; validated and remembered in
  play.json) or open the GOG store page. Terminal launches keep the text
  report.

- macOS releases are now ONE universal dmg (Apple Silicon + Intel in a fat
  binary; SDL2 built universal from a version-pinned source build). Both
  slices verified: full unit + SDL suites and the 300-frame golden trace
  pass on x86_64 (Rosetta) as well as native arm64.

- Build hygiene: the default build now produces the game binary only; test
  binaries and developer tools moved behind explicit `tests` and `tools`
  targets (`cmake --build build --target tests|tools`).

- Every project source file now carries the 2-line SPDX license header
  (GPL-3.0-or-later + copyright), CI-enforced; LEGAL.md states the project
  copyright explicitly.

- Main menu: the Start Game row now has a level selector — left/right cycles
  Level 1-7, Enter starts the chosen level directly (Level 1 keeps the
  classic title flow). Menu model gains action-rows-with-values nav
  semantics, unit-tested; the default render is pixel-identical (golden
  unchanged).

- README rewritten around the project's mission — preserving Prehistorik and
  keeping it playable for both the players who remember it and new
  generations. New "Getting the game" section (GOG release first-class:
  PREH.SQZ + install auto-discovery; original floppy-era DOS files equally
  welcome). The legal position moved to a dedicated bullet-form LEGAL.md;
  the README keeps a four-bullet summary instead of restating it in six places.

- Gamepad support (SDL2 GameController): hotplug, d-pad + left stick,
  configurable button mapping via `pad_*` settings keys; pads drive
  gameplay, menus, intro and tally skips alike.
- Release pipeline: GitHub Actions builds the Linux AppImage, Windows
  portable zip and macOS dmg on every version tag and
  publishes them as a draft GitHub Release with SHA256SUMS; README gains a
  Downloads section with the unsigned-binary launch notes. Every artifact
  carries third-party license texts (`licenses/` + THIRD-PARTY-NOTICES.md;
  Nuked-OPL3's LGPL-2.1 text now vendored).
- The bone is the official project logo: shown in the README, embedded in
  olduvai.exe as the Windows icon (Explorer/taskbar/title bar), and set as
  the runtime SDL window icon on every window (fixes the blank alt-tab /
  taskbar icon under Linux window managers; also the macOS Dock while
  running).
- Full project logo: the fire-styled "OLDUVAI" wordmark (rendered by the
  engine's own menu-title code — HdText/Freckle Face + the caveman
  fire-and-blood shade — via the new `olduvai_logo` dev tool) with the bone
  beneath, plus transparent bone variants. All graphics consolidated under
  `assets/` with a provenance README (the only images shipped; all original
  creative work, enforced by check_tree); README header now shows the logo.
- The app presents as "Olduvai" (capital O) everywhere: an Info.plist
  section embedded in the bare CLI binary names the macOS app menu / Dock
  (previously the lowercase executable filename), and SDL_HINT_APP_NAME
  covers the Linux WM_CLASS / Wayland app-id and audio stream name.

## 0.9.0 — 2026-07-05 (first beta)

The full game is playable natively end-to-end, frame-validated against
the reference implementation (12-scenario cross-engine corpus +
300-frame golden trace, shared-RNG lockstep).

### Engine / fidelity
- All seven levels, three boss fights, caves, secret rooms, flight
  sequences, score tallies, game over and the win ending.
- Byte-faithful `dos` profile: PIT-exact 18.2065 Hz pacing
  (absolute-deadline scheduler), VGA hold-frame scanout (default on,
  with refused-vsync degradation), fullscreen integer scaling.
- Known original bugs preserved and annotated; the few deliberate
  deviations are individually documented in-repo.

### Enhanced presentation (optional, off in `dos`)
- HD sprite upscaling: OmniScale, xBR, MMPX, Eagle, smooth, retro.
- True widescreen: live level margins (animated spawn-post monsters),
  panorama screen transitions, bezel fills; `hd-43` keeps 4:3.
- Smooth 60 FPS motion interpolation; vector text + enhanced HUD.
- Animation extensions: 3-frame cave descent, cave-emerge reveal,
  teleport cloud sequences (STOP-SIGN + level-start materialization),
  L3 descent dust package, boss victory polish.
- Quality of life (all profiles): tally-roll skip, silent loading
  screen, dream-screen attract hold with direct menu, cursor auto-hide.

### Audio
- OPL/AdLib built in (vendored Nuked-OPL3); MT-32 (libmt32emu) and
  General MIDI (FluidSynth) runtime backends; host MIDI out.
- Data-driven SFX catalog following the selected backend; seamless
  music looping.

### Shell
- Declarative in-game menus (title, pause + live-apply Options,
  save/load v3, cheats, boss pause), shared model with the reference.
- Config file + profiles (`dos` / `hd` / `hd-43`), `--save-config`.
- Sequencer-position CLI: `--level 0` (intro) … `1-7` (levels) … `8`
  (ending).

### Tooling
- F5 in-game bug capture, input record/replay, draw-call log, debug
  overlays, god mode, headless screenshot hooks, golden-trace CI gate.
