# Working in this repo

stem is a multiplayer DAW written in Blood. Tony directs the work, mostly from his phone
over a terminal, with several agents on several computers. Everything an agent needs to
repeat a task belongs in this repo, not in a conversation. If you had to work something
out that the next agent would also need, write it down here or in `docs/` before you finish.

## Commands

Use the scripts. Do not call `blood` in a pipeline (`blood test | tail` has hung shells);
the scripts log to `build/logs/` and print the tail.

| Do this | With |
|---|---|
| Prepare a machine (installs the Blood version in `.blood-version`) | `scripts/setup` |
| Typecheck and test everything | `scripts/check` |
| Test one package or file | `scripts/check model` |
| Build all binaries into `build/` | `scripts/build` |
| Build or run just the desktop app | `blood build` (writes `./stem`) or `blood run`, at the repo root |
| Run the server so other machines on the tailnet can join | `scripts/serve` (`scripts/serve stop` removes the forward) |
| Publish screenshots, audio and test results for Tony to review | `scripts/preview "what changed"` |
| Build the phone app and run it in the iOS Simulator (see `docs/IOS.md`) | `scripts/ios`; `PREVIEW_IOS=1 scripts/preview "..."` adds its screen to the preview |
| Put the preview page on this machine's tailnet address (once per machine) | `scripts/preview-serve` |
| Run a built binary with the keys in `.env` | `scripts/run stem-app`, `scripts/run stem-cli IP ask "..."` |

`docs/ARCHITECTURE.md` says what each package is. Running things:

```sh
build/stem-app [IP[:PORT]]      # STEM_SERVER, STEM_NAME, STEM_HOME (autosave dir); STEM_OPEN=n opens track n's clip; STEM_SIZE=WxH; STEM_SHOW=steps
build/midi-probe [SECONDS]      # prints incoming MIDI; build it with: blood build stem.mididev.probe.main -o build/midi-probe
build/stem-server               # STEM_BIND (default `tailscale ip -4`, else 127.0.0.1), STEM_PORT (7836), STEM_FILE (project.stem);
                                # with ANTHROPIC_API_KEY it offers its model to everyone who joins (STEM_MODEL picks it)
build/stem-cli IP[:PORT] show   # also: starter | tempo BPM | watch | note TRACK PITCH STEP [CLIP]
build/stem-cli IP[:PORT] ask "make the bass busier in bar 2"   # the agent, without the window; --local skips the server's model
build/stem-cli IP[:PORT] ledger # every line, newest first; then: undo N | redo N
build/stem-render OUT.wav [PROJECT.stem] [PASSES]
build/stem-ask "prompt"         # one reply from the model in $STEM_HOME/settings.json. Environment only: ANTHROPIC_API_KEY, STEM_MODEL, STEM_ASK_SYSTEM
build/stem-script run FILE.js [PROJECT.stem]   # what a PsychoScript file would change; also: bench FILE.js [RUNS] | reference
```

## Keys and `.env`

The agent is optional and needs a model: a key on this machine, or a server that offers its
own. Keys come from the environment first, then the macOS Keychain (the app only).

- `.env` at the repo root is git-ignored; `.env.example` lists the names. `scripts/serve`,
  `scripts/preview` and `scripts/run` load it into the binaries they start (`load_env` in
  `scripts/lib.sh`). A line left empty is skipped. `scripts/check` and `scripts/build` do
  not load it: tests never need a key.
- Never commit `.env`, never print, echo or log a key, never put one on a command line, and
  do not run those scripts under `set -x`. Do not go looking for a key to borrow.
- A binary started by hand (`build/stem-app`) sees only your shell's environment.
- No key? `STEM_AGENT_STUB=FILE` makes a binary answer model calls from `FILE` instead:
  canned replies, separated by lines holding only `---`, given in order and then round
  again. It is for development only and says so wherever it shows: the model is named
  `stub`, the server and `stem-cli` announce it on stderr, and it is not a provider and is
  never saved. Set it on the server to try the server's model, or on `stem-cli` with
  `ask --local` to try a machine's own. Example replies are in `docs/SCRIPT.md`.

## Before you say something is done

1. `scripts/check` passes. New behaviour has a test; a bug fix has a test that failed before it.
2. If the change can be seen or heard, run `scripts/preview "what changed"` and give Tony
   the URL it prints. He reviews on a phone: the page is how he sees and hears the work.
   Look at the screenshots yourself first (`build/preview/runs/<latest>/*.png`).
3. `docs/ROADMAP.md` matches reality: move the item, and add anything you found but did not fix.
4. Say plainly what you did not verify (for example: not run on two machines, not listened to).

## Planning

- `docs/ROADMAP.md` is the plan: milestones, what is in progress and who has it, what is next.
  Take the top unclaimed item unless Tony says otherwise. Claim it by writing your branch
  name next to it, in the same commit that starts the work.
- `docs/DECISIONS.md` is the record of what Tony decided and why. Read it before proposing
  a design. Do not reopen a decision; if one looks wrong, say so to Tony and let him choose.
  Add an entry when he decides something new.
- One roadmap item per branch, named `<milestone>-<short-name>` (`m2-capture`). Commit or
  push only when Tony asks.

## Design

- `docs/DESIGN.md` is the visual language. The tokens are in `app/theme.blood`; UI code
  takes every colour, size and radius from there, never a one-off value.
- Every string the app shows is in `app/words.blood` (`W_` constants, `w_` functions),
  never inline. The rules for them are in `docs/DESIGN.md` under Words.
- Mockups are HTML in `docs/design/`. `scripts/preview` publishes them at `/stem/design/`.
  To propose a look, add or edit a mockup there and send Tony that URL before building it.

## Blood

Blood is pre-alpha and you will not know it from memory. Look things up.

- `docs/BLOOD.md`: the toolchain and project layout, mapped from pnpm workspaces.
- `blood guide list`, then `blood guide <topic>`: language, ownership, effects, ffi, ui, traps.
- Exact signatures: `~/.blood/toolchains/v*/share/skill/std.sig` and `pkg.sig`. Grep them
  instead of guessing an API. Examples are in `share/skill/examples/`.
- Sources of fetched packages (`audio`, `ui`): `.blood/pkgs/*/`.

Things that have already cost time here:

- `if opt is .Some(c) { c.change() }` compiles, but the change does not reach `opt`. Take
  the value out with `std.mem.take(mut opt)`, change it, and put it back.
- `std.os.args()` does not include the program name.
- A dependency that uses a capability needs it on the `Dep` (`caps: [.Net]`), and
  `blood pkg lock` after any manifest change.
- A peer that sends and closes at once arrives as readable and hung-up in one poll event.
  Read before closing.
- An `extern service` used from a forked task must be declared `shareable`.
- On a Mac, a listener bound to the Tailscale address (or to 0.0.0.0 and dialled through it)
  never gets a connection. Bind to 127.0.0.1 and forward with `tailscale serve --tcp`, which
  is what `scripts/serve` does. A leftover server bound to the Tailscale address on the same
  port swallows dials made from the same machine, so stop it before testing locally.
- `ui` font slots below 16 are built in; `Runner.font` only accepts slots from 16 and fails
  silently otherwise.
- Key-up reaches only `View.on_input` on the node holding keyboard focus; typed characters
  arrive there as `InputKind.Text`. `View.key` bindings fire even in a text field and never
  see key-up. Clicking a button takes focus; hand it back with `cmds.focus(id)` in `update`.
- `v.on_click` goes inside a container's block, before its children. A `v.field` puts its
  text at the top of its padding; centre it with vertical padding.
- `STEM_SHOW="tempo;sam;ask=TEXT;open;ledger"` makes the app act by itself after it opens
  (edits, a request to the agent, the ledger's selection, `settings`, `nokeys`): the steps
  are listed in `app/show.blood`. `scripts/preview` uses it with the canned replies in
  `scripts/stub/` to photograph the ledger, a question, the no-agent state and Settings,
  at the default size and at 900 by 700. Add a step there to photograph a new state.
- Commands go in the root's `on_input` (`page_key` in `app/view.blood`), not `View.key`,
  which also fires while a text field has the caret. A field's own keys (Return, Esc) are
  `v.on_key` straight after the `v.field`.
- A block that uses a service (`update` needs the network) can be handed to `ui` from a
  `test` or `main`, not from a helper function: the helper's block queues the message and
  the helper applies it after (`rig_apply` in `app/side_tests.blood`, which also runs the
  commands with `ui.pop_next_send`). A view block cannot `return` early either: split it
  into two functions.
- `Scene.step_with` redraws only what a message or event marked. After changing state by
  hand in a test, send a message (a `Tick`) before reading `rect_of`.
- The real `draw`/`update` can be driven headlessly (`ui.Scene.open`, `ui.Window.headless`);
  the last test in `app/app_tests.blood` is the example.
- Tests build unoptimised and a case times out at 30 s: keep audio tests to a second or two.
- `priv fn` names are shared across every file of a namespace, tests included.
- In a struct literal `..base` goes last. Editing a record? Use `Rec { field: x, ..old }` so
  fields added later are carried.
- Run the app for tests and screenshots with `STEM_HOME` set to a temp dir, or it will load
  and overwrite the real autosave in `~/Library/Application Support/stem/`.
- `ui` scrolls vertically only (`v.scroll`). Rows with `h: .Fill, min_h, max_h` inside a
  filled scroll share the height between the bounds and scroll below the minimum.
- `v.on_drag` goes first inside a container's block, like `on_click`. `DragEvent.ratio_x()`
  is 0..1 along it; treat `.Cancel` like `.End`.
- A struct literal or a call with a trailing closure cannot sit in an `if` or `match` header
  (`if Key { n, id } < low {`, `match v.find_index { .. } {`): put it in a `let` first.
- `for x in f()` borrows the elements, so `move x` inside moves only the borrow
  (`view_escapes`). Write `let v = f()` and `for x in move v`.
- Every recorded action is an edit plus a ledger line, so `replica.clock` goes up by two.
  Ledger text is asserted word for word in `app/app_tests.blood`; change both together.
- A closure cannot be stored in a `let`; use a `priv fn`. `Vec.remove` fails with `NotFound`;
  use `try_remove`. `std.sys.Stdio` has no `println`; use `write_out`.
- Fields of another package's struct with neither `pub` nor `priv` can be read and written
  from outside. `engine/trim.blood` relies on this for `audio.AnalogPolySynth`; recheck it
  after a Blood or `audio` bump.
- Analog synth voices get random phase and detune per slot, so two renders cannot be
  compared sample by sample; compare levels or a single voice.
- A callback given to `ui.ios.route_with` cannot use services or change the caller's locals;
  queue the message and apply it after routing (`ios/app.blood`).
- Test against a private server (`STEM_BIND=127.0.0.1 STEM_PORT=7911 build/stem-server`,
  `build/stem-app 127.0.0.1:7911`), never the shared session on 7836.
- A struct with private fields cannot be built outside its package even if every field has
  a default; give it a `pub fn T.new()`.
- Rounded rects have a soft edge on every side, so two leave a seam; plain rects abut
  cleanly. `v.spacer_styled` may not paint its background; use `v.rect`.
- Nothing can wake the `ui` runner from another thread: a background thread leaves work in
  a `Mutex` for the tick to collect (`app/midi.blood`).
- `scripts/ios build` is a quick link check for the phone host without the simulator.
- A `///` comment must sit directly on a definition; use `//` for a file's header. A
  closure call cannot be a `match` subject: bind it with `let` first.
- A helper that takes `move msg: Msg` and builds a pressable container uses
  `let g = v.open_row(key, box)`, `v.on_click(move msg)`, children, `v.end(move g)`: a
  message cannot be moved into the block form's closure. `pill` and `round` in
  `app/view.blood` are the examples.
- `dbg` in a test prints nowhere `build/logs/` keeps; assert instead.
- `corners: .Circle` is a disc only on a square box. `ui` has no letter-spacing, no inset
  shadow and no outline outside a box (`docs/DESIGN.md` lists what it could not draw).
- A `priv fn T.method` can be called only from the file that declares it (`no method`),
  though a plain `priv fn` is shared by the whole namespace. Put helpers that need a type's
  private methods in its file, or make them plain functions.
- A `"""` string has no newline at its start or end, whatever the layout.
- `?` and `fail` are refused while a linear value is alive (`linear_not_consumed`): a
  `Mutex`, a `TempDir`, an `Fd`. Make the calls that can fail first, or keep the result
  with `let r = try f()` and match on it.
- A closure cannot move a captured local into something (`desk.with { mut d => d.done.push(x) }`
  is refused): push `x.clone()`.
- `http.Client.Host` is a bundle that already holds `std.sys.Host` and `std.tasks.PoolTasks`.
  Where those are provided anyway (the app), provide `http.DnsLookup, http.Client.Live`
  instead, or the build says `ambiguous_provider`.
- A package that depends on the root package (`ios`) must grant every capability the
  root's own dependencies use; the error names the ones missing.
- A layer argument declared `move` wants an owned value even for a constant: `Store(SERVICE.clone())`.
- `update` reads no environment, file or Keychain. What needs them is left as a chore and
  done by `agent_out` in `main.blood`, the way autosave is; the model call itself runs on
  its own thread (`agent_loop`) and comes back on a tick, the way MIDI does.
- The wire protocol has a version (`stem.wire.VERSION`, sent in `Hello`). Bump it when a
  message changes; a server hangs up on any other number, so rebuild every machine together.
- `v.on_input` goes after the node it listens on (it attaches to the node just closed),
  unlike `on_click` and `on_drag`. Its event has the pointer relative to that node, the
  node's rect and the modifiers; a Down that replies `.Send` keeps the pointer until Up.
  `on_drag` reports no modifiers. `app/timeline.blood` (`lane_reply`) is the example.
- A headless pointer is `ui.engine.HostEvent { kind: EV_DOWN | EV_MOVE | EV_UP, mods, a, b }`
  with `a`, `b` the position times 16 and `mods` the host's bits: cmd 1, shift 2, opt 4,
  ctrl 8 (not `ui.tokens.MOD_*`). Call `route_event_with` in the test itself: a helper
  that takes the closures is refused (`block_expand`).
- `.Some(x)` or `.None` inside a tuple literal does not infer; bind it to a typed `let`
  first. `match f { .. } {` with a trailing closure does not parse; bind the call first.
- The session scratchpad is shared by every agent of a session: keep your files in a
  folder of your own there, or another agent's script of the same name replaces yours.
- New packages go in `workspace.blood` `members` and in the table in `docs/ARCHITECTURE.md`.
- The repo root is itself a package (the desktop app, sources in `app/`, namespace `stem`),
  listed as `"."` in `workspace.blood`. That is what makes a bare `blood build` work at the
  root: a workspace with no root `package.blood` refuses it. A binary is named after the
  namespace that holds `main`, so an entry `x.app.main` would try to write `./app` over the
  `app/` folder.

- HTTPS is Blood's `http` package (`llm/client.blood`). `http.Client.Host` is the bundle a
  `main` provides; library code takes `needs { http.Client }`; tests provide
  `http.Client.Stub(config)` and read what was sent with `http.ClientStubCtrl.requests()`.
  The client refuses `http://` and private addresses (127.0.0.1 included) unless a
  `ClientFetchConfig`/`ClientReactorConfig` allows them, and its TLS is 1.3 only: a server
  that stops at TLS 1.2 fails the handshake, which is not a certificate failure.
- A package from Blood's own set needs its capabilities on the `Dep` and a `Grant` per
  package it pulls in, in `workspace.blood`. `blood pkg add NAME` run inside the package
  prints the exact lines and changes nothing; paste them, then `blood pkg lock`.
- `match try f() { .. }` and `assert try f() == x` do not parse. Bind first:
  `let r = try f()`, then match or assert on `r`.
- A `catch` arm names a variant for an enum error (`http.ClientError.Request { kind, .. }`)
  and the type for a struct error (`std.sys.IoError { .. }`); `_ =>` takes either.
- `str` has no `.bytes()` or `.to_str()`: a `str` passes where `[u8]` is wanted,
  `std.bytes.of_str(s)` gives a `Vec<u8>`, and `.trim()` already returns a `str`.
- `[a, b, c]` in a `let` is a fixed array with no `push`; write `let v: Vec<T> = [a, b, c]`.
- `std.sys.Env` is not `shareable`, so a forked task cannot read the environment. Read it
  before the fork and pass the value in (`stem.llm.find_key`, then `complete_with`).
- A service of our own is `pub shareable service S { fn op(..) -> T fails { E } }` and a
  provider is `pub layer S.Name: S { fn op(..) { .. } }`, or `pub layer Name(move x: T): S
  needs { Other }` when it holds a value or calls another service (`KeyStore` in
  `llm/settings.blood`, `Store` in `keychain/store.blood`). A layer may live in another
  package than its service. An unused parameter is silenced with `let _ = name`, one per
  line: `let _ = (a, b)` tries to move them.
- The Keychain tests file and remove real items under the service `stem-test`. They pass
  without testing anything where the Keychain is locked (ssh with no screen session).
- A linear value cannot be moved in both an `errdefer` and the normal path. Bind
  `let r = try op(x)`, then consume `x` in each arm of a `match r` (`write_private` in
  `llm/settings.blood`). A `TempDir` in a test wants `defer TempDir.close_quiet(move t)`.
- `std.sys.AtomicFile.create(path, 0o600u32)` makes a file with a chosen mode;
  `Fs.write_atomic` has no mode argument.
- A test whose name is also a function's name in that namespace (`test "spike"` beside
  `fn spike`) is refused as a duplicate definition.
- `priv fn Type.method` can only be called from the file that declares it; a plain
  `priv fn` is shared by the whole namespace. Use the plain form for anything another file calls.
- A `///` comment followed by a blank line is a syntax error; use `//` for a note that
  documents nothing. A field default must be a literal (`16_777_216`, not `16 * 1024 * 1024`).
- `Vec<str>` has no `.join`: `std.text.join(v, ", ")`. `dbg()` prints nothing from a test
  that passes; to see a value, assert it equals `""` and read the failure.
- A layer cannot move a constructor argument into its state (`unsupported construct:
  layer_step`). Start the state empty and fill it through an op of the service
  (`Booth.open` in `script/run.blood`).
- A Git dependency only resolves if its own dependencies do: one that names a member of its
  own workspace needs `workspace.blood` at that repository's root, and nothing here can
  override a fetched manifest. That is why PsychoScript is in `third_party/`; read its
  `README.md` before updating it.
- `blood build` is already optimised: `--release` changed neither size nor speed.
- Code in `third_party/` is someone else's. Do not edit it beyond the changes its README lists.

- A clip has no stored length. Use `c.len()`, `c.end()`, `c.step()` and `c.count()`
  (`model/clip.blood`); never multiply `steps` yourself, the field may hold anything.
  Likewise `n.odds()` and `n.strikes()` for a note's chance and repeats.
- A change to `ClipRec`, `NoteRec` or anything else inside `stem.model.Body` changes the
  wire and both save files. Bump `stem.wire.VERSION`, the hub's `VERSION` and the app's
  `SAVE_VERSION`, and keep old files opening: `model/legacy.blood` has the old records
  and `OldOp.now()`. To prove an old file loads, print one from the build before your
  change with a throwaway test (`dbg(std.enc.hex_str(h.saved()))`) and load those bytes
  in a test; the `2026-12-23` fixtures in `hub_tests`, `app_tests` and `tools_tests` are
  the example.
- Note tools belong in `model/tools.blood` and return edits; the app, `script` and `cli`
  commit them. Do not write a second quantize or transpose in a caller.
- Moving a function between files of one namespace changes nothing: use that to keep
  `app/` files apart (`editor*.blood`, `timeline*.blood`, `strip.blood`) so two agents do
  not edit the same file.
- `git checkout FILE` to undo an experiment throws away every uncommitted change in the
  file, not just the experiment. Make a WIP commit before trying something you mean to revert.
- A `Map.get_view` result is a `view T`; to keep a plain number from it, write `e + 0`
  or copy it out in a `match` with a typed `let`.

- `ui` cannot place or read a scroll's position. A node it has not seen starts at the top,
  so `app/editor.blood` names the grid's node anew for each clip opened.
- A Cmd, Option or Ctrl chord reaches `on_input` as `Key` with the unshifted character
  (⇧⌘] is `]`); a plain character arrives as `Text`. Host `mods` bits: 1 Cmd, 2 Shift,
  4 Option, 8 Ctrl; arrows are 63232 to 63235 (up, down, left, right).
- A bare `.None` in an `if` used as a `match` subject has no type: bind it to a typed
  `let` first. A `str` parameter stored in a struct or state needs `.clone()` (or `move`).
- In a headless test a state changed behind `update`'s back is not redrawn by
  `Scene.step_with` enough for a control that was off to hear a press: send a tick.
- A clip may not lie over another on its track (`clip_fits`, `app/timeline_update.blood`).
  Anything that lengthens a clip checks it; the step count goes through `stretch`.
- A person's ledger line and a script's for the same action must read the same: write the
  line in `script/words.blood` and call it from `app/words_ledger.blood`.
- A node may have both `v.on_drag` (first inside its block) and `v.on_input` (after it).
  `on_input` hears the press first: `.Send` takes it and keeps the pointer until Up,
  `.Pass` leaves it to the drag. That is how Shift picks between two gestures on a cell of
  the step grid (`cell_reply`, `app/editor.blood`). Only the node that took the press
  should answer the moves after: compare with what `update` stored.
- In a `stack`, a later child lies over the earlier ones and takes the pointer for its
  whole box, drawn on or not. Put what is pressed last, and draw under it only what needs
  no press. An opaque background on an upper child hides the layers below it.
- A node cannot draw outside its box. To draw across two cells, draw in a layer of the
  row under the cells, placed by a leading spacer (`off_note`).
- In a headless test `measure_text` in the `LABEL` face comes out wider than the text is
  laid out, so a row packed by measuring (`pack_rows`) may wrap in a test and not in the
  app. Look for the control on either line; check the real width in a screenshot.
- To photograph one state without publishing a preview: start `build/stem-app` with
  `STEM_HOME` in a temp dir and `STEM_SHOW`, wait four seconds, then
  `screencapture -x -o -l "$(build/winid PID)" out.png`, as `shot` in `scripts/preview` does
  (`swiftc -O -o build/winid scripts/winid.swift` once). The picture is one pixel a point.
- Make a clip for a person with `new_clip` (`app/timeline_update.blood`) or
  `Project.in_key` (`model/clip.blood`), never a bare `ClipRec`: that is what gives it the
  key of the clips around it.
- The length of the song is `stem.model.SONG_BARS`. Do not write 16 or 64.
- `std.text.find` does not return an `Option`: it fails with `std.NotFound`. Write
  `std.text.find(s, ". ") ?? s.len()`. A fixed array (`[36u8, 38]`) has no `.contains`;
  bind it to a `Vec` first.
- `scripts/check PKG` typechecks the whole workspace before it tests the one package, so
  a caller you broke elsewhere stops it. The log of the tests is stale when that happens.
- The app opens on `Session.add_demo` (`client/starter.blood`), whose clips are of several
  lengths and grids; tests start from `add_starter`, two one-bar clips. `scripts/stub/`
  and the `STEM_OPEN` numbers in `scripts/preview` are written against the demo.

- A control's height is never `TOUCH` or `CTRL` written out: `draw` makes one `Sizes`
  (`sizes(s.touch, v.width())` in `app/theme.blood`) and hands it down as `z`; use `z.ctrl`,
  `z.lane`, `z.row`. Nothing in Blood says the target is iOS (`std.os.Os` has no such
  case), which is why the phone host sets `State.touch`.
- Buttons that are choices of one thing are joined: `let g = strip_open(mut v, z, key)`,
  then `pill` or `square` with a `Seat` (`seat_of(i, n)`), then `v.end(move g)`. A button
  alone takes `.Alone`. A seated button is two hairlines shorter and narrower than one
  alone, and its node is a child of the strip's: in the editor's rows the strip is named
  `s` and the index of its first part (`ed_part_node`, and `ctl` in `app/editor_tests.blood`).
- `ui.Style.radii` rounds chosen corners (the ends of a strip). A rounded box and a plain
  one abut cleanly across a hairline of the frame's colour; do not put `opacity` on a
  seated button, the frame shows through it (`seg_style` uses a solid darker ground).
- `align: .Baseline` on a row stands a small label and a large number on one baseline
  (`readout` in `app/view.blood`).
- A colour token that changes must still pass `app/theme_tests.blood`, which computes the
  WCAG ratios; update the table in `docs/DESIGN.md` from the same numbers.
- The headless tests measure text with `ui.OutlineText`, the window with CoreText: a
  width threshold (`TOP_W`, `STRIP_W`) has to hold in both. Measure in a screenshot too.
- To see the build before a change beside the one after: `git archive COMMIT | tar -x -C
  DIR`, copy `.blood` into it and `blood build stem.main -o build/stem-app` there.

## Rules of the codebase

- The audio thread never allocates, locks for long, or runs script code. `engine` has a
  test that fails if rendering allocates; keep it passing.
- All shared state changes go through `stem.model` ops. Nothing else is sent between
  collaborators except playhead positions.
- `model`, `engine`, `wire` and `hub` do no I/O. Keep sockets, files and devices in `net`,
  `server`, `audiodev` and the apps, so the logic stays testable without them.
- Scripts change the song only through `stem.script.run`, which returns edits and touches
  nothing. `script` and the VM under it keep `caps: []`; never run a script on the audio thread.
- Access control is Tailscale. Do not add accounts or passwords, and do not bind the server
  to a non-tailnet address by default.
