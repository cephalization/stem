# Architecture

One Blood workspace. The root is the desktop app package (sources in `app/`); every other folder is a package of its own.

| Package | What it is |
|---|---|
| `model` | The project (tracks, clips, notes, tempo) and the merge rules. Every edit overwrites one slot and carries a Lamport stamp; the highest stamp wins, so replicas agree whatever order edits arrive in. |
| `engine` | Flattens a project into an arrangement and renders it: transport, loop, drum machine, analog synth. Allocation-free once warm. |
| `audiodev` | CoreAudio output. A C shim owns the device; its callback reads a lock-free ring that Blood fills. |
| `wire` | Messages and framing (4-byte length + `bind.Pack`). |
| `hub` | Server behaviour with no sockets in it: join, merge, relay, save. |
| `net` | Non-blocking framed TCP connections. |
| `server` | The hub behind a `kqueue` loop, saving to one file. |
| `client` | `Session`: one person's replica plus its connection. |
| `cli` | `stem-cli`, a scripting and test client. |
| `.` (`app/`) | `stem`, the desktop app (`ui` package): timeline, step editor, transport, connect. |
| `render` | `stem-render`: a project to a WAV file with no audio device. |
| `ios` | `stem.ios`: the iPhone app. A static library that runs the desktop app's state, update and draw through `ui.ios.Surface`, plus a small UIKit host in `ios/host/`. Built by `scripts/ios`; `docs/IOS.md` has the details. |
