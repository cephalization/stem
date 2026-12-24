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
