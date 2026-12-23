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
| `HEAD_W` / `LABEL_W` / `LAMP` | 180 / 84 / 8 | Track header width; editor row label width; capture dot |
| Faces | system; Menlo (slot 16) for numbers | Tempo, position, bar numbers, note names, counts |

Shapes:

- **Clip:** a `RAISED` body with a 4-point stripe of its track's colour on top. A full
  arrangement stays calm; note colour carries the editor.
- **Note:** a cell filled with the track's colour.
- **Selection:** a 2-point ring. Yours is `TEXT`; anyone else's is their person colour.
- **Selected track:** its name sits on a `RAISED` fill.
- **Capture lamp:** `LINE` when empty, `TEXT` when it holds notes; Keep turns `ACCENT` when there is something to keep.
- **Person:** a pill outlined in their colour, never filled.

Known gap: synth step cells are 28 points tall, under `TOUCH`, to fit three octaves on screen.
