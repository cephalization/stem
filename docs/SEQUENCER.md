# The clip sequencer

What Tony decided on 2026-12-23, and the plan that follows from it. Read with
`docs/DECISIONS.md`. Anything marked *open* is not decided; pick the simplest thing, build it
so it can change, and list it in your hand-off.

## Decisions

- **A clip has a step count and a step size.** Steps: 1 to 64. Step size: 1/8, 1/16, 1/32,
  and the triplet sizes 1/8T and 1/16T. `PPQ` is 960, so every size is a whole number of ticks.
- **A clip is exactly as long as its steps** (count × size) and can start anywhere on the
  timeline. The timeline is no longer a grid of one-bar slots. There is no looping inside a
  clip: to repeat a pattern, duplicate the clip.
- **Kept phrases keep the player's timing.** Notes land where they were played and are drawn
  off the grid. **Quantize** is an action on a clip with a strength (50% or 100%) that moves
  note starts toward the clip's grid; it is one undoable ledger line.
- **Tools in the first pass:** shift and rotate (a step left or right, wrapping); double and
  halve (pattern twice as fast or slow; duplicate the pattern to double the clip); all 12
  notes with a scale per clip, and transpose; per-note chance and repeats.

## What follows

- One source of truth for length: a clip stores `start`, `steps` and the step size; its
  length is computed. Notes keep tick positions relative to the clip, as now.
- Two clips on one track must not sound over each other. *Open:* the rule when a move,
  resize or keep would overlap (suggested: the timeline refuses the drop and snaps to the
  nearest free spot; the model itself tolerates overlap because two people can create it at
  once, and the engine then plays the clip that starts later).
- Snapping on the timeline: clip starts snap to the bar by default and to the beat with a
  modifier; *open* whether finer is ever needed.
- Changing a clip's step count never deletes notes: notes past the end stay in the model,
  are not played, and come back if the clip grows again. Changing the step size leaves note
  ticks alone (the grid changes under them).
- Chance is 1 to 100 percent per note, 100 by default. Repeats is 1 to 4 per note, 1 by
  default: the note is retriggered evenly across its own length. Chance is decided each
  time the note comes round, on the audio thread, without allocating, and is the same for
  everyone only by coincidence (*open*: whether collaborators must hear the same dice).
- Swing: as now it bends the sixteenth grid of the whole song. *Open:* whether an off-grid
  or triplet clip should ignore swing.
- Scale per clip: a root (12) and a scale (at least chromatic, minor pentatonic, minor,
  major, dorian, mixolydian). The editor shows every pitch in range for chromatic and only
  scale pitches otherwise, never hiding a row that holds a note. New clips are A minor
  pentatonic so today's songs look the same. The home row plays the clip's scale.
- The `song` script API, the agent's prompt, the ledger words and the CLI all speak of
  "bar N of a track" today and must change to clips with a start and steps.
- Wire and save formats change again: every machine is rebuilt together.

## Work

| Branch | What |
|---|---|
| `s1-model` | Records, engine playback, pure note tools (quantize, shift, double, halve, transpose, scales), formats; the app keeps working as it is; `view.blood` split so the editor and the timeline are separate files. |
| `s2-editor` | The step editor: steps and step size controls, off-grid notes, 12 notes and scales, chance and repeats, the tools and their keys. |
| `s3-timeline` | Free clip placement: create, move, resize, duplicate, snapping, overlap; Keep with the player's timing. |
| `s4-script` | The `song` API, prompt, CLI and ledger words for the new clip model. |

## Built on `s1-model` (2026-12-23)

The foundation the other three branches share. What is marked *choice* was open above and
was settled here by the agent that built it, not by Tony: each is the simplest rule that
could be defended, and each is one function to change.

### Records (`model/records.blood`, `model/clip.blood`)

```
ClipRec { track, start, steps: u8 = 16, size: StepSize = .Sixteenth,
          scale: Scale = .MinorPentatonic, root: u8 = 9, deleted }
NoteRec { clip, pitch, vel, start, len, deleted, chance: u8 = 100, repeats: u8 = 1 }
StepSize: Eighth 480, Sixteenth 240, ThirtySecond 120, EighthTriplet 320, SixteenthTriplet 160 ticks
Scale:    Chromatic, MinorPentatonic, Minor, Major, Dorian, Mixolydian
```

A clip written with only a track and a start is what every clip was before: one bar of
sixteenths in A minor pentatonic. There is no stored length. Ask the record:

| Call | Gives |
|---|---|
| `c.count()` | steps, kept within 1 to 64 whatever came over the wire |
| `c.step()` | ticks in one step |
| `c.len()`, `c.end()` | length in ticks; the tick on the timeline where it ends |
| `c.is_plain()` | sixteen sixteenths |
| `c.key()` | root as a pitch class |
| `c.pitches(low, high)` | its scale in a range, lowest first: editor rows, home row |
| `n.odds()`, `n.strikes()` | chance 1 to 100, repeats 1 to 4, brought inside those limits |
| `size.ticks()`, `.is_triplet()`, `.finer()`, `.coarser()`, `.name()` | step sizes |
| `scale.degrees()`, `.name()` | semitones above the root; `Minor pentatonic` |
| `scale_has`, `scale_pitches`, `nearest_scale_pitch`, `scale_moved` | `model/scales.blood` |
| `root_name(root)`, `key_name(scale, root)` | `A`; `A minor pentatonic` (`model/words.blood`) |
| `p.clip_notes(clip)` | a clip's live notes with ids, by start, pitch, id |
| `p.live_clip(clip)`, `p.song_end()` | a clip not deleted on a track not deleted; where the last one ends |
| `p.heard_ends()`, `p.overlaps(clip, as_if)` | the overlap rule below; whether a clip placed so would overlap |

`STEP_SIZES` and `SCALES` list every value in the order a control should.

### Note tools (`model/tools.blood`)

Each returns the `Body` edits to make and makes none. Commit them together and they are
one ledger line and one undo. No edits back means nothing to do, or that the tool cannot
be done whole. They are in `model` and not a package of their own because they are pure
functions of a `Project` that everything which could use them already depends on.

| Call | Does |
|---|---|
| `p.set_steps_edits(clip, steps)` | 1 to 64. Touches no note. |
| `p.set_step_size_edits(clip, size)` | Note ticks stay; the grid and the length change. |
| `p.set_scale_edits(clip, scale, root)` | No note moves. |
| `p.set_chance_edits(note, chance)`, `p.set_repeats_edits(note, repeats)` | Brought inside 1 to 100 and 1 to 4. |
| `p.quantize_edits(clip, strength)` | Starts move `strength` percent of the way to the nearest step (halfway goes later). Lengths stay. A note inside the clip stays inside: one that would round to the end goes to the last step. `p.off_grid(clip)` counts what it would touch. |
| `p.shift_edits(clip, steps)` | Notes inside the clip move, wrapping at its end; they keep their offset from the grid and their length. Notes past the end stay put. |
| `p.double_speed_edits(clip)` | Starts and lengths halve. The size goes one finer; at 1/32 and 1/16T the count halves instead, rounded up. |
| `p.halve_speed_edits(clip)` | Starts and lengths double. The size goes one coarser; at 1/8 and 1/8T the count doubles instead, and nothing is done past 64. |
| `p.double_length_edits(clip, ids)`, `replica.double_length_edits(clip)` | The count doubles and each note inside the clip is copied one clip-length later. Nothing is done past 64 steps. `p.notes_inside(clip)` says how many ids it needs. |
| `p.transpose_edits(clip, semitones, low, high)` | All or nothing: if any note would leave the range, none moves. |
| `p.transpose_scale_edits(clip, degrees, low, high)` | Along the clip's scale. A note outside the scale first goes to the nearest in it (the lower of two), so 0 degrees puts every note in the scale. All or nothing. |

*Choice:* when quantize lands two notes of one pitch on the same tick, one stays and the
rest are deleted: the loudest, then the longest, then the lowest id.

*Choice:* a tool that cannot be done whole does nothing (a clip that would pass 64 steps,
a transpose that would push a note out of range). The caller sees no edits and can say so.

*Choice:* double and halve speed change the step size where they can, so the count and
the notes' places on the grid stay; only at the ends of the size range does the count change.

### Playback (`engine/arrange.blood`, `engine/player.blood`)

- A clip plays from its start to its computed end. A note that starts at or past the end
  is silent; one that runs over it is cut there.
- *Choice, overlap:* a clip is heard from its start to its own end or to the start of
  the next clip on its track, whichever comes first (`Project.heard_ends`). So the clip
  that starts later plays from its start, a note of the earlier clip ringing into it is
  cut there, and the earlier clip does not come back after the later one ends. Of clips
  that start on the same tick, the one with the lowest id is heard and the others are
  silent. The model does not prevent overlap; `Project.overlaps` is there for the
  timeline to refuse it.
- *Choice, chance:* each player throws its own dice (`Player.seed` fixes them for a
  render), so collaborators hear the same notes only by coincidence, and `stem-render`
  gives the same file each time. The throw is made when the note comes round. A note at
  100 percent throws nothing.
- Repeats: a note struck `n` times is struck at its start and at each `len / n` after,
  and the last strike ends where the note ends. The strikes follow one throw of the
  dice: all or none. On drums too, where the note's length is what they are spread
  across; a drum hit is half a sixteenth long today, so the editor will want to give a
  repeated hit a length worth dividing.
- Both run in `fire`, on the audio thread, with no allocation. The engine's allocation
  test now renders notes with chance and repeats on drums and both synths.
- *Choice, swing:* a clip on a triplet grid (1/8T, 1/16T) is not swung at all; it has no
  off-beat sixteenth to move. Every other clip swings as before, and whole: a note off
  the grid is bent with the time around it, so it stays as far ahead of or behind its
  neighbours as it was played (`engine.swings`).
- The loop and the offline render run to the end of the bar in which the last clip ends.

### Formats

- Wire protocol 3 (`stem.wire.VERSION`). A build that speaks 2 is hung up on. **Rebuild
  every machine and restart the server together.**
- The server's file is version 4 and the app's autosave version 2. Older files still
  open (server 2 and 3, autosave 1): `model/legacy.blood` holds the records of the time
  and turns each clip into sixteenths of the same length, in A minor pentatonic, and
  each note into one that plays every time, once. Tests load bytes written by the build
  before this one. The first save rewrites the file in the new version, and an older
  build cannot read that: there is no way back short of a copy of the old file.

### The app, for now

- `app/view.blood` is split. The face and the page frame stay in it, with the pieces
  everything shares (`label`, `cap`, `pill`, `round`, `lamp_toggle`, `ruler_col`,
  `fader_face`, `footer`). `app/editor.blood` draws the step editor, `app/timeline.blood`
  the timeline and the capture strip, `app/strip.blood` the selected track's strip.
- `app/state.blood` is split the same way: `app/editor_update.blood` (note presses and
  drags, cells) and `app/timeline_update.blood` (clips by track and bar, selection,
  arrows, Keep, duplicate). `State`, `Msg`, `update` and `apply` stay in `state.blood`.
  Nothing was rewritten: the functions moved, and three handlers that were inline in
  `apply` became `press_bar`, `delete_clip` and `toggle_step`.
- The timeline still has one-bar slots. A clip shows in the slot of the bar it starts in,
  whatever its length, and only the lowest id of several in one bar.
- The editor still draws sixteen sixteenths and A minor pentatonic rows. A clip that is
  not sixteen sixteenths is drawn on that grid and cannot be changed there: presses do
  nothing. Keep, duplicate and delete work on any clip.
- `script` and the CLI still speak of bars and sixteen steps; they make and read plain clips.

### Left for the next branches

- `s2-editor`: everything in "The app, for now" about the editor. `SYNTH_ROWS`,
  `key_pitch` and `editor_pitch` (`app/keys.blood`) still hard-code A minor pentatonic;
  `c.pitches(SYNTH_LOW, SYNTH_HIGH)` and `nearest_scale_pitch` replace them. `note_at`,
  `note_over` and `row_cells` assume `STEP`.
- `s3-timeline`: `clip_at`, `clip_place`, `first_free_bar`, `nearest_clip` and Keep are all
  by bar. `loop_bars` rounds the song up to a bar.
- `s4-script`: `script/music.blood` and `script/desk.blood` (`BAR`, `STEPS_PER_BAR`,
  clips found by `start == bar * BAR`), the agent's prompt, `cli`.
- The ledger tells a clip whose length changed as `Resized clip` and any other change to
  it as `Changed clip`, with the bar it starts in. The tools' own lines are in
  `app/words_ledger.blood` and name only the track.

## Built on `s4-script` (2026-12-23)

- The `song` API, its reference and the rules for addressing a clip are in `docs/SCRIPT.md`
  ("How a clip is addressed"). In short: `(track, bar)` means the clip that starts in that
  bar, `(track, { bar, beat })` the clip that starts exactly there, and a `Clip` a script
  was given is such a place.
- *Choice:* a script may not create overlap. A call that would is refused and names the
  clip in the way; copying or moving onto a clip that starts at the same place replaces it.
- *Choice:* in every line and error a clip is named by its track and the bar it starts
  in, with the beat when it is not on a bar line: `Bass bar 2`, `Bass bar 2 beat 3`,
  `Bass bar 2 beat 2.5` (`stem.script.clip_name`). The tools' lines are those of
  `app/words_ledger.blood` with the clip in place of the track.
- *Choice:* scripts read and write only the notes that start inside a clip; notes left
  past its end are carried by copies, moves and the tools, and otherwise left alone.
- `stem-cli show` lists each track's clips; `note TRACK PITCH STEP [CLIP]` counts steps
  on the clip's own grid.
