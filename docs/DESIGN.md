# Visual language

Mockups: `docs/design/index.html`, published by `scripts/preview` at `/stem/design/`.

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
| `BG` | `#1a1917` | Window |
| `SURFACE` | `#23211e` | Panels, empty slots |
| `RAISED` | `#2e2b27` | Buttons, clip bodies, empty cells |
| `LINE` | `#3c3832` | Hairlines |
| `TEXT` | `#ece8e1` | Text; your own selection ring and playhead |
| `MUTED` | `#989185` | Secondary text |
| `ACCENT` | `#e3c27a` | The primary action only |
| `OK` / `BAD` | `#8fb573` / `#cf6f66` | Connected; muted, errors |
| `TRACK_HUES` | `#d98e4a #6aa9a8 #b28bc4 #8fb573 #cf6f66 #c9b458` | Track fills, chosen from the track's id |
| `PERSON_HUES` | `#f4a7b9 #a9dcf5 #c6e59a #f2c48d` | Other people's outlines and marks |
| `RADIUS` | 5 | Corners (3 for step cells) |
| `GAP` | 3 | Between cells, clips and rows |
| `TOUCH` | 44 | Smallest side of anything pressed |
| `EDGE` | 16 | Window gutter |
| `HEAD_W` / `LABEL_W` / `LAMP` | 196 / 84 / 8 | Track header width; editor row label width; capture dot |
| Faces | system; Menlo (slot 16) for numbers | Tempo, position, bar numbers, note names, counts |

Shapes:

- **Clip:** a `RAISED` body with a 4-point stripe of its track's colour on top. A full
  arrangement stays calm; note colour carries the editor.
- **Note:** a cell filled with the track's colour.
- **Selection:** a 2-point ring. Yours is `TEXT`; anyone else's is their person colour.
- **Selected track:** its name sits on a `RAISED` fill.
- **Capture lamp:** `LINE` when empty, `TEXT` when it holds notes; Keep turns `ACCENT` when there is something to keep.
- **Person:** a pill outlined in their colour, never filled.

- **Chip** (patch chooser): the chosen one is a `LINE` fill with `TEXT` ink. Solo on is a
  `TEXT` fill with `BG` ink.
- **Fader:** level drawn in `LINE` on a `RAISED` body, label left, value right in the mono face.
- **Someone else's selection:** a 2-point ring in their colour with their name as a small
  tag; a note they just changed gets an outline in their colour that fades in about 1.5 s.

- **Note velocity** is the strength of the fill, down to `VEL_FAINT` (0.3) for the softest.
  A long note is one bar across its cells. Drag sideways for length, up or down for velocity.
- **Keep preview:** 16 pips for the sixteenths of the last bar that hold notes.

Type sizes are tokens too: `TYPE` 14, `TYPE_SMALL` 12, `TYPE_TINY` 11, `TYPE_BIG` 17.

Known gap: editor rows share the available height (synth 22 to 44 points, drums 32 to 44),
so at the default window size synth cells are about 22 points tall, under `TOUCH`.
