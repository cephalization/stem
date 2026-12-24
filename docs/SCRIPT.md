# Scripts

A person asks for a change in plain language, a model writes a short PsychoScript program,
and stem runs it against the song. This file has two parts: the reference a model is given,
and notes for whoever maintains the embedding.

The reference below is the text of `stem.script.REFERENCE`, word for word (a test fails if
the two differ). To build a prompt, use the constant; do not read this file at run time.

<!-- reference:begin -->
## Writing a script for a stem song

A script is plain JavaScript run top to bottom as a program body (PsychoScript). It changes
the song by calling the `song` functions below. It may `return` a value or `console.log` to
report something. Write the shortest script that does the job.

A script has the JavaScript language and its built-ins (Math, JSON, arrays, strings, Map)
and `song`, and nothing else: no `Date`, no `Math.random`, no network, no files, no
modules, no timers, no `async`. To vary something, compute it from the step or the bar.

The edits apply only if the script finishes without an uncaught error; otherwise nothing
changes. A `song` call that is given something wrong throws an `Error` whose message says
what was wrong and what exists instead, for example
`No track "Bas". Tracks: 1 "Drums", 2 "Bass".` Read the song before changing it when the
request depends on what is there.

### Units

- track: a track's name (case does not matter) or its number, counting from 1 at the top.
- bar: 1 to 16. A clip is exactly one bar, and a track has at most one clip in a bar.
- step: 1 to 16, the sixteenth notes of a bar. The beats are steps 1, 5, 9 and 13.
- note: on a synth track a name such as "A2", "C#3" or "Bb2" (C4 is MIDI 60), or a MIDI
  number, from A1 to G4 (33 to 67). On a drum track a piece: "Kick", "Rim", "Snare",
  "Clap", "Hat", "Low Tom", "Open Hat", "Crash", "High Tom".
- length: in steps, 1 if left out. A note must end inside its bar. Drum hits have no length.
- velocity: 1 to 127, 104 if left out.
- volume, reverb, delay, swing: 0 to 100. pan: -100 (left) to 100 (right), 0 is the centre.
- tempo: 40 to 240 BPM.
- sound: "Drums" makes a drum track; "Bass", "Keys", "Pad", "Lead" and "Pluck" are synths.

The step editor draws rows only for A minor pentatonic (A C D E G, from A1 to G4). Other
notes in range play but are not drawn, so prefer those five unless asked for others.

### Reading

```js
song.tempo()             // 120
song.swing()             // 0
song.tracks()            // [Track, ...] from the top
song.track(track)        // Track: { number, name, kind: "drums" | "synth", sound, volume,
                         //          pan, mute, reverb, delay, clips: [1, 2] }
song.clips(track)        // [1, 2, 5]: the bars that have a clip
song.notes(track, bar)   // [Note, ...] by step: { note: "A2", pitch: 45, step: 1,
                         //   length: 2, velocity: 104 }. Throws if the bar has no clip.
song.limits()            // { stepsPerBar, bars, tempo: [40, 240], notes: ["A1", "G4"],
                         //   pitch: [33, 67], editorNotes, velocity, sounds, drums }
```

### Writing

```js
song.setTempo(bpm)
song.setSwing(amount)

song.addTrack(sound, name?)                 // returns the new Track; named after its sound
song.renameTrack(track, name)
song.removeTrack(track)
song.setSound(track, sound)                 // synth tracks only
song.setVolume(track, volume)
song.setPan(track, pan)
song.setMute(track, true | false)
song.setReverb(track, amount)
song.setDelay(track, amount)

song.addClip(track, bar)                    // an empty clip. Throws if the bar has one.
song.copyClip(track, bar, toBar, toTrack?)  // replaces what is at the destination
song.moveClip(track, bar, toBar, toTrack?)  // replaces what is at the destination
song.removeClip(track, bar)

song.setNotes(track, bar, notes)            // replaces the bar's notes; makes the clip
song.addNotes(track, bar, notes)            // adds to the bar's notes; makes the clip
song.removeNotes(track, bar, which?)        // which: { note?, step? }. All notes if left out.
song.hits(track, bar, piece, steps, velocity?)  // drum hits on the steps given
song.transpose(track, bar, semitones)       // synth tracks only
song.shift(track, bar, steps)               // later (+) or earlier (-), inside the bar
```

`notes` is an array of `{ note, step, length?, velocity? }`. What `song.notes` returns can
be passed straight back to `song.setNotes` or `song.addNotes`. The note functions return
how many notes they wrote, removed or moved. A note written at the pitch and step of an
existing one replaces it.

### Examples

Four on the floor with off-beat hats in bars 1 to 4:

```js
for (let bar = 1; bar <= 4; bar++) {
  song.hits("Drums", bar, "Kick", [1, 5, 9, 13]);
  song.hits("Drums", bar, "Hat", [3, 7, 11, 15], 80);
}
```

A new bass line:

```js
const bass = song.addTrack("Bass");
song.setNotes(bass.number, 1, [
  { note: "A1", step: 1, length: 2 },
  { note: "A1", step: 4 },
  { note: "C2", step: 7, length: 2 },
  { note: "E2", step: 11, length: 2 },
  { note: "G2", step: 15 },
]);
```

Repeat bar 1 of every track through bar 4, then lift the last bar of the bass an octave:

```js
for (const t of song.tracks()) {
  if (!t.clips.includes(1)) continue;
  for (let bar = 2; bar <= 4; bar++) song.copyClip(t.number, 1, bar);
}
song.transpose("Bass", 4, 12);
```

Read, then change: make the pad quieter and wider, and thin out the hats:

```js
const pad = song.track("Pad");
song.setVolume("Pad", pad.volume - 15);
song.setReverb("Pad", 60);
for (const bar of song.clips("Drums")) {
  for (const n of song.notes("Drums", bar)) {
    if (n.note === "Hat" && n.step % 4 === 0) song.removeNotes("Drums", bar, { note: "Hat", step: n.step });
  }
}
```
<!-- reference:end -->

## For maintainers

### What runs

`stem.script.run(project, code, ctx, limits) -> Result<Run, RunError> needs { std.sys.Clock }`
in `script/run.blood` is the only entry.

- `project` is read, never changed. The run works on a copy (`Desk`, in `script/desk.blood`).
- `ctx` is `Context { client, next_seq }`: the asking replica's client id and id counter.
  New tracks, clips and notes get `Id { client, seq }` from there. After a run, set the
  replica's `next_seq` to `Run.next_seq`, then `commit` each of `Run.edits` in order.
- `Run` has `edits: Vec<stem.model.Body>`, `lines` (one plain line per call that changed
  something), `console`, `result` (the returned value as text), `next_seq`, `duration_ns`
  and `after` (the copy as the script left it, for a preview).
- `RunError` has `kind` (`Syntax`, `Limit`, `NotFound`, `BadValue`, `Script`), `message`,
  `line` when the VM knows it, `console` and `duration_ns`. A failed run returns no edits.
- It allocates and takes time. Call it from the UI or a worker thread, never the audio thread.

Try a script from a shell (`scripts/build` builds the tool):

```sh
build/stem-script run FILE.js [PROJECT.stem]   # change lines, console, returned value; saves nothing
build/stem-script bench FILE.js [RUNS]         # fastest, median and slowest whole run
build/stem-script reference                    # prints stem.script.REFERENCE
```

With no project it uses `stem.script.demo()`, the small song the tests use.

### The song as text

`stem.script.describe(project)` writes the song out for a prompt: tempo and swing, then
each track with its number, name, sound and mix, the bars that have clips, and the notes
of each bar. It is made from the same reads as `song.tracks()` and `song.notes()`, so the
numbers and units are the ones a script must use. `DESCRIBE_KEY` says how to read it and
goes in the system prompt. `stem.agent` builds the whole prompt from these.

A file of canned replies for `STEM_AGENT_STUB` (see `AGENTS.md`) looks like this: a
script in a `js` block, or one line starting with `ASK:`, separated by `---` lines.

````
```js
song.setTempo(98)
```
---
ASK: Louder, or busier?
````

### How PsychoScript is brought in

The VM is the pure-Blood implementation from https://github.com/anomalyco/psychoscript
(`blood/psychoscript`, namespace `ps`), vendored in `third_party/psychoscript/`.
`third_party/psychoscript/README.md` records the upstream commit, the licence and the two
changes made to it, and says why it is vendored rather than declared as a Git dependency.
It is a workspace member, so `blood check` covers it; its own tests were left out.

### How a call becomes an edit

1. `run` registers one host function per `song` function, named `__song_<name>`, and one
   namespace, `song` (`ps.Global.HostFn`, `ps.Global.Namespace`).
2. The VM asks `ps.Host.resolve("song", ["setTempo"])` the first time a script calls
   `song.setTempo`. `SongHost` binds it to the global `__song_setTempo`; a name not in
   `FUNCTIONS` gets an error that lists them. Because the script calls the host function
   directly, an error carries the script's own line.
3. `ps.Host.call` reaches `Booth.call`, which locks the `Desk` and runs `Desk.dispatch`.
   The `Desk` lives in a layer (`Booth.Live`) because the VM reaches its host through a
   service and a service keeps its state in a layer.
4. A write checks all its arguments first, then makes `stem.model.Body` values. Each is
   applied to the working copy with a stamp later than anything in it and pushed on `edits`,
   so later reads see it. A call that would change nothing writes nothing and reports nothing.
5. A failure is a `Wrong { kind, message }`. The script sees a thrown `Error` with that
   message and can catch it; uncaught, it ends the run.

### What keeps a script confined

- The VM package has `caps: []` and `stem.script` has `caps: []`: neither can open a file
  or a socket, whatever a script does. `ps.run_pure` runs with `ps.NoOs`.
- The run is in the VM's plan mode, where `Date` and `Math.random` throw. The clock given
  to `run` is used only to enforce `timeout_ms` and to fill `duration_ns`.
- `Limits` (defaults in `script/run.blood`): 2,000,000 VM steps, 1 s, 16 MiB of heap,
  16 KiB of console output, 20,000 edits, 64 KiB of source. The step limit is the one that
  does not depend on the machine. With the defaults the slowest hostile script tried stopped in 0.7 s.
- The edit limit cannot be caught away: once hit, the run fails even if the script catches
  the error.

### How long a run takes

Measured with `build/stem-script bench` on an Apple-silicon Mac, Blood 0.0.20, the demo
song, 500 runs. A run is everything `run` does: copy the project, start a fresh VM,
compile the script, run it, collect the edits.

| Script | Edits | Median | Fastest | Slowest |
|---|---|---|---|---|
| 5 lines: two `hits` calls in a loop over 4 bars, then `setTempo` | 27 | 0.13 ms | 0.12 ms | 1.2 ms |
| 5 lines of reads, printed as JSON | 0 | 0.13 ms | 0.12 ms | 0.8 ms |
| 11 lines rewriting 16 bars on three tracks | 772 | 0.44 ms | 0.40 ms | 1.0 ms |

The slowest figure is the first run in a process. A single run from a cold start
(`stem-script run`) took 0.3 to 1.8 ms. Nothing is cached between runs and nothing needs
to be: the model call beside it takes a thousand times longer.

### Adding or changing a `song` function

1. Add the name to `FUNCTIONS` and a branch to `Desk.dispatch` in `script/desk.blood`.
2. Put its change line in `script/words.blood`. Lines follow the Words rules in
   `docs/DESIGN.md`; Tony reads them.
3. Add it to `REFERENCE` in `script/reference.blood` and copy the text here (the test
   `the reference in docs/SCRIPT.md is the one in the package` says if you forgot).
4. Test it in `script/script_tests.blood`, including what it says when given something wrong.

### Constants copied from elsewhere

`script/music.blood` repeats limits that live in packages `script` cannot depend on: bars
per timeline, tempo range, the synth pitch range and the editor's rows (`app/`), default
velocity, and the drum pieces (`engine/drums.blood`). A test checks the drum table against
the engine. The others have no test: change them together.
