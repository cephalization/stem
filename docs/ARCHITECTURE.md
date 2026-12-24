# Architecture

One Blood workspace. The root is the desktop app package (sources in `app/`); every other folder is a package of its own.

| Package | What it is |
|---|---|
| `model` | The project (tracks, clips, notes, tempo) and the merge rules. Every edit overwrites one slot and carries a Lamport stamp; the highest stamp wins, so replicas agree whatever order edits arrive in. |
| `engine` | Flattens a project into an arrangement and renders it: transport, loop, swing, drum kit, five synth patches, pan, reverb and delay sends, limiter, metronome. Allocation-free once warm. |
| `audiodev` | CoreAudio output. A C shim owns the device; its callback reads a lock-free ring that Blood fills. |
| `mididev` | CoreMIDI input from every source, including ones plugged in later. A C shim owns the client; its receive callback pushes notes, controllers and pitch bend into a lock-free ring that Blood drains. Also the sustain-pedal logic. |
| `mididev/probe` | `midi-probe`: prints incoming MIDI for a few seconds (`blood build stem.mididev.probe.main -o build/midi-probe`). |
| `wire` | Messages and framing (4-byte length + `bind.Pack`). |
| `hub` | Server behaviour with no sockets in it: join, merge, relay, save. |
| `net` | Non-blocking framed TCP connections. |
| `server` | The hub behind a `kqueue` loop, saving to one file. |
| `client` | `Session`: one person's replica plus its connection. |
| `cli` | `stem-cli`, a scripting and test client. |
| `.` (`app/`) | `stem`, the desktop app (`ui` package): timeline, step editor, transport, connect. |
| `render` | `stem-render`: a project to a WAV file with no audio device. |
| `ios` | `stem.ios`: the iPhone app. A static library that runs the desktop app's state, update and draw through `ui.ios.Surface`, plus a small UIKit host in `ios/host/`. Built by `scripts/ios`; `docs/IOS.md` has the details. |
| `script` | `stem.script`: runs a PsychoScript program against a copy of the project and returns the `stem.model` edits it made, a plain line for each change, and the console output. No I/O. The `song` API and how it is embedded are in `docs/SCRIPT.md`. |
| `script/tool` | `stem-script`: runs or times a script file against the demo song or a saved project, and prints the `song` reference. Changes nothing. |
| `third_party/psychoscript` | The PsychoScript VM (`ps`), vendored from upstream: pure Blood, no capabilities. Its `README.md` has the commit, the licence and the two changes made. |
