# Architecture

One Blood workspace. The root is the desktop app package (sources in `app/`); every other folder is a package of its own.

| Package | What it is |
|---|---|
| `model` | The project (tracks, clips, notes, tempo) and the merge rules. Every edit overwrites one slot and carries a Lamport stamp; the highest stamp wins, so replicas agree whatever order edits arrive in. Also the ledger (`model/ledger.blood`): see below. |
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
| `script` | `stem.script`: runs a PsychoScript program against a copy of the project and returns the `stem.model` edits it made, a plain line for each change, and the console output. No I/O. The `song` API and how it is embedded are in `docs/SCRIPT.md`. |
| `script/tool` | `stem-script`: runs or times a script file against the demo song or a saved project, and prints the `song` reference. Changes nothing. |
| `third_party/psychoscript` | The PsychoScript VM (`ps`), vendored from upstream: pure Blood, no capabilities. Its `README.md` has the commit, the licence and the two changes made. |

## The ledger

Everything anyone does is one line that everyone sees and anyone can undo or bring back.

- A line is an `EntryRec` in `Project.ledger`, written with a `Body.Entry` edit like any
  other slot. It holds who made it, whether the agent did (and then the request, script
  and time), the text, and a `Change { before, after }` for each slot the action wrote.
- Order is by the `number` inside the line, then its id, newest first: `Project.ledger_lines()`.
  The author sets `number` to one more than the newest line they can see. Lines made at the
  same moment share a number; the list shows the later one a number higher. Order does not
  depend on stamps, so rewriting a line never moves it.
- Undo (`Project.undo_edits`) returns edits that write `before` back to each slot that still
  holds `after`, plus the line rewritten with `undone: true`. A slot someone wrote since is
  left alone. Bringing back (`redo_edits`) is the mirror. Undoing adds no line: the line
  itself shows as undone, with who did it in `undone_by`.
- The ledger keeps the 200 lines with the highest keys it has ever been shown
  (`LEDGER_MOST`, `admit_entry`), which every replica works out the same way.
- The app writes the line at the end of `update` from the edits the message made
  (`record` in `app/state.blood`). `record_agent_run` does the same for the agent.
  `ledger_rows` is what a view draws. `History` in `app/undo.blood` only remembers which
  lines were made here, for Cmd-Z. All the text is in `app/words_ledger.blood`.
- The server's file is version 3. A version 2 file (no ledger) still loads.
