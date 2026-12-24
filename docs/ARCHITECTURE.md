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
| `llm` | The optional agent's model: provider settings (`settings.json`, owner-only, never a key), where keys come from (the environment, then a `KeyStore`), whether an agent is available and through what (this machine or the connected server), and the Claude client. Building a request and reading a response are plain functions with no network; `client.blood` sends them over Blood's `http` and `tls`. No FFI. Every string it can show is in `llm/words.blood`. |
| `keychain` | The macOS Keychain behind `llm`'s `KeyStore`. A C shim calls Security.framework's `SecItem` functions, which iOS also has. |
| `llm/ask` | `stem-ask`: one prompt to the configured model, for trying it by hand. |
| `render` | `stem-render`: a project to a WAV file with no audio device. |
| `ios` | `stem.ios`: the iPhone app. A static library that runs the desktop app's state, update and draw through `ui.ios.Surface`, plus a small UIKit host in `ios/host/`. Built by `scripts/ios`; `docs/IOS.md` has the details. |
