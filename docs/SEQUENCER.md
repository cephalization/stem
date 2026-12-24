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
  scale pitches otherwise, never hiding a row that holds a note. A new clip takes the
  key of the clips around it, and A minor pentatonic in an empty song (the rule is under
  `s6-song-finish` below). The home row plays the clip's scale.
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
| `key_brief(scale, root)` | `A min pent`: the key in the width of the face's display |
| `p.key_near(track, tick)`, `p.in_key(rec)` | the key a new clip there takes; a record given it (see `s6-song-finish`) |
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

## Built on `s3-timeline` (2026-12-23)

Code: `app/timeline.blood` (drawing), `app/timeline_update.blood` (everything a pointer or
key does to a clip, and Keep), `app/capture.blood` (what was played), tests in
`app/timeline_tests.blood`. Steps for screenshots are in `app/show.blood`.

**Drawing.** A lane is one strip per track, ruled at each bar and, when a beat is at least
`BEAT_MIN` wide, at each beat. A clip is a rectangle from its start to its end with its
notes ticked where they start. `ui` has no free positioning, so the lane is a `stack` and
each clip is a row of it that begins with a spacer as wide as the clip is far along. The
lane starts `LANE_LEAD` (4) inside the track head and every clip is drawn `CLIP_TRIM` (4)
short at the right, so a selection ring never lies over a neighbour.

- *Choice:* the part of a clip that is not heard (`Project.heard_ends`) is a thin strip at
  `UNHEARD` strength along the top of the lane, from where the later clip starts to the
  clip's true end. Notes there are not ticked.
- *Choice:* the song may be 64 bars (`SONG_BARS`). The timeline shows 8, 12 or 16 bars,
  whichever leaves room after the last clip; past 16 it is paged, 16 bars a page, with
  `‹` `›` and `Bars 17–32` above the ruler. Selecting a clip turns to its page. There is
  no zoom. `stem.script.BARS` is still 16: a script cannot yet place a clip past bar 16.

**Pointer.** One `on_input` handler per lane turns the pointer into a tick and sends
`Msg.Lane`; `update` decides what was pressed.

- A press on an empty place makes a clip there when let go: sixteen sixteenths, or fewer
  if another clip starts sooner. It starts on the bar line at or before the pointer, or on
  the beat with Shift; if a clip already covers that, straight after it.
- A press on a clip selects and opens it. Dragging it moves it; dragging its last
  `CLIP_GRIP` (16 points) changes its step count on its own step size.
- A move snaps to the bar, or the beat with Shift held (read at each pointer event, so it
  can be pressed mid-drag). Dragged over another lane, it goes to that track if it is the
  same kind (drums or synth) and has room, else it stays on its own.
- *Choice:* a clip never lands on another. A move settles on the nearest free place on
  the snap grid, the earlier one on a tie. A resize grows only as far as the next clip.
- While held, the clip is drawn where it will land and a dim shape marks where it was.
  Nothing is written until it is let go, so other people see only the result. The drag is
  `State.clip_drag`; any other message ends it without writing.
- Each move or resize is one ledger line: `Moved clip · Bass bar 1 to bar 5`,
  `Moved clip · Bass bar 8 to Pad bar 9`, `Set 32 steps · Bass bar 1` (the script
  package's lines, `stem.script.line_clip_moved` and `line_steps`).

**Keys** (`timeline_key`; all act on the selected clip).

| Key | Does |
|---|---|
| ← → ↑ ↓ | Select the previous or next clip of the track; the nearest clip on the track above or below |
| ⌘← ⌘→ | Move a bar; past a clip in the way to the next free place |
| ⇧⌘← ⇧⌘→ | Move a beat |
| ⌘↑ ⌘↓ | Move to the next track of its kind, at the nearest free place |
| ⌥⌘← ⌥⌘→ | One step shorter, longer |
| ⇧⌥⌘← ⇧⌥⌘→ | Four steps shorter, longer |
| ⌘D | Duplicate: straight after itself, else after the first later clip that leaves room |
| ⌘⌫ | Delete |

Option alone with the arrows is the editor's (`s2-editor`), which is why these use ⌘.
The editor's `[` `]` also change the step count; one of the two could go.

**Keep.** Notes keep the time and length they were played with; nothing is quantized. A
kept clip is sixteenths and starts on a bar line; Keep 1, 2, 4 bars are 16, 32, 64 steps.

- Which bar a note is in: the bar of its nearest sixteenth, so a note a little ahead of a
  downbeat belongs to the bar it leads into. It keeps its true position if that is inside
  the kept bars, else it sits on the downbeat. A note is at least `KEEP_LEN_LEAST` (60
  ticks) long; a drum hit is half a sixteenth.
- Stopped: time starts at the first note after a silence. The phrase goes into the open
  clip, from its start, if that clip is on the selected track and at least as long as what
  is kept. Otherwise it is one new clip at the first free place at or after the open
  clip's bar (bar 1 if none is open).
- Playing: notes land where they were heard. If those bars are free, they are one new
  clip there. If not, each note goes into the clip that sounds where it was played, and a
  bar with no clip gets a new one-bar clip (shorter if another clip starts sooner).
  *This differs from "the next free place":* overdubbing a loop would otherwise put the
  phrase somewhere it was not played.
- A clip with no notes counts as free and is deleted by the clip that takes its place.
- Status and ledger line: `Kept 4 notes · Bass bar 2`. `Nothing played on Bass`.
  `No room on Bass. Delete a clip.`
- The loop is `Project.song_end` rounded up to a bar, as before; a longer song is heard
  as soon as the clip is made.

**Not done.**

- Touch has no Shift: on the phone a drag snaps to the bar only. There is no snap control.
- A lane takes a touch drag, so the track list scrolls only by its heads.
- No hover look per clip and no resize cursor: the lane is one node.
- The starter and demo songs are still one-bar clips.
- Only tests and `STEM_SHOW` screenshots have driven this. No real click, drag or key, not
  on two machines, and nobody has listened to a kept phrase.


## Built on `s2-editor` (2026-12-23)

The step editor for any clip. Code: `app/editor.blood` (drawing), `app/editor_bar.blood`
(the tabs and their controls), `app/editor_update.blood` (what they do), `app/keys.blood`
(home row and the editor's keys), tests in `app/editor_tests.blood`. Layout, keys and
tokens: `docs/DESIGN.md`.

**The pane.** Top to bottom: the clip's row (its name as the ledger names it, `BASS BAR 2
BEAT 3`; Duplicate; six tabs; Delete clip), what the lit tab shows, the beat ruler, the
grid, the status line. One tab shows at a time, and pressing the lit tab folds its row
away. Track is the strip that was always there (name, sound, faders, Delete track) and is
what shows first. Nothing but a press on a tab changes the tab. In a window shorter than
`ED_FOLD_H` (800 points) the row starts folded, until a tab is pressed (`ed_shows`).

| Tab | Controls | Keys |
|---|---|---|
| Grid | Steps − value +, four counts (8 16 32 64; 6 12 24 48 for triplets); Size 1/8 1/16 1/32 1/8T 1/16T | ⌥⌘← ⌥⌘→ (⇧: four), the timeline's; ⌥⌘↓ ⌥⌘↑ the size before, after |
| Key (synth) | Root − +, Scale ‹ ›, Octave readout | Z X |
| Move | Shift Left Right; Transpose Down Up; Octave Down Up | ⌥← ⌥→; ⌥↓ ⌥↑; ⇧⌥↓ ⇧⌥↑ |
| Time | Halve speed, Double speed; Double clip; Quantize 50% 100% | ⌘[ ⌘]; ⇧⌘D; ⇧⌘U ⌘U |
| Notes | Chance − value +; Repeats 1 2 3 4; Select all, Delete | - =; 1 2 3 4; ⌘A, ⌫ |

Every key works whatever tab shows. Also: `,` and `.` select the note before and after
the selected one (and turn to its page), ⇧← ⇧→ turn the page of steps, esc lets go of the
selected notes before it does anything else.

**Rules chosen.**

- Step count: the one rule is the timeline's `stretch`. A clip grows only as far as the
  next clip on its track. Step size, Halve speed and Double clip do nothing (and are off)
  when the clip would then lie over another or pass the song's end (`ed_fits`).
- Columns: one per step. Under 16 steps the cells keep the width 16 would have and the
  grid stops short. Past 16 they narrow, to `CELL_MIN` (18 points; the hole is 12 points
  from 22 down). Past that the grid is paged by whole bars (whole beats in a narrow pane):
  beside the ledger in the default window 32 steps fit, so 64 steps are two pages. ‹ and ›
  with `33–64 of 64` stand in the ruler's gutter.
- Beats: the ruler numbers beats within the bar, the bar's first in ink; holes are shaded
  by beat. A beat is 2 eighths, 4 sixteenths, 8 thirty-seconds, 3 eighth triplets, 6
  sixteenth triplets.
- Notes past the end of a shortened clip are not drawn. The status line says
  `3 notes past end`. Lengthening the clip brings them back.
- Off the grid: a note belongs to the step nearest its start (`note_head`), half way going
  later, and covers the cells it would if it started there (`note_last`): a step-long
  note played late is one hole, not two. It is drawn as that shape moved left or right by
  the same share of a cell as it is off by of a step (`off_shift`; at least 2 points, and
  in narrow cells no further than the next hole), over the empty hole of its step and a
  line down that hole's middle. A press on its cell finds it: a press removes it, a drag
  sets length or velocity and leaves its timing. A press on an empty hole makes a note on
  the grid. Quantize is off when `off_grid` is 0.
- Rows: the clip's scale between A1 and G4, plus any other pitch that holds a note (its
  name faint, with `Outside scale`); the root's rows in ink. More than 15 rows (seven-note
  scales and Chromatic) open folded: rows above the highest note plus two semitones are
  left out and `Higher notes` at the top brings back an octave at a time. With no notes
  the fold is at the home row's top key, and Z and X refold a folded grid to the keys.
  The rest scrolls. Drums keep the kit's nine rows.
- Home row: the clip's scale upward from its root in the octave Z and X choose
  (`clip_key_pitch`). With no clip open it is the key a new clip there would take (see
  `s6-song-finish` below). A played note is put on the open clip's scale by `clip_pitch`.
- Selected notes: a press on a row's name selects that row's notes, a press on a step in
  the ruler that step's, and again lets go. A note just made or dragged is the selection.
  With Shift held, on any tab, a press in the grid selects a note or lets go of it and
  changes nothing; dragged, it adds every note in the cells it crosses (any cell of a long
  note counts), which are tinted while it is held. While the Notes tab shows, every press
  in the grid is such a press: without Shift a drag selects only what it crosses and a
  press on an empty hole lets go of all. That is the way by touch, which has no Shift.
- Chance: tens, and 1 below 10. A note under 100% is an outlined hole filled from the
  bottom as far as its chance. Repeats: a mark under the hole for each strike.
- Selected notes that differ: Chance reads `Mixed`, and each Repeats count that some
  selected note has is lit. Minus goes a notch down from the lowest chance and plus a
  notch up from the highest, and either sets every selected note to that; a Repeats pill
  sets them all.
- Step size keys: ⌥⌘↑ is the next size along the row of sizes and ⌥⌘↓ the one before,
  passing any the clip has no room for.
- A drum hit is half a step long, too short to hear struck twice. Setting repeats above 1
  on a hit shorter than a step makes it one step long; back at 1, a hit exactly a step
  long goes back to half a step.
- Ledger lines are the script package's for the same action (`app/words_ledger.blood`
  calls `stem.script.line_*`), naming the clip: `Shifted right 1 step · Bass bar 1`,
  `Set 20 steps · Bass bar 1`, `Set step size to 1/8T · Bass bar 1`, `Set key to D major ·
  Bass bar 1`. Chance and repeats say what was set and on how many notes:
  `Set chance to 50% · 2 notes · Bass bar 1`, `Set repeats to 3 · 1 note · Bass bar 1`
  (`stem.script.line_chance`, `line_repeats`), which is also what `song.changeNotes`
  writes when chance alone or repeats alone is what it sets; anything more is still
  `Changed 2 notes`. A test runs each tool both ways and compares the lines.

**Not done.**

- The page keys (⇧← ⇧→), `,` `.` and esc are not printed, and nothing says that Shift
  selects.
- A press that selects cannot scroll the grid: a drag reaches only the rows in view.
- A note off the grid has no hover look, and a note whose first cell is on an earlier
  page is drawn on the grid on the pages after.
- With the tab's row showing, 900 by 700 still has five or six rows, four when the clip
  is paged (the page buttons make the ruler 44 points tall).
- The grid cannot be scrolled to a note: `ui` has no call for it. Folding is what puts
  the notes in view when a clip opens.
- Deleting selected notes writes the ledger's own line (`Removed 2 notes`), not a tool's.
- Presets do not show which counts would not fit before the next clip; the press grows
  the clip as far as it can.
- Only tests and `STEM_SHOW` screenshots have driven this: no real click or key, nothing
  listened to, not on two machines, not on the phone (it links).

## Built on `s6-song-finish` (2026-12-24)

What S1 to S4 left unjoined, joined. No record and no wire message changed.

**A new clip's key.** `Project.key_near(track, tick)` (`model/clip.blood`) is the one rule,
and `Project.in_key(rec)` gives a new clip record that key:

1. the clip on that track that starts latest at or before `tick`;
2. else the first clip after it on that track;
3. else the nearest clip on any track (the earlier one on a tie);
4. else A minor pentatonic.

A drum track's clips have no key and are never the source. Everything that makes a clip
for a person goes through it: a press on a lane and the older press on a bar, a new
track's first clip, each clip Keep makes (`new_clip` in `app/timeline_update.blood`), and
a script's `addClip`, `setNotes`, `addNotes` and `hits` when they make a clip with no
`scale` or `root` (`script/desk.blood`). Duplicate copies its clip's key, as before.

**The face's Key.** `key_here(s)`: the open clip's key; with a drum clip or none open,
`key_near` at the playhead on the selected track. That is also the key the home row plays
with no clip open (`play_pitch`), so the display says what the keys will do. The names
are `stem.model.key_brief`: `A min pent`, `D major`, `F# dorian`, `G mixo`, `C chrom`.
The readout is `READ_KEY` wide, which holds the longest of them.

**Keep keeps the pitch.** A kept note has the pitch that sounded, folded by octaves into
the editor's range (`kept_pitch`). It used to be pulled to a row of A minor pentatonic,
which moved notes played on the home row of a clip in any other key.

**One length for the song.** `stem.model.SONG_BARS` (64), `BAR` and `BEATS_PER_BAR` are in
`model/records.blood`; the app's `SONG_BARS` and `stem.script.BARS` are that number. A
script's clip must end inside the song, as a person's must.

**The demo song** (`Session.add_demo`, `client/starter.blood`) is the same eight bars and
the same pitches, in clips that show what a clip can be: drums in two bars, a bar, half a
bar and a fill from beat 3 on a triplet grid (1/8T, then 1/16T); bass in two-bar phrases;
the pad in four bars of eighths in A minor; the pluck a bar at a time. Ghost hats, a
pickup kick, a passing bass note and a pluck pickup have a chance; a hat before each fill
and the bass note that ends each half are struck more than once. `render_tests` holds its
shape. `add_starter` (two one-bar clips, `stem-cli starter`) is left plain on purpose:
most tests start from it and count its steps.

**Not done.**

- Nobody has listened to the new demo. Its chance and repeats were chosen on paper.
- `stem.script.demo()`, the song the script tests and `stem-script` run against, is still
  one-bar clips: forty tests address it by bar.
- The key rule does not look at notes: a chromatic clip full of D major is `C chrom`.

