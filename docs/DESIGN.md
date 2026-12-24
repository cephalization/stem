# Visual language

Mockups: `docs/design/index.html`, published by `scripts/preview` at `/stem/design/`.
Four exploratory looks far from Slate (Console, Phosphor, Blocks, Night) are in
`docs/design/directions.html`; none is chosen or built.
Tony picked a cross of Console and Phosphor with a shared agent; three concepts for it are in
`docs/design/agent.html`. One will be chosen and built, and this document rewritten for it.

## Settled (2026-12-23)

- **Character: calm, modern, native.** Soft dark surfaces, restrained accent, generous
  spacing, system type. Quiet enough that the music's colour is what you notice.
- **Dark only.** One theme to design and test.
- **Colour has two jobs and they never mix.**
  - A *track* colour fills that track's clips and notes.
  - A *person* colour is only ever an outline or a thin mark: their selection ring, cursor,
    playhead, name tag, and a brief glow on something they just changed. Your own ring is
    the text colour, so other people's colours always mean "someone else".
  - The accent colour is for the primary action on a screen (Play, capture) and nothing else.
- **One touch-sized system.** Every control is at least 44 by 44 points on every device.
  The Mac shows more of the same components; it does not get smaller ones.
- **Semantic colours** (connected, error, recording) are separate from track, person and accent.

## Direction: Slate (chosen 2026-12-23, "for now")

Warm charcoal, squarer shapes, monospaced numbers. The source of truth is
`app/theme.blood`; this table is for reading.

| Token | Value | Use |
|---|---|---|
| `BG` | `#1a1917` | Window, the timeline's ground |
| `SURFACE` | `#23211e` | The editor pane, empty slots inside the loop |
| `RAISED` | `#2e2b27` | Buttons, clip bodies, empty cells |
| `LINE` | `#3c3832` | Hairlines, a fader's fill, the chosen chip |
| `TEXT` | `#ece8e1` | Text; your own selection ring and playhead; a toggle that is on |
| `MUTED` | `#a8a195` | Secondary text |
| `FAINT` | `#7d776d` | Marks that recede: bar numbers past the loop, a lamp that is off |
| `ACCENT` | `#e3c27a` | The primary action only |
| `OK` / `BAD` | `#8fb573` / `#cf6f66` | Connected; muted, deleting |
| `CELL_ALT` / `SLOT_FAR` | `#282622` / `#1e1d1a` | Empty cells of beats 2 and 4; empty slots past the loop |
| `TRACK_HUES` | `#d98e4a #6aa9a8 #b28bc4 #8fb573 #cf6f66 #c9b458` | Track fills, chosen from the track's id |
| `PERSON_HUES` | `#f4a7b9 #a9dcf5 #c6e59a #c9b8ff` | Other people's outlines and marks. None may sit near `ACCENT` gold, or a person reads as the primary action |
| `SP4` … `SP32` | 4, 8, 12, 16, 24, 32 | The spacing scale (see below) |
| `RADIUS` | 5 | Corners (3 for step cells) |
| `GAP` | 3 | Between cells, clips and rows of the two grids |
| `TOUCH` | 44 | Smallest side of anything pressed |
| `EDGE` / `INSET` | 16 / 8 | Window gutter; where ink starts inside something at the gutter |
| `TRAFFIC_W` | 84 | Room the top bar leaves for the window's buttons |
| `HEAD_W` / `LABEL_W` | 196 / 84 | Track header and editor row label; the label in a window under `NARROW_W` (600) |
| `DOT` / `LAMP` / `RING` / `STRIPE` / `MINI_H` | 10 / 8 / 2 / 4 / 8 | Track square; lamps; rings and marks; clip stripe; clip picture |
| `DISABLED` / `HOVER` / `PRESSED` / `NOW` | 0.45 / 0.08 / 0.16 / 0.28 | State strengths (see below) |
| Faces | system; system medium (slot 1) for a title; Menlo (slot 16) for numbers | Tempo, position, bar and beat numbers, note names, counts |

Shapes:

- **Clip:** a `RAISED` body with a 4-point stripe of its track's colour on top, and along
  its foot a picture of its notes: a tick of the track's colour for each sixteenth that
  starts one. A full arrangement stays calm; note colour carries the editor.
- **Empty slot:** `SURFACE` inside the loop, `SLOT_FAR` past its end, where the bar numbers
  are `FAINT` too.
- **Note:** a cell filled with the track's colour.
- **Selection:** a 2-point ring. Yours is `TEXT`; anyone else's is their person colour.
- **Selected track:** its name sits on a `RAISED` fill.
- **Capture lamp:** `FAINT` when empty, `TEXT` when it holds notes; Keep turns `ACCENT` when there is something to keep.
- **Person:** a pill outlined in their colour, never filled.

- **Chip** (patch chooser): the chosen one is a `LINE` fill with `TEXT` ink. Solo on is a
  `TEXT` fill with `BG` ink.
- **Fader:** level drawn in `LINE` on a `RAISED` body with a 2-point `MUTED` line along its
  foot (the fill is too soft to read alone), label left, value right in the mono face.
- **Tempo:** one `RAISED` body holding minus, the number and plus.
- **Delete:** an outlined button with `MUTED` text that fills `BAD` under the pointer.
- **Rulers:** bar numbers over the timeline, beat numbers over the editor, both tiny mono.
  A playhead is a 2-point mark under its number: `TEXT` for yours, a person's colour for theirs.
- **Status line:** the bottom line of the window. Hints on the left, a lamp (`OK` when
  connected) and the status on the right, all `MUTED` small text. It is not a control.
- **Someone else's selection:** a 2-point ring in their colour with their name as a small
  tag; a note they just changed gets an outline in their colour that fades in about 1.5 s.

- **Note velocity** is the strength of the fill, down to `VEL_FAINT` (0.4) for the softest.
  A long note is one bar across its cells. Drag sideways for length, up or down for velocity.
- **Keep preview:** 16 pips for the sixteenths of the last bar that hold notes.

Type sizes are tokens too: `TYPE` 14, `TYPE_SMALL` 12, `TYPE_TINY` 11, `TYPE_BIG` 17.

## Layout and spacing

**Scale.** Every gap and padding is `SP4`, `SP8`, `SP12`, `SP16`, `SP24` or `SP32`: 4 between
the parts of one control, 8 between controls of a group and between the window's sections,
12 inside a control (a button's side padding), 16 at the window's edge, 24 between groups.
The one size off the scale is `GAP` (3), between cells, clips and rows: at 4, fifteen synth
rows no longer fit under four tracks in the window as it opens.

**Edges.** Everything starts at `EDGE` (x = 16) and ends at `EDGE` from the right. Ink
inside something that starts at the edge (track squares, row labels, "Bar 1", the status
line) starts at `EDGE + INSET` (x = 24). Bar 1 and step 1 both start at
`EDGE + HEAD_W + GAP` (x = 215) and the last bar and step 16 both end at the right edge, so
with 8 bars shown a bar is exactly two steps wide and with 12 or 16 a beat is three or four
bars. `app_tests` has a test for this. The editor pane runs the full width of the window;
only its contents are inset.

**Top bar.** Left to right: transport (Play, Click, position), tempo (the stepper, Swing),
history (Undo, Redo), flexible space, people, the server field and Connect. 8 inside a
group, 24 between groups (16 when the window is only just wide enough). Play, the position
and the tempo have fixed widths, so nothing moves when they change. The bar is one row
from `TOP_W` (940) plus the width of the people's pills; under that, people and the
connection take a second row.

**Rows, top to bottom.** Top bar; bar ruler and tracks; add-track buttons and capture; a
hairline; then the pane: track strip (name, patch, faders, Delete track at the far edge),
clip row ("Bar n", Duplicate, Delete clip at the far edge), beat ruler, steps, status line.

**States.** The same for every pressable thing:

| State | Appearance |
|---|---|
| Rest | Its fill (`RAISED` for most) |
| Hover | Fill lightened by `HOVER` (8% of `TEXT`) |
| Pressed | Fill lightened by `PRESSED` (16%) |
| On (Click, Solo) | `TEXT` fill, `BG` ink. Mute on is `BAD` fill, `BG` ink |
| Chosen (patch chip, armed track) | `LINE` fill with `TEXT` ink; the armed track's name on `RAISED` |
| Disabled (Undo, Redo, the Keeps) | The resting button at `DISABLED` (45%) strength; no hover |
| Focus (text fields) | The `ui` focus ring, shown when the keyboard moves focus there |

**Contrast** (WCAG ratio, measured from the tokens):

| Pair | Ratio |
|---|---|
| `TEXT` on `BG` / `SURFACE` / `RAISED` / `LINE` | 14.4 / 13.2 / 11.5 / 9.5 |
| `MUTED` on `BG` / `SURFACE` / `RAISED` / `LINE` | 6.9 / 6.3 / 5.5 / 4.5 |
| `FAINT` on `BG` / `SURFACE` / `RAISED` | 4.0 / 3.6 / 3.2 (never body text) |
| `BG` on `ACCENT` / `TEXT` / `BAD` | 10.3 / 14.4 / 5.1 |
| Disabled label on its button, on `BG` / `SURFACE` | 3.8 / 3.7 |
| A full-velocity note against an empty cell | 4.1 (red) to 6.8 (yellow) |
| The softest note (`VEL_FAINT`) against an empty cell | 1.75 to 2.3 |
| Empty cell on the pane: `RAISED` / `CELL_ALT` on `SURFACE` | 1.14 / 1.06 |

Body text is at least 4.5:1 everywhere. The quiet pairs at the bottom are deliberate: empty
cells should recede, and a soft note is still told from an empty cell by its colour.

- **Window chrome:** the window uses `ui.app.Toolbar.Unified`, which puts the close, minimise
  and zoom buttons on the centre line of a 52-point top bar (44-point controls, `SP4` above
  and below, `TRAFFIC_W` clear on the left).

Known gaps:

- Editor rows share the available height (synth 22 to 44 points, drums 32 to 44),
  so at the default window size synth cells are about 22 points tall, under `TOUCH`.

## Words

Tony reads every string. Keep all user-facing text in `app/words*.blood`, never inline in
`view.blood` or `state.blood`, so it can be reviewed in one place.

- A label names the thing or the action in one to three words: `Play`, `Keep 4 bars`, `Undo`.
- Never explain the interface in a sentence. `words are a request, a leading : is a key
  command` is the kind of line that must not ship. If a control needs explaining, change
  the control.
- No constructions of the form "X are Y, Z is W", no chatty lines (`You just played
  something good`), no exclamation marks, no "please", no ellipsis for effect.
- Placeholder text is a short imperative for what to type: `Ask for a change`.
- A ledger line says what happened in the past tense, verb first, then where:
  `Added 6 notes · Bass bar 7`, `Moved clip · Bass bar 4`, `Pad volume −3 dB`.
  The agent's lines read the same way as a person's.
- Errors say what failed and what to do: `No API key. Add one in Settings.`
- Sentence case. No full stop on a label. Numbers carry their unit.
- When unsure of a string, use the shortest plain one and list it in the hand-off for Tony.
