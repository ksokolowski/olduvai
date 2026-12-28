# The canonical per-frame order

Both engines execute the same gameplay frame. This is the contract the
cross-engine scenario diff enforces; any change to the order below must
keep the full scenario corpus green. Steps 1–7 live in
`systems/frame_runner.cpp::run_frame`; the post-frame sequence lives in
the shell loop (`presentation/game_app.cpp`).

## Inside `run_frame`

1. **Inputs** applied to the state (replays read key state for
   *tick + 1*, the reference's injection convention, counting the ticks
   that ran: a tick in which Enhanced stops game time takes no input, so
   one recording plays the same game in Classic and Enhanced).
2. **Score popups**: countdown decrement (the y-move is step 7,
   post-render ordering).
3. **Entity update**: monster AI and per-type frame work.
   3b. **Balloon/glider scenery visibility** sync (before collisions).
4. **Fireball** spawn requests → motion/hit. **Falling stone** on
   surface platform levels.
5. **Player–entity collisions** (against the *previous* frame's player
   position: the original runs its object update before player
   physics).
   5b. **L1 ride nudge**: screen 9 drifts the balloon (+3, −3);
   screen 12 catapults the landing (+5, y=80) until x reaches 60, then
   detaches with a hit cooldown.
6. **The player slot** (one branch per frame):
   - invulnerability tick (unconditional, before the branch);
   - **transition-skip frame**: no walk/gravity, but the attack latch
     is still serviced (a press here starts the swing);
   - **cave-entrance descent** (three frames, then the teleport);
   - otherwise **flight physics** (a no-op unless riding on the flight
     screens) then **the player update**.
7. **Score popups**: post-render y move. Frame counter increments.

## The shell loop, per frame

Every step that reads and writes only `SystemsState` lives in
`systems/frame_runner.cpp`; the shell (`presentation/game_app.cpp`) calls
them in this order and holds none of them.  8b onward stay in the
presentation layer because they need the window, the framebuffer and the
audio device.

- `wrap_frame_counter`: the wrap (after fc=61 has been used → a 62-value
  cycle) drives the timer decrement and the food-out death; `--god` refills
  the timer instead.  The shell then gathers the frame's inputs (they read the
  player after the wrap).
- `run_tick`: the inputs (flight physics steers from them), a deferred
  cave-sign teleport, the cave-entrance descent, then `run_frame(...)`.  The
  cheat picker pauses the world: no teleport and no `run_frame`; the descent
  still ticks.  An Enhanced-only animation stops game time the same way
  (`enhanced_fx_stops_time`: the teleport clouds, the Enhanced cave emerge,
  and the level start's arrival, which uses the same clouds; Classic's 2-tick
  emerge stays draw-only): no `run_frame`, so the frame counter, the level
  timer, the monsters, the RNG and every input wait, whatever the keys are
  bound to.  The shell's `wrap_frame_counter` waits too
  (`time_stops_this_tick`, which also covers the deferred teleport about to
  start the arrival): a wrap already due, and the timer tick with it, happens
  on the first tick that runs, so the cycle keeps its length.  Their
  counters tick down with the draw, so the world resumes at zero; a death
  cancels the emerge so the stop cannot wedge it.  After `run_frame`, in
  the same running tick, `tick_margin_walkers` walks the neighbours' margin
  stand-ins (Enhanced widescreen with Margin enemies Walk or Live; Still
  elsewhere) on the counters the bound screen's monsters saw: the frame
  counter from before `run_frame`, the L3A phase from after it
  (`update_entities` steps the phase before any monster moves).  It touches
  nothing the loop reads: no RNG, no entity of the bound screen.
- `end_tick`: the `--god` refill, then `run_post_frame_steps(...)`, **6b
  through 8a below**.  The order inside that function is this contract.
- **6b** death halo init/tick.
- **6c/6d** L5 glider entry (screen-9/18 grabs) and the screen-12
  detach + fly-away.
- **6e** position clamp + death-by-fall, *before* exits and
  transitions, so both fire in glider mode (the player update returns
  early there).
- **7** cave exit, or in a secret room: trampoline *then* the exit
  check (a bounce can reach the exit threshold the same frame).
- **8** surface transitions; **secret entry takes priority**, and the
  per-level transition handler runs only if no trap fired.
  **8a** cave-warp animation (never while inside a cave).
  **8b** level-complete intercept: **leave the loop**. The pseudo-exit
  screen never binds or renders, and the completing frame is neither
  composed, presented nor traced. The fade to black and the score tally run
  AFTER the loop, on the platform and boss drivers alike (inside it, the
  rest of the iteration re-presented the finished level for one frame).
- **8c** secret-room bubble scatter: while `secret_flag`, exactly one
  627-draw LCG pass per gameplay frame (3 draws × 209 iterations),
  entry frame inclusive and nothing at bind time.  Native runs it in
  the render gate (after the post-frame steps, before compose); the
  reference runs it as logic step 8c, the same per-frame consumption, and
  it must NOT depend on visual flags (an enhanced animation that skips
  or alters these draws forks every later RNG-driven event, because
  the LCG state persists past the room).
- **9** screen change: per-screen state clear, store rebind, and the
  one-frame walk/gravity skip for the next frame.
- Render.  Three draw-timed counters tick once per tick around it, never
  per smooth sub-frame: `tick_teleport_fx` before the HUD draw,
  `tick_get_ready` after it (draw-then-decrement; it waits while
  `time_stopped`, so a frozen frame counter cannot drain it), `tick_cave_emerge`
  after the tick's last present, so every present path saw one value.
- Trace snapshot is **post-render** (the reference captures at
  the frame top, i.e. after the previous frame's render, so render-side
  mutations like the club decrement are already applied).

## History

Every entry in this file exists because its absence was a caught
divergence: the input phase, the spawn shield, the transition skip,
the frame-counter phase and wrap width, the invulnerability-tick and
cave-descent slots, the flight ordering vs collisions, the ride nudge
(twice), the skip-frame attack latch, the L5 glider steps, the
clamp/fall-death order, secret-entry priority, the warp-anim cave
gate, the level-complete intercept, and the secret-room bubble pass
(render-path generation + a bind-time double-draw forked the LCG at
the first secret entry of a recorded full clear).
