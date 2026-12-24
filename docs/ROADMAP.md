# Roadmap

Top to bottom is the order to work in. To claim an item, put your branch name after it.
When it is done, move it to Done with the date. Found a problem you are not fixing now?
Add it under the milestone it blocks.

## In progress

**Milestone S: the clip sequencer** (`docs/SEQUENCER.md`).

- S1. Records, playback, note tools, formats, and the app's files split. `s1-model`: done
  on the branch, 2026-12-23, not merged. `scripts/check` passes; the app looks and plays
  as before. Checked by tests and by loading a real old server file in a private server;
  nobody has listened to chance, repeats or an overlap. `docs/SEQUENCER.md` ("Built on
  `s1-model`") has the calls, the rules chosen for what was open, and what is left.
- S2. `s2-editor`: done on the branch, 2026-12-23, not merged. Steps and step size, a
  column per step with pages past what fits, off-grid notes and Quantize, scales and all
  12 notes with folded rows, chance and repeats on selected notes, the tools and their
  keys, in tabs over the grid. `docs/SEQUENCER.md` ("Built on `s2-editor`") has the rules
  as built. Checked by tests and `STEM_SHOW` screenshots only. Known after S2:
  - The grid opens folded to its notes because `ui` cannot place a scroll.
  - `s5-editor-finish` (2026-12-24, merged) made right what S2 left
    weak: notes off the grid drawn in proportion over a line at the step; ⌥⌘↑↓ for the
    step size; Shift-press and Shift-drag to select; `Mixed`; `Set chance to 50% · 2
    notes · Bass bar 1`; the tab's row folded in a short window; the editor's words.
    Left after it:
    - Nothing printed says that Shift selects, nor the page keys, `,` `.` and esc.
    - At 900 by 700 the grid has fourteen rows in view as it opens (eight before
      `d1-compact`), and fewer once a tab's row shows or the clip is also paged.
    - A selecting drag cannot scroll the grid; a note off the grid has no hover look.
    - `song.changeNotes` names what it set only for chance alone or repeats alone;
      velocity or length alone is still `Changed 2 notes`.
    - In tests the stand-in label font measures wider than it is laid out, so the Grid
      tab's Size group is on a second line there; in the app it is on the first.
- S3. `s3-timeline`: done on the branch, 2026-12-23, not merged. Lanes with clips as long
  as their steps, anywhere; press to make, drag to move and resize, keys; Keep with the
  player's timing. `docs/SEQUENCER.md` ("Built on `s3-timeline`") has the rules as built.
  Checked by tests and `STEM_SHOW` screenshots only. Known after S3:
  - The timeline's keys are ⌘ with the arrows because the editor has Option with them.
    (Length is ⌥⌘←→ only: the editor's `[` `]` went when S2 merged main.)
  - Keep over a playing loop puts notes where they were heard, into the clips already
    there if those bars are taken, not into a new clip at the next free place. Tony's to
    confirm.
  - No snap control and no beat snap by touch (Shift is the only way).
- S4. `s4-script`: done on the branch, 2026-12-23, not merged. The `song` API, the song as
  text in the agent's prompt, the change lines and `stem-cli` speak of clips with a start,
  steps, a step size and a key; notes take fractional steps, chance and repeats; the note
  tools are `song` calls. `docs/SCRIPT.md` has the reference and "How a clip is addressed".
  Checked by tests and by `stem-cli ask` against a private server with a stub model.
  Known after S4:
  - No model has written a script against this API: the reference, the song as text and
    every error message are untried on one.
  - The change lines name a clip `Bass bar 2`, or `Bass bar 2 beat 3` off the bar line.
    Since S3 the app's ledger words call `stem.script.clip_name`, so the two agree.
  - A drum hit written with repeats and no length lasts one step; without repeats, half a
    sixteenth, as the app's hits do. A hit the app made needs a length before repeats on
    it can be heard apart.
- S6. `s6-song-finish`: done on the branch, 2026-12-24, not merged. A new clip takes the
  key of the clips around it; the face's Key shows the key in use; one song length (64
  bars) for the app and scripts; the agent is told the open clip's beat; a demo song with
  clips of several lengths, grids and a second key; an agent run's ledger line says what
  it did; a failed script shows one short line; one wording per action for people,
  scripts and `stem-cli`. `docs/SEQUENCER.md` ("Built on `s6-song-finish`") and
  `docs/SCRIPT.md` ("The lines") have the rules. Checked by tests and `STEM_SHOW`
  screenshots only. Known after S6:
  - Nobody has listened to the new demo song.
  - A ledger row has room for about thirty characters, fewer on the selected row, which
    also holds the `return` hint: `Wrote 8 notes · Bass bar 3 · +1` is cut there with `…`.
  - `add_starter` and `stem.script.demo()` are still one-bar clips, because the tests
    built on them count their steps.
  - `stem-cli tempo` takes 20 to 400 where the app stops at 40 and 240, and `stem-cli
    note` counts steps from 0 where scripts and the editor count from 1.
  - A clip changed with no line of its own falls back to `Moved clip`, `Resized clip` or
    `Changed clip` with no "to where": rare (an edit from an older build), and plain.
  - `scripts/preview` was not run on this branch. Its ledger shots now ask for bars 3
    and 4 of the bass (`scripts/stub/script.txt`), since bar 2 is inside a two-bar clip.

Known after S1, for whoever takes the next three:

- Wire protocol 3, server file 4, autosave 2. **Every machine is rebuilt and the server
  restarted together.** Old files open; once saved they cannot be read by an older build.
- Until S2 the editor shows a clip that is not sixteen sixteenths on the sixteenth grid
  and ignores presses in it. Until S3 a clip shows only in the lane of the bar it starts
  in, however long it is, and a press on a lane it runs over makes a new clip that cuts it.
  (S3 is built: see above.)
- Nothing in the app runs the note tools yet, so nothing writes their ledger lines.
- The rules chosen for what the spec left open (overlap, the dice, swing on triplets,
  quantize collisions, tools that cannot be done whole) are Tony's to confirm.
- New text Tony has not read: the names in `model/words.blood` and the tools' lines in
  `app/words_ledger.blood`.

**Milestone L: Ledger and the shared agent** (concept C in `docs/design/agent.html`; decisions
of 2026-12-23). Four branches run in parallel, then get joined.

- L1. Ledger in the model: every action by anyone is a shared, numbered line that anyone
  can undo or bring back. `l1-ledger`: done on the branch, 2026-12-23, checked by tests
  only. Nothing draws it yet (that is L5); `docs/ARCHITECTURE.md` says how it works.
- L2. Done on `l2-look`: see Done.
- L3. `script` package: PsychoScript embedded, a `song` API whose calls become model edits. `l3-script`
  (built and tested on its branch, not merged; `docs/SCRIPT.md`). Known, for L5 to deal with:
  - No model has written a script against the API yet. The reference and the error messages
    are untried on one.
  - `run` returns the edits but not the values they replaced. An undo line needs those:
    read them from the project before committing.
  - A run sees the project as it was when it started. Edits other people make while the
    model is thinking are merged, not re-read: a script can add notes to a clip someone
    has just removed.
  - The change lines (`script/words.blood`) and every error message a script can get
    (`script/desk.blood`) are new user-facing text Tony has not read.
  - `script/music.blood` repeats limits from `app/` (bars, tempo range, pitch range,
    default velocity). Only the drum table is checked by a test.
  - Removing a clip or track leaves its notes in the project, as the app does.
  - The VM is upstream's code for Blood 0.0.19, vendored at one commit; it runs on 0.0.20
    unchanged, but a Blood bump can break it (`third_party/psychoscript/README.md`).
- L4. `llm` package: provider settings (Claude, OpenAI, OpenAI subscription, OpenAI-compatible)
  and a Claude client. `l4-llm` (built; no call with a real key has been made yet)
  - For L5, the app's side: provide `stem.keychain.Keychain` and
    `stem.keychain.Store(stem.keychain.SERVICE)`; call `availability(settings,
    keys_present(), server's offer)` to show or hide the ask box; on `Source.Local` run
    `complete_with` in a forked task with a key from `find_key`; on `Source.Server` send the
    request over the wire (not built: the messages, and the server answering with
    `complete` and its own environment key, belong to the wire, hub and server branch).
  - Not done or not known:
    - The default model (`claude-sonnet-5-6`, effort `low`) is a guess from the docs. Time
      it against `claude-haiku-5-5` and `claude-opus-5-6` on real script prompts and pick.
    - The reply does not stream: nothing shows until the whole script is back.
    - Refusal fallback (`fallbacks: "default"` and its beta header) is sent by default and
      has never met the live API. If the first real call is rejected, set
      `"refusal_fallback": false` in `settings.json` and report it.
    - A retry that then succeeds is not tested: the `http` stub gives one answer per route.
    - OpenAI, OpenAI subscription and OpenAI-compatible only store their settings and
      keys; a call fails with "not available yet". A local endpoint (`http://127.0.0.1`)
      will also need the `http` client told to allow cleartext and private addresses.
    - Keychain: works on this Mac from a terminal. Not tried: the app bundle, a rebuilt
      binary reading an item an older build filed (macOS may ask the person to allow it),
      a locked Keychain over ssh, and iOS (the same C should compile there; the package
      only links it for macOS so far).
    - Blood's TLS is pre-alpha and unaudited by its own README, and speaks TLS 1.3 only.
    - The phone build does not include `llm` or `keychain`; nobody has tried `http` on iOS.
- Found in L2, not fixed: knobs need the value at the start of a drag kept in `State`
  (`ui` reports only the pointer); none of the keys suggested in `docs/DESIGN.md` under Keys
  is bound; the phone host does not register the label font; `ui` has no letter-spacing.
- L5. Join them, in two steps.
  - L5a. Everything behind the ask box, with nothing drawn. `l5a-agent-run`: built on the
    branch, 2026-12-23. Checked by tests and by hand through `stem-cli` against a server,
    both with a stubbed model (`STEM_AGENT_STUB`); **no call to a real model has been made**.
    `docs/ARCHITECTURE.md`, "A request to the agent", says how it works. Done:
    the `agent` package (prompt, reply parsing, run with one retry); the server's model
    (wire messages, a protocol version, hub queue, calls on server worker threads);
    the app's side (`app/agent.blood`: availability, ask, cancel, the run off the UI
    thread, the ledger line, settings and key messages); `stem-cli ask | ledger | undo |
    redo`; `.env` loaded by `scripts/serve`, `scripts/preview` and `scripts/run`.
  - L5b. Draw it. `l5b-draw`: built on the branch, 2026-12-23. The ledger column and ask
    box (`app/side.blood`), the settings page (`app/settings.blood`), the two-pane key
    scheme (`page_key` in `app/view.blood`), paging in narrow windows, and `STEM_SHOW`
    (`app/show.blood`) so `scripts/preview` can photograph them. `docs/DESIGN.md` has the
    layout and the keys as built. Seen in screenshots and driven by synthetic input in
    `app/side_tests.blood`; run once against a private server whose model was the stub.
    **No real key press, click or model call has reached it.** Not done:
    - Three of the four providers can be chosen and given a key but not called; the page
      says `Not available yet`.
    - The key field hides its text by colour only (see DESIGN, what `ui` could not draw).
    - The arrows do not scroll the ledger to a selected line that is out of view.
    - A question from the agent is cleared by nothing but the next request.
    - The phone gets the paged layout and a Ledger button, unseen in the simulator on this
      branch (`scripts/ios build` links). The phone host commits `update`'s commands but
      never runs them (`ios/app.blood` calls `dispatch_commit` and stops), so `cmds.focus`
      does nothing there: `/` and the hand-back of focus do not work on the phone.
    - The default window grew from 1180 by 860 to 1240 by 888, for the face's new Settings
      button and the two-row strip beside the ledger. Not checked on a 13-inch screen.
    - ⌘Z typed in the name or server field no longer undoes the song (it used to).
    What the view was given to work with:
    - Ask box: show it when `agent_ready(s)`; otherwise `agent_off_words(s)` says what to
      do. Send `Msg.AgentAsk { text }` and `Msg.AgentCancel`. While `agent_busy(s)`:
      `w_agent_working(agent_elapsed_ms(s))`, and `s.agent.run` has the request, route and
      model. Afterwards `s.agent.question` or `s.agent.error` (with `error_detail` and
      `error_script`) is set, or neither; `s.agent.last_line` is the new ledger line,
      already selected. Strings: `app/words_agent.blood`.
    - The ask box needs a text field of its own and its draft text in `State`; a key typed
      into settings needs the same, and must not be echoed. Neither exists yet.
      `returns_keys` in `app/state.blood` decides which messages hand the keyboard back to
      the instrument keys: `AgentAsk` does, typing a model name does not.
    - Settings page: `agent_choices(s)` lists the models (`ModelChoice.label()`,
      `.chosen`, `.ready`), `PROVIDERS` and `Provider.label()` the providers,
      `agent_key_source(s, p)` with `w_key_source` where a key is. Send `SetProvider`,
      `SetModel`, `SetDefer`, then `SaveSettings` (the first three change memory only and
      set `s.agent.unsaved`); `SetKey` and `RemoveKey` act at once. Trouble is in
      `s.agent.settings_error`.
  - Not done or not known, for L5b and after:
    - The prompt, the `ASK:` convention and the retry have never met a real model. The
      first live session should time `claude-sonnet-5-6` against the others (L4's note).
    - The reply does not stream, so nothing shows until the script is back.
    - Cancel is local: a call already with the server's model runs to its end there, and
      until it does the server answers that person's next request `Agent busy. Try again.`
    - The script runs on the UI thread when the reply arrives (0.1 to 2 ms measured; a
      runaway script is stopped after at most a second, and the window waits that long).
    - One request at a time per person. A second `AgentAsk` while one is in flight is dropped.
    - A question from the agent is a ledger line everyone sees. Answering it is a new
      request: the agent is not shown the earlier exchange.
    - The model sees the song as it was when asked. Edits made while it thinks are not
      re-read by it; the script does run against the newer song.
    - The server's model is Claude only, chosen by `STEM_MODEL`; it reads no settings file.
      It makes at most three calls at once and has no budget or rate limit beyond one
      request per client. Nothing tells clients when its key stops working.
    - The phone build links the agent and can use a server's model, but has no key store
      (`llm`'s Keychain shim is linked for macOS only) and nothing drawn.
    - `app/agent_tests.blood` drives a hub over a real loopback socket; `server`'s own
      socket loop and worker threads were run only by hand.
    - `stem-server` killed within a second of an edit loses that edit: it saves on a quiet
      second and has no signal handler. Older than this branch; seen while testing it.

Known problems in Milestone L:

- "Hear before" is not built.
- Never run between two machines or over a real socket: the ledger is tested in `model`,
  `wire`, `hub` and the app's `update`, not through `server` and `client`.
- An action's edits and its ledger line go out as two messages. A connection lost between
  them leaves a change with no line.
- A line carries the before and after of every slot it changed, and is sent whole again
  when it is undone or brought back. 200 very large agent runs could pass the 16 MB frame
  a newcomer's welcome must fit in. Nothing limits the size of one line.
- Line numbers can shift by one: when two people act at the same moment, and when someone
  who worked offline joins and their lines are merged in by number.
- Cmd-Z reaches only lines made in this run of the app. After a restart, earlier lines can
  be undone from the ledger but not by key. A new action empties redo; the undone lines
  stay in the ledger.
- A line whose every slot was changed by someone since is still marked undone, though
  undoing it changed nothing.
- `stem-cli` edits other than `ask`, and the starter and demo loops, write no ledger line.
- A line's text is fixed when it is written. A track renamed later keeps its old name in
  old lines; the change lines of an open row use the name it has now.
- The ledger says `volume 65%` because the fader is 0 to 100. `docs/DESIGN.md` gives
  `Pad volume −3 dB` as the example; that needs the fader in dB first.
- Status-line strings are still inline in `app/state.blood`.
- Builds from before `l5a-agent-run` cannot join a server built after it, or the other way
  round (wire protocol 2: `stem.wire.VERSION`). Rebuild every machine and restart the
  server together.

**Design.**

- D1. `d1-compact`: done on the branch, 2026-12-24, not merged. The compact controls Tony
  chose (`docs/design/controls.html`, option 2) on the Mac, with the phone and a window
  under `NARROW_W` kept at 44 points (`sizes` in `app/theme.blood`); and the palette with
  its contrast rules held by `app/theme_tests.blood`. `docs/DESIGN.md` is rewritten to
  match. Checked by tests and `STEM_SHOW` screenshots at 1240 by 896, 900 by 700 and 560
  by 800; `scripts/ios build` links. Left after it:
  - Hover and pressed looks of the strips, and the orange under Delete, were not seen live.
  - The face has no legends, so space, ⌘Z, ⇧⌘Z and return are not printed: Tony to confirm.
  - Anyone else here puts the face on two rows at 1240 points (`TOP_W` is 1220).
  - Under about 900 points the face's first row runs off the edge. It did before; the
    phone needs a face of its own (see Next, 2).
  - A field's placeholder is drawn by `ui` in near-white ink; it should be `MUTED`.
  - Not run in the iOS Simulator: on the phone the ledger's lines are now 44 points tall.
  - A pentatonic clip's fifteen rows are about 31 points tall at the default size; the
    holes stay 16 points (`ui` cannot size a circle to its row).

## Next

1. **Tony listens and plays.** Nobody has heard the new sound or pressed a real key in the
   real window; everything below was checked by tests, renders and screenshots only.
2. **Phone, next steps** (the spike is done; details and the list of `ui` gaps in `docs/IOS.md`):
   install on a real phone (needs it plugged in once and a provisioning profile); a phone
   layout (`draw` takes no size, so the desktop layout is cut off); audio on its own thread;
   save between launches; drag gestures, which `ui` does not deliver on iOS yet.
3. Try the editor gestures by hand and on touch: the velocity drag sits in a scroll view
   and will probably fight scrolling on the phone.

## Milestone 2: getting ideas down

4. Samples and loops: import, sync the audio files between collaborators, a sampler track.
5. Audio recording into a track, shared as a take.
6. Takes and variations on a clip.
7. Private sketch space, then publish to everyone.
8. Free note positions off the 16th grid; pitches outside A minor pentatonic; scales.
9. Pitch bend and mod wheel (`mididev` delivers them; the engine has no per-track bend).
10. Horizontal timeline scroll (`ui` only scrolls vertically; the timeline grows 8, 12, 16 bars).

## Milestone 3: phone and scripting

12. iPhone app: instrument, remote and recorder when folded; reduced editor when open.
13. PsychoScript: embed the Blood implementation; note generators and editor commands first.
14. Host a session from the desktop app (the `hub` package already has no sockets in it).

## Known problems

- About 20 ms of output buffering: Blood fills a ring that the CoreAudio callback drains.
  Rendering in the callback would cut it; needs Blood running on a foreign real-time thread.
- The server reads a closing peer's last bytes correctly, but there is no automated test
  for the socket loop itself, only for `hub`.
- Two people joining an empty server in the same instant each add a starter loop.
- `scripts/preview` screenshots need a logged-in screen and Screen Recording permission for
  the terminal that runs it. `PREVIEW_SHOTS=0` skips them.
- The preview file server is a background process; `scripts/preview` restarts it if a
  reboot stopped it.

- The demo loop costs about 22% of one core on the audio thread; most of it is the `audio`
  package's ladder filter. Cutting more changes the sound, so it needs a listener.
- Swing is stored in a reserved, always-deleted track slot (`stem.model.SETTINGS`) to avoid a
  wire format change. Anything that lists tracks must keep skipping deleted ones.
- Old and new builds cannot share a session (wire and save formats changed on 2026-12-23):
  rebuild every machine and restart the server together.
- Long-note end caps can show a 1-pixel nib at some row heights. Dragging across drum cells
  does not paint several hits.
- Presses on the top bar under the unified toolbar were checked with an AppKit hit-test
  probe, not a real click in the app.
- Cmd-Z in the track name field undoes the project, not the text. Faders have no keyboard control.
- The app's autosave (`solo.stem`) is not the server's file format; neither tool reads the other's.
- Cmd-Z in the server address field undoes the project, not the text.

## Done

- 2026-12-23: Model with convergent merge; engine (transport, loop, drums, synth);
  CoreAudio output; wire protocol; hub; server with save and restore; client session; CLI;
  desktop app (timeline, step editors, transport, connect). Verified on one machine over
  loopback with two app windows and the CLI.
- 2026-12-23: Offline render to audio (`stem-render`), preview page, and the scripts in `scripts/`.
- 2026-12-23: Visual language settled (Slate) and applied to the desktop app; `blood build` works at the repo root.
- 2026-12-23: Two Macs joined one session over the tailnet through `scripts/serve` (Tony confirmed it connects; latency and glitches while both edit not yet noted).
- 2026-12-23: Sound: five patches, new stereo drum kit, pan, reverb and delay sends, 8-bar demo loop. Not yet listened to by a person.
- 2026-12-23: App: play from the computer keyboard, always-on capture with Keep last 1/2/4 bars, autosave and restore, undo/redo, duplicate clip, arrow-key selection. Real key presses and audio not verified by a person.
- 2026-12-23: iOS spike: the desktop app's own state, update and draw run in the iOS Simulator through `scripts/ios`, connect to a server, and take taps (injected, not a real finger). Never run on a phone; audio not listened to.
- 2026-12-23: Track strip (rename, patch, gain, pan, reverb, delay), solo, nine-piece drum editor, layout that fits, timeline to 16 bars, other people's selection rings and note glow, follow, names from Tailscale, `IP:PORT` addresses.
- 2026-12-23: `mididev` (CoreMIDI input, hot-plug, tested with a virtual source), swing, velocity response, smoothed delay time, metronome in the engine, about a quarter less CPU.
- 2026-12-23: MIDI keyboards play the selected track and are captured with velocity (tested with a virtual source, no hardware); Click and Swing in the top bar; drag for note length and velocity; Keep preview pips.
- 2026-12-23: UI tightening pass: grouped top bar, shared edges for timeline and editor, spacing scale, contrast fixes, disabled and pressed states, note previews on clips, status line. Hover, pressed and focus looks not seen live.
- 2026-12-23: L2, the Ledger look (`l2-look`): black and amber restyle of the desktop screen, face with round transport buttons and a display, channel rows, perforated step grid, playhead line, key caps beside the controls that have keys, every string in `app/words.blood`, room left for the ledger column (`side_w`). Checked by tests and screenshots only; hover, pressed and real clicks not seen.
