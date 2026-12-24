# Architecture

One Blood workspace. The root is the desktop app package (sources in `app/`); every other folder is a package of its own.

| Package | What it is |
|---|---|
| `model` | The project (tracks, clips, notes, tempo) and the merge rules. Every edit overwrites one slot and carries a Lamport stamp; the highest stamp wins, so replicas agree whatever order edits arrive in. A clip is a start, a step count and a step size, with a scale; its length is computed (`model/clip.blood`, `model/scales.blood`). The note tools (`model/tools.blood`: quantize, shift, double, halve, transpose) return edits and make none. `model/legacy.blood` reads edits saved before clips had steps. Also the ledger (`model/ledger.blood`): see below. `docs/SEQUENCER.md` lists the calls. |
| `engine` | Flattens a project into an arrangement and renders it: transport, loop, swing, clips of any start and length (where two overlap on a track the later one plays), per-note chance and repeats, drum kit, five synth patches, pan, reverb and delay sends, limiter, metronome. Allocation-free once warm. |
| `audiodev` | CoreAudio output. A C shim owns the device; its callback reads a lock-free ring that Blood fills. |
| `mididev` | CoreMIDI input from every source, including ones plugged in later. A C shim owns the client; its receive callback pushes notes, controllers and pitch bend into a lock-free ring that Blood drains. Also the sustain-pedal logic. |
| `mididev/probe` | `midi-probe`: prints incoming MIDI for a few seconds (`blood build stem.mididev.probe.main -o build/midi-probe`). |
| `wire` | Messages and framing (4-byte length + `bind.Pack`), the protocol version, and the messages for the server's model. |
| `hub` | Server behaviour with no sockets in it: join, merge, relay, save. It also says which model the server offers and decides which model requests to accept; it queues them and never makes a call. |
| `net` | Non-blocking framed TCP connections. |
| `server` | The hub behind a `kqueue` loop, saving to one file. `server/model.blood` makes the model calls the hub accepted, on worker threads, with the server's own key. |
| `client` | `Session`: one person's replica plus its connection, the model the server offers, and asking it. |
| `cli` | `stem-cli`, a scripting and test client. `ask`, `ledger`, `undo` and `redo` run the agent and the ledger without the window. |
| `.` (`app/`) | `stem`, the desktop app (`ui` package). `state.blood` holds `State`, `Msg` and `update`; `view.blood` the face, the page frame and the pieces every pane shares. The timeline is `timeline.blood` (drawing) and `timeline_update.blood` (what its messages do); the step editor is `editor.blood` and `editor_update.blood`; the selected track's strip is `strip.blood`. Also the ledger column and ask box (`side.blood`) and the settings page (`settings.blood`). `show.blood` is `STEM_SHOW`, which drives the app for screenshots. |
| `llm` | The optional agent's model: provider settings (`settings.json`, owner-only, never a key), where keys come from (the environment, then a `KeyStore`), whether an agent is available and through what (this machine or the connected server), and the Claude client. Building a request and reading a response are plain functions with no network; `client.blood` sends them over Blood's `http` and `tls`. No FFI. Every string it can show is in `llm/words.blood`. |
| `keychain` | The macOS Keychain behind `llm`'s `KeyStore`. A C shim calls Security.framework's `SecItem` functions, which iOS also has. |
| `llm/ask` | `stem-ask`: one prompt to the configured model, for trying it by hand. |
| `render` | `stem-render`: a project to a WAV file with no audio device. |
| `ios` | `stem.ios`: the iPhone app. A static library that runs the desktop app's state, update and draw through `ui.ios.Surface`, plus a small UIKit host in `ios/host/`. Built by `scripts/ios`; `docs/IOS.md` has the details. |
| `script` | `stem.script`: runs a PsychoScript program against a copy of the project and returns the `stem.model` edits it made, a plain line for each change, and the console output. No I/O. The `song` API and how it is embedded are in `docs/SCRIPT.md`. |
| `agent` | `stem.agent`: what happens between a request and its edits. It builds the prompt (the rules, how a song is written out, the `song` reference; then the song, where the person is looking and the request), reads the reply as a script, a question or neither, runs the script, and sends a failure back to the model once. No I/O and no dependency on `llm`: the caller makes the model calls (`Job` in `agent/job.blood`), so tests play the model. |
| `script/tool` | `stem-script`: runs or times a script file against the demo song or a saved project, and prints the `song` reference. Changes nothing. |
| `third_party/psychoscript` | The PsychoScript VM (`ps`), vendored from upstream: pure Blood, no capabilities. Its `README.md` has the commit, the licence and the two changes made. |

## A request to the agent

A person types plain language; the project's shared agent writes a script and runs it.

1. **Ask.** `Msg.AgentAsk { text }` reaches `agent_ask` in `app/agent.blood`. It asks
   `stem.llm.availability` for a route: the connected server's model when the server
   offers one and the person has "use the server's model" on (the default), else this
   machine's provider if it has a key (the environment, then the Keychain). With neither
   there is no agent: `agent_ready` is false and nothing is asked.
2. **Prompt.** `stem.agent.Job.new` builds the system prompt, which never varies and so can
   be cached by the provider, and one message with the song as text
   (`stem.script.describe`), the track and bar the person has selected, their name and the
   request.
3. **Model call**, off the UI thread, by the route:
   - *Server*: `Session.ask_model` sends `Up.Model { id, ask }`. `stem.hub` refuses it
     (`NoModel`, `Busy`: one request per client at a time, `TooLarge`) or queues a `Call`.
     The server's loop moves calls to a `Bench` behind a mutex; three worker threads take
     them, call `stem.llm.complete_with` with the key from the server's own environment,
     and leave the answers on the bench. The loop collects them (it wakes every 20 ms
     while a call is out, every second otherwise) and `Hub.on_answer` sends `Down.Said`
     or `Down.Refused` to the client that asked and nobody else. The loop never waits on
     a model, so other people's edits flow as before. The key is never sent, saved or
     logged; an error crosses the wire as its `Error.words()` text only.
   - *This machine*: `update` leaves a `Chore.Call`. `agent_out` (in `main.blood`'s loop,
     where the environment and the Keychain can be read) adds the settings and the key
     and puts it on the `AgentDesk`. The `agent_loop` thread makes the call and leaves
     the reply; `agent_in` hands it to `update` on the next tick as `Msg.AgentAnswer`.
4. **Script.** `agent_answer` gives the reply to `Job.take`, which runs the script with
   `stem.script.run` against the song as it is at that moment, not as it was when asked.
   A script that fails (syntax, something not found, a bad value, a limit), or a reply
   that is no script, is sent back to the model once with the error; step 3 repeats.
5. **Ledger.** The edits are committed and `record_agent_run` writes one line with the
   request, the script, the time and every slot's before and after, in the same `update`
   as the script ran, so nothing comes between a script and its edits. The line is
   selected. A run that changes nothing gets a line too (`Changed nothing`), and so does
   a question from the agent (`Asked · Louder, or busier?`, also in `State.agent.question`).
   A failure writes no line: its words are in `State.agent.error`.

What a script cannot allow for: the model read the song as it was when asked. If someone
changes the song while the model thinks, the script still runs against the newer song (and
is told by an error if what it names has gone), but notes it wrote out by hand come from
the older one. The prompt tells the model to read in the script what the request depends on.

A server tells each client which model it offers in `Down.Offer`, after `Welcome` and
whenever it changes; `Session.offer` holds it. `stem.wire.VERSION` is sent in `Hello`, and
a server hangs up on a build that speaks another: rebuild every machine together. It is 3
since clips were given steps.

`STEM_AGENT_STUB` (`llm/stub.blood`) replaces a machine's own model call with canned
replies, for development; `AGENTS.md` says how it is kept from passing for a provider.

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
- The server's file is version 4 (clips with steps). Version 3 (the ledger) and version 2
  (no ledger) files still load, through `model/legacy.blood`, and are saved as 4.
