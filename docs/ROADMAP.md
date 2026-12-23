# Roadmap

Top to bottom is the order to work in. To claim an item, put your branch name after it.
When it is done, move it to Done with the date. Found a problem you are not fixing now?
Add it under the milestone it blocks.

## In progress

- Sound: instrument patches, drums, pan, reverb and delay sends, fuller starter song (lead agent's worktree).
- App: keyboard playing, always-on capture, autosave, undo (lead agent's worktree).

## Next: finish milestone 1, "two Macs, one loop"

2. **iOS spike.** Build the Blood static library for `ios-arm64`, host `ui.ios.Surface` in a
   minimal Xcode project, draw the app, take a touch, connect to the server. This is the
   largest unknown in the project and the phone is Tony's main device, so it comes early.
   First install needs the phone plugged into Xcode once. Record every `ui` gap found.
3. **Save the project locally** so work done alone or while disconnected survives quitting.
4. **Names from Tailscale** instead of `$USER`. Behind `scripts/serve` the server sees every
   peer as 127.0.0.1, so `tailscale whois` on the peer address will not work; the client
   would have to report its own tailnet name.
5. **Follow** another person's playhead (their position is already shown).

## Milestone 2: getting ideas down

6. Always-on capture: computer-keyboard and MIDI input into a rolling buffer; "keep that".
6a. Finish applying Slate: other people's selection rings and the glow on a note someone
   just changed (needs selections sent as presence), and 44-point synth cells.
7. Free note positions and lengths, drag to move and resize, undo, track rename and gain.
8. Samples and loops: import, sync the audio files between collaborators, a sampler track.
9. Audio recording into a track, shared as a take.
10. Takes and variations on a clip.
11. Private sketch space, then publish to everyone.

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

## Done

- 2026-12-23: Model with convergent merge; engine (transport, loop, drums, synth);
  CoreAudio output; wire protocol; hub; server with save and restore; client session; CLI;
  desktop app (timeline, step editors, transport, connect). Verified on one machine over
  loopback with two app windows and the CLI.
- 2026-12-23: Offline render to audio (`stem-render`), preview page, and the scripts in `scripts/`.
- 2026-12-23: Visual language settled (Slate) and applied to the desktop app; `blood build` works at the repo root.
- 2026-12-23: Two Macs joined one session over the tailnet through `scripts/serve` (Tony confirmed it connects; latency and glitches while both edit not yet noted).
