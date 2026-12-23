# Roadmap

Top to bottom is the order to work in. To claim an item, put your branch name after it.
When it is done, move it to Done with the date. Found a problem you are not fixing now?
Add it under the milestone it blocks.

## In progress

(nothing claimed)

## Next: finish milestone 1, "two Macs, one loop"

2. **Phone, next steps** (the spike is done; details and the list of `ui` gaps in `docs/IOS.md`):
   install on a real phone (needs it plugged in once and a provisioning profile); a phone
   layout (`draw` takes no size, so the desktop layout is cut off); audio on its own thread;
   save between launches; drag gestures, which `ui` does not deliver on iOS yet.
4. **Names from Tailscale** instead of `$USER`. Behind `scripts/serve` the server sees every
   peer as 127.0.0.1, so `tailscale whois` on the peer address will not work; the client
   would have to report its own tailnet name.
5. **Follow** another person's playhead (their position is already shown).

## Milestone 2: getting ideas down

6. MIDI input into the capture buffer (computer keyboard is done). Velocity is fixed at 104.
6b. Track controls in the app: choose a patch, gain, pan, reverb and delay sends, rename.
6c. The synth editor is taller than the window; scroll it or shrink rows. Timeline is fixed at 8 bars.
6a. Finish applying Slate: other people's selection rings and the glow on a note someone
   just changed (needs selections sent as presence), and 44-point synth cells.
7. Free note positions and lengths, drag to move and resize.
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

- A tempo change moves the delay time abruptly and can glitch ringing echoes. No swing yet.
- The demo loop costs about a quarter of one core on the audio thread (analog synth voices).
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
