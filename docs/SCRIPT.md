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
- clip: 1 to 64 steps of one step size, and exactly that long. It can start anywhere in the
  song's 64 bars and must end inside them, and clips on one track must not overlap. With
  no options a clip is 16 steps of "1/16": one bar.
- step size: "1/8", "1/16", "1/32", and the triplets "1/8T" and "1/16T". A beat is 2, 4, 8,
  3 and 6 of them, and a bar is 4 beats: 12 steps of "1/8T" are one bar.
- at: where a clip starts. A bar number, 1 to 64, is the clip that starts in that bar. Off
  the bar line it is `{ bar, beat }` with beats from 1, fractions allowed: `{ bar: 2, beat: 3 }`.
  A Clip is such an object, so one can be passed as `at`.
- step: 1 to the clip's step count, on the clip's own grid. In a bar of "1/16" the beats are
  steps 1, 5, 9 and 13. A fraction is off the grid: 5.5 is half a step after step 5.
- note: on a synth track a name such as "A2", "C#3" or "Bb2" (C4 is MIDI 60), or a MIDI
  number, from A1 to G4 (33 to 67). On a drum track a piece: "Kick", "Rim", "Snare",
  "Clap", "Hat", "Low Tom", "Open Hat", "Crash", "High Tom".
- length: in steps, fractions allowed, 1 if left out. A note is cut at its clip's end.
- velocity: 1 to 127, 104 if left out.
- chance: 1 to 100, the percent of passes on which the note plays. 100 if left out.
- repeats: 1 to 4 strikes spread evenly over the note's length. 1 if left out.
- scale: "Chromatic", "Minor pentatonic", "Minor", "Major", "Dorian", "Mixolydian". root:
  "C", "C#", "D" and so on. A new clip given neither takes the key of the clip before it
  on its track, else of the nearest clip; in an empty song that is A minor pentatonic. The
  editor shows a clip's scale as its rows; a note outside the scale still plays and is
  shown marked. Use the notes of the clip's scale unless asked for others.
- volume, reverb, delay, swing: 0 to 100. pan: -100 (left) to 100 (right), 0 is the centre.
- tempo: 40 to 240 BPM.
- sound: "Drums" makes a drum track; "Bass", "Keys", "Pad", "Lead" and "Pluck" are synths.

### Reading

```js
song.tempo()             // 120
song.swing()             // 0
song.tracks()            // [Track, ...] from the top
song.track(track)        // Track: { number, name, kind: "drums" | "synth", sound, volume,
                         //          pan, mute, reverb, delay, clips: [Clip, ...] }
song.clips(track)        // [Clip, ...] in the order they start
song.clip(track, at)     // Clip: { track: 2, bar: 1, beat: 1, steps: 16, stepSize: "1/16",
                         //   beats: 4, end: { bar: 2, beat: 1 }, scale: "Minor pentatonic",
                         //   root: "A", scaleNotes: ["A", "C", "D", "E", "G"], heard: true,
                         //   notes: 5 }. beats is its length; end is where the next clip
                         //   can start; heard is false if another clip overlaps it.
song.notes(track, at)    // [Note, ...] by step: { note: "A2", pitch: 45, step: 1, length: 2,
                         //   velocity: 104, chance: 100, repeats: 1 }
song.limits()            // { bars, beatsPerBar, steps: [1, 64], stepSizes, stepsPerBeat,
                         //   scales, roots, tempo: [40, 240], notes: ["A1", "G4"],
                         //   pitch: [33, 67], velocity, chance, repeats, sounds, drums }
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

song.addClip(track, at, options?)           // options: { steps?, stepSize?, scale?, root? }
song.setClip(track, at, options)            // changes only what is given; notes stay put
song.copyClip(track, at, to, toTrack?)      // to: a bar number or { bar, beat }
song.moveClip(track, at, to, toTrack?)
song.removeClip(track, at)

song.setNotes(track, at, notes)             // replaces the clip's notes
song.addNotes(track, at, notes)             // adds to the clip's notes
song.hits(track, at, piece, steps, options?)  // drum hits; options: a velocity, or
                                            //   { velocity?, chance?, repeats?, length? }
song.changeNotes(track, at, which, change)  // change: { velocity?, chance?, repeats?, length? }
song.removeNotes(track, at, which?)         // which: { note?, step? }; step may be a list.
                                            //   All notes if left out or null.

song.quantize(track, at, strength?)         // starts move to the grid; strength 1 to 100,
                                            //   100 if left out, 50 moves them half way
song.shift(track, at, steps)                // later (+) or earlier (-), wrapping at the end
song.transpose(track, at, semitones)        // synth tracks only
song.transposeScale(track, at, scaleSteps)  // along the clip's scale; 0 moves every note
                                            //   into the scale. Synth tracks only.
song.doubleSpeed(track, at)                 // same pattern twice as fast; the clip halves
song.halveSpeed(track, at)                  // half as fast; the clip doubles
song.doubleLength(track, at)                // twice the steps, the pattern repeated
```

`notes` is an array of `{ note, step, length?, velocity?, chance?, repeats? }`. What
`song.notes` returns can be passed straight back. A note written at the pitch and step of
an existing one replaces it.

`setNotes`, `addNotes` and `hits` make a one-bar clip of "1/16" when none starts at `at`;
for any other clip call `song.addClip` first. Every other call that takes `at` throws if
no clip starts there, and the message lists the track's clips. A call that would make two
clips overlap throws and names the clip in the way. `copyClip` and `moveClip` replace a
clip that starts exactly at `to`.

The clip functions return the Clip as it now is. The note functions and `quantize`,
`shift` and the transposes return how many notes they wrote, removed or moved.

### Examples

A drum pattern in a new clip at bar 3:

```js
song.hits("Drums", 3, "Kick", [1, 5, 9, 13]);
song.hits("Drums", 3, "Snare", [5, 13]);
song.hits("Drums", 3, "Hat", [3, 7, 11, 15], 80);
```

Make the bass busier in bar 1: echo each note two steps later, quieter.

```js
const clip = song.clip("Bass", 1);
const echoes = song.notes("Bass", 1)
  .filter(n => n.step + 2 <= clip.steps)
  .map(n => ({ note: n.note, step: n.step + 2, velocity: 70 }));
song.addNotes("Bass", 1, echoes);
```

A bar of eighth-note triplets on the pad, in D minor:

```js
song.addClip("Pad", 1, { steps: 12, stepSize: "1/8T", scale: "Minor", root: "D" });
const line = ["D3", "F3", "A3", "D4"];
song.setNotes("Pad", 1, line.map((note, i) => ({ note, step: 1 + i * 3, length: 3 })));
```

Tighten the bass in bar 1, then put a copy a fifth up after the last bass clip:

```js
song.quantize("Bass", 1);
const last = song.clips("Bass").pop();
const copy = song.copyClip("Bass", 1, last.end);
song.transpose("Bass", copy, 7);
```

Looser hats in every drum clip, with a two-stroke roll on the last step:

```js
for (const clip of song.clips("Drums")) {
  song.changeNotes("Drums", clip, { note: "Hat" }, { chance: 70 });
  song.hits("Drums", clip, "Hat", [clip.steps], { velocity: 70, repeats: 2 });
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
  something), `line` (one line for the whole run: see The lines), `told` (what each call
  did, which `line` is made from), `console`, `result` (the returned value as text),
  `next_seq`, `duration_ns` and `after` (the copy as the script left it, for a preview).
- `RunError` has `kind` (`Syntax`, `Limit`, `NotFound`, `BadValue`, `Script`), `message`,
  `line` when the VM knows it, `console` and `duration_ns`. A failed run returns no edits.
  `message` is written for the model to correct the script from and is long: `stem-cli`
  prints it and the app shows it under Show script. `RunError.words()` is the line for a
  person: `Script failed. Ask another way.`, `Script did too much. Ask for less.` for a
  limit, and the first sentence when it names something missing in few words
  (`No track "Basse". Ask another way.`).
- It allocates and takes time. Call it from the UI or a worker thread, never the audio thread.

Try a script from a shell (`scripts/build` builds the tool):

```sh
build/stem-script run FILE.js [PROJECT.stem]   # change lines, console, returned value; saves nothing
build/stem-script bench FILE.js [RUNS]         # fastest, median and slowest whole run
build/stem-script reference                    # prints stem.script.REFERENCE
```

With no project it uses `stem.script.demo()`, the small song the tests use.

### How a clip is addressed

Every clip call is `(track, at, ...)`. `at` is one of two things:

- A bar number: the clip that starts in that bar, wherever in the bar. This is all a song
  of one-bar clips ever needs, and it is what a person says ("the bass in bar 2"). If two
  clips start in the bar the call is refused and the message gives both places to pass.
- `{ bar, beat }`: the clip that starts exactly there. A `Clip` from `song.clips`,
  `song.clip` or any clip call carries `bar` and `beat`, so it is itself an `at`; that is
  the handle, and it is how a script walks every clip of a track without doing arithmetic.

Clips are not addressed by their order on the track: an index moves when a clip is added
or removed earlier in the same script, and a model that read the song a moment ago would
name the wrong clip without an error. A place is checked: no clip there throws, and the
message lists the track's clips and, when the place is inside a longer clip, which step of
that clip it is. The track always comes first and is never taken from the `Clip`, so every
call has the same shape; passing a `Clip` as the track is refused with the right form.

The three calls that write notes (`setNotes`, `addNotes`, `hits`) make a one-bar clip of
sixteenths when no clip starts at `at`, as they always have, but only where one fits.

A script cannot make two clips on a track overlap: `addClip`, `setClip`, `copyClip`,
`moveClip`, `halveSpeed` and `doubleLength` check the clip as it would be and throw, naming
the clip in the way. `copyClip` and `moveClip` replace a clip that starts exactly at the
destination. Overlap that people made is still read: such a clip has `heard: false`.

Scripts see only the notes that start inside a clip. Notes left past the end by a shorter
step count stay in the model and come back when the clip grows; `copyClip`, `moveClip` and
the tools from `model/tools.blood` carry them along.

### The song as text

`stem.script.describe(project)` writes the song out for a prompt: tempo and swing, then
each track with its number, name, sound and mix, and under it one line for each clip:
where it starts, its steps and step size if it is not 16 of 1/16, its key if it is not
A minor pentatonic (never for a drum clip), `overlapped` if it is not fully heard, and its
notes. A step or a length is written to three decimals at most, which is fine enough to
land on the tick it came from. Velocity, chance and repeats are written only where they
are not 104, 100 and 1. It is made from the same reads as `song.tracks()` and
`song.notes()`, so the numbers and units are the ones a script must use. `DESCRIBE_KEY`
says how to read it and goes in the system prompt. `stem.agent` builds the whole prompt
from these.

A file of canned replies for `STEM_AGENT_STUB` (see `AGENTS.md`) looks like this: a
script in a `js` block, or one line starting with `ASK:`, separated by `---` lines.
`scripts/stub/` has three, written against the app's demo song: `script.txt` (bass notes
in bars 3 and 4, and a tempo), `question.txt` and `triplets.txt` (a triplet clip at bar 9,
then chance and repeats on the hats).

````
```js
song.setTempo(98)
```
---
ASK: Louder, or busier?
````

### The lines

Every call that changes something writes one line (`script/words.blood`), and those are
also the lines of the app's ledger for the same action done by hand
(`app/words_ledger.blood` calls them). Change a line there and both change.

A run is one ledger line, `Run.line`, made by `summary` in `script/told.blood`:

- Lines are first put together (`told_together`). A track added or removed takes in
  everything else the run did to that track. A clip added and then given notes is the
  notes' line. Notes added, written, changed, removed or quantized in several clips are
  one line with the total and the place they share: the clip, else the track, else
  `3 tracks`.
- One line left: that line. `Added 6 notes · Bass bar 7`.
- Several: the most telling (a track added or removed, else the one with most notes,
  else the first), then how many more: `Added 16 notes · Drums · +1`. The app's open line
  lists them all.
- None: `Changed nothing`.

`setNotes` says `Added` when the clip held no notes, `Wrote` when it replaced some and
`Removed` when it was given none. The app does the same for a person's action that did
several unlike things (`ledger_line` in `app/undo.blood`).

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
   The note tools (`quantize`, `shift`, the transposes, double and halve) are the pure
   functions of `model/tools.blood`: the call checks what would stop the tool, so it can
   say why, then writes the edits the tool returns.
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
| 5 lines: two `hits` calls in a loop over 4 bars, then `setTempo` | 27 | 0.13 ms | 0.12 ms | 1.9 ms |
| 5 lines reading every clip's notes, printed as JSON | 0 | 0.15 ms | 0.13 ms | 0.5 ms |
| 11 lines rewriting 16 bars on three tracks | 875 | 0.49 ms | 0.45 ms | 0.7 ms |
| 11 lines: a triplet clip, quantize, a copy transposed along its scale, chance and repeats on the hats | 38 | 0.16 ms | 0.14 ms | 0.4 ms |

The slowest figure is the first run in a process. A single run from a cold start
(`stem-script run`) took 0.3 to 2.4 ms. Nothing is cached between runs and nothing needs
to be: the model call beside it takes a thousand times longer.

### Adding or changing a `song` function

1. Add the name to `FUNCTIONS` and a branch to `Desk.dispatch` in `script/desk.blood`.
2. Put its change line in `script/words.blood`. Lines follow the Words rules in
   `docs/DESIGN.md`; Tony reads them. A clip is named `Bass bar 2`, or `Bass bar 2 beat 3`
   when it does not start on a bar line (`clip_name`).
3. Add it to `REFERENCE` in `script/reference.blood` and copy the text here (the test
   `the reference in docs/SCRIPT.md is the one in the package` says if you forgot).
4. Test it in `script/script_tests.blood`, including what it says when given something wrong.

### Constants copied from elsewhere

`script/music.blood` repeats limits that live in packages `script` cannot depend on: the
tempo range and the synth pitch range (`app/`), default velocity, the length of a drum
hit, and the drum pieces (`engine/drums.blood`). A test checks the drum table against the
engine. The others have no test: change them together. The length of the song (`BARS`,
64), the bar, step sizes, scales, roots and the limits of steps, chance and repeats come
from `stem.model`, which `script` does depend on.
