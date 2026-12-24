# Roadmap

Top to bottom is the order to work in. To claim an item, put your branch name after it.
When it is done, move it to Done with the date. Found a problem you are not fixing now?
Add it under the milestone it blocks.

## In progress

**Milestone L: Ledger and the shared agent** (concept C in `docs/design/agent.html`; decisions
of 2026-12-23). Four branches run in parallel, then get joined.

- L1. Ledger in the model: every action by anyone is a shared, numbered line that anyone
  can undo or bring back. `l1-ledger`
- L2. The look: black and amber Console and Phosphor restyle of the existing screen, keys
  printed beside controls, all strings in `app/words.blood`. `l2-look`
- L3. `script` package: PsychoScript embedded, a `song` API whose calls become model edits. `l3-script`
  (built and tested on its branch, not merged; `docs/SCRIPT.md`). Known, for L5 to deal with:
  - No model has written a script against the API yet. The reference and the error messages
    are untried on one.
  - `run` returns the edits but not the values they replaced. An undo line needs those:
    read them from the project before committing.
  - A run sees the project as it was when it started. Edits other people make while the
    model is thinking are merged, not re-read: a script can add notes to a clip someone
    has just removed.
  - A script may write any note from A1 to G4. The step editor has rows only for A minor
    pentatonic, so the others play but cannot be seen or edited.
  - The change lines (`script/words.blood`) and every error message a script can get
    (`script/desk.blood`) are new user-facing text Tony has not read.
  - `script/music.blood` repeats limits from `app/` (bars, tempo range, pitch range, editor
    rows, default velocity). Only the drum table is checked by a test.
  - Scripts see clips that start on a bar line and are one bar long, which is all the app
    makes. Removing a clip or track leaves its notes in the project, as the app does.
  - The VM is upstream's code for Blood 0.0.19, vendored at one commit; it runs on 0.0.20
    unchanged, but a Blood bump can break it (`third_party/psychoscript/README.md`).
- L4. `llm` package: provider settings (Claude, OpenAI, OpenAI subscription, OpenAI-compatible)
  and a Claude client. `l4-llm`
- L5. Join them (unclaimed until L1 to L4 land): the ledger column and ask box in the
  window, the agent run (prompt, model call off the UI thread, script, ledger line), and a
  settings page.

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
