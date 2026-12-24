# Visual language

The look is **Ledger**: concept C in `docs/design/agent.html`, a cross of Console (labelled
hardware you can click) and Phosphor (monospaced amber data on black) from
`docs/design/directions.html`. Tony chose it on 2026-12-23 (`docs/DECISIONS.md`), and on
2026-12-24 the Blood colours and the compact controls of `docs/design/controls.html`
(option 2). The whole desktop window is built in it.

The source of truth is `app/theme.blood`. UI code takes every colour, size and radius from
there, never a one-off value. Every string is in `app/words.blood` (see Words below).

## Rules

- **Dark only.** The colours are the Blood website's: black ground, grey ink, one red (2026-12-24). The amber scheme before it is in git at `71904da`.
- **Data is monospaced.** Numbers, note names, track and clip names in fields, bar numbers,
  statuses, key caps: Menlo. **Labels are small uppercase grotesque**: Helvetica Neue
  semibold, 10 or 11 points. The words are written in sentence case in `words.blood` and
  upper-cased where they are drawn.
- **Colour has jobs and they never mix.**
  - A *track* colour fills that track's clips and notes, and the swatch at the head of its channel.
  - A *person* colour is only ever an outline or a small mark: their selection ring, their
    playhead, their lamp, their name tag, a brief glow on a hole they just changed. Your own
    ring is ink (`TEXT`), so other people's colours always mean "someone else". No person
    colour is near red.
  - `ACCENT` (blood red) is Play and your own playhead. Nothing else.
  - `PHOSPHOR` is what a display shows and what is live: the numbers in a display, a
    fader's level, a lit lamp, the bar at the left of the selected line of a list.
  - Ink (`TEXT`) fills what is chosen or on: the lit tab, the chosen sound, Click, Solo,
    the primary action of a group (Keep 1 bar, when there is something to keep), and the
    rule along the top of the pane the keys work. Red stays rare.
  - `AGENT` is reserved for the shared agent's lines and marks.
  - `OK` is connected. `BAD` is an error, a muted track, deleting: orange, so it is never
    taken for the red that means lit or live.
- **Two sizes, one decision.** Under a pointer a control is `CTRL` (26) tall with 3-point
  corners. Under a finger it is `TOUCH` (44): on the phone, and in a window narrower than
  `NARROW_W`. `sizes` in `theme.blood` decides, once, and every control takes its height
  from the `Sizes` it returns; nothing else asks what the platform or the width is.
- **Nothing pressed is a capsule or a disc.** Buttons are boxes. Round is for what is not
  a button: the holes of the step grid, lamps, people's marks.
- **Choices that belong together are one strip:** a rounded frame of `LINE` with the
  buttons inside it a hairline apart, so they share their rules and only the strip's ends
  have corners. Things to do that are not choices of one thing stand apart, `SP8` between.
- **Play is the one large control** (`PLAY`, 38), and the one accent-coloured thing.
- **A key is printed beside its control only if the binding exists.** The home row plays
  notes, so no command has a letter. See Keys below.

## Tokens

| Token | Value | Use |
|---|---|---|
| `BG` | `#0a0a0a` | Window, the timeline's ground, lanes past the end of the loop |
| `PANEL` | `#111111` | The face, the ledger, the editor pane, empty lanes inside the loop |
| `RAISED` | `#1c1c1c` | Buttons, the armed track's header, anything under the pointer |
| `LINE` | `#333333` | Hairline rules; outlines of buttons, strips, displays and key caps |
| `BOUND` | `#616161` | The outline of what you type in or drag: a text field, a fader's groove. 3:1 on `BG` and `PANEL`, so an empty one is found |
| `LCD` | `#050505` | Inset displays: the readouts, text fields, a value in a strip |
| `TEXT` | `#f2f2f2` | Ink: names, your selection ring, a fader's cap, the fill of what is chosen or primary |
| `MUTED` | `#a2a2a2` | Secondary text: labels, key caps, row names |
| `FAINT` | `#787878` | Marks that recede: bar numbers past the loop, a lamp that is off |
| `PHOSPHOR` | `#ff4258` | Numbers in a display, levels, lit lamps, the bar on the selected line of a list |
| `PHOSPHOR_DIM` | `#8a8a8a` | Labels inside a display; the position while stopped |
| `ACCENT` | `#e8324c` | Play, and your own playhead |
| `OK` / `BAD` | `#6ed889` / `#fc9e47` | Connected; errors, muted, deleting |
| `AGENT` | `#ffe6a3` | The shared agent |
| `HOLE` / `HOLE_ALT` | `#2a2a2a` / `#202020` | An empty hole on beats 1 and 3; on beats 2 and 4 |
| `TRACK_HUES` | `#f1accc #dfc07f #cdb7f6 #85cff3 #f4b390 #9ad5a5` | Track fills, chosen from the track's id. One lightness and one chroma in OKLCH, hues spread apart and clear of the red |
| `PERSON_HUES` | `#71b4ff #00cdbd #cc97f3 #c6b236` | Other people's outlines and marks. One lightness and chroma again, stronger than the tracks' |
| `SP4` … `SP32` | 4, 8, 12, 16, 24, 32 | The spacing scale |
| `HAIR` / `GAP` | 1 / 1 | A hairline; the rule between lanes and between a label and its steps |
| `RADIUS` / `CLIP_RADIUS` | 3 / 2 | Buttons, strips, displays and fields; clips and key caps |
| `CTRL` / `TOUCH` | 26 / 44 | A control under a pointer; under a finger. `sizes` picks |
| `PLAY` | 38 | Play, and the display beside it |
| `LANE` / `LIST_ROW` / `HEAD_H` | 36 / 30 / 34 | A lane of the timeline; a line of the ledger or of the providers; the ledger's head |
| `TOGGLE` / `TOGGLE_TOUCH` | 20 / 28 | Mute and Solo; the square drawn inside a 44-point one under a finger |
| `CTRL_PAD` | 10 | What a button keeps clear at each end of its label (12 under a finger) |
| `TRAFFIC_Y` | 26 | The centre line of the window's own buttons. The face is twice it |
| `EDGE` / `INSET` | 16 / 8 | Window gutter; where ink starts inside something at the gutter |
| `TRAFFIC_W` | 92 | Room the face leaves for the window's buttons |
| `HEAD_W` / `LABEL_W` | 196 / 84 | Track header and editor row label; the label in a pane under `NARROW_W` (600) |
| `SIDE_W` | 430 | The ledger column |
| `STRIPE` / `SWATCH_H` | 4 / 22 | The bar of track colour at the head of a channel |
| `LAMP` / `RING` / `MINI_H` | 9 / 2 / 8 | Lamps; rings, playheads and levels; a clip's picture of its notes |
| `HOLE_D` / `HOLE_DRUM_D` | 16 / 22 | A hole of the synth grid; of the drum grid |
| `STEP_MIN` / `DRUM_STEP_MIN` / `STEP_MAX` | 22 / 32 / 44 | The shortest row of the synth grid and of the drum grid; the tallest of either |
| `GRID_MARK` / `GRID_MARK_OVER` | `MUTED` / 16 | The line down the middle of a step that holds a note off the grid; the most it stands taller than the hole |
| `VALUE_W` / `VALUE_WIDE_W` | 36 / 44 | A value in the editor's controls; one that may be a word (`Mixed`) |
| `ED_FOLD_H` | 800 | A window shorter than this opens the editor with its tab's row folded |
| `GROOVE_H` / `THUMB_W` / `THUMB_H` | 4 / 4 / 14 | A fader's groove and its cap |
| `FADER_W` / `FADER_VALUE_W` / `SWING_W` | 72 / 28 / 64 | A fader of the strip and the value beside it; the swing fader |
| `SELECTED` / `OPENED` | 0.06 / 0.03 | How much `PHOSPHOR` washes the selected line of a list, and the block opened under it: a trace |
| `DISABLED` / `HOVER` / `PRESSED` / `NOW` / `TICK` | 0.45 / 0.08 / 0.16 / 0.28 / 0.7 | State strengths; the step under the playhead; note ticks on a clip |
| `CAP_RULE` | 0.45 | The outline of a key cap inside a button filled with ink |
| `TYPE` / `TYPE_TINY` / `TYPE_CAP` / `TYPE_BIG` / `TYPE_MARK` | 12 / 11 / 10 / 16 / 14 | Mono: data; bar numbers; key caps; the display's numbers; the mark on a square button |
| `TYPE_LABEL` / `TYPE_LEGEND` | 11 / 10 | Uppercase labels: on buttons and names; beside controls |
| Faces | `MONO` Menlo (slot 16), `LABEL` Helvetica Neue semibold (slot 17) | Both are on a stock Mac. A slot whose font fails to load falls back to the system face |

## Shapes

- **Button** (`pill`): a box of `RAISED`, `CTRL` tall, with a hairline of `LINE`, 3-point
  corners and an uppercase label; a key cap inside it when it has a key. Primary and lit
  are filled with ink (the cap is then an outline in dark ink), delete is an outline with
  `MUTED` ink that fills `BAD` under the pointer.
- **Square button** (`square`): the same box, `CTRL` square, with a mark: a glyph or a
  lamp. Play is the large one, `PLAY` square and `ACCENT`, with a dark triangle; it
  becomes a plain square with a stop mark while playing. Click carries a lamp.
- **Strip:** buttons that are choices of one thing, joined (`strip_open`, `Seat`). The
  frame is a rounded box of `LINE` one hairline thick; the buttons in it are plain boxes a
  hairline apart, rounded only where they meet the frame's corners. A button that is off
  keeps a solid, darker ground there, so the frame does not show through it. Strips: the
  tabs, the sounds, Keep 1, 2 and 4 bars, tempo minus and plus, undo and redo, the step
  counts, the step sizes, Repeats, Quantize, halve and double speed, each pair of Move.
- **Stepper:** a strip of minus, the value, plus. The value is a cell of `LCD` with
  `PHOSPHOR` ink, a fixed width so nothing moves when it changes: Steps, Root, Scale,
  Chance, and the pages of a long clip.
- **Display:** an `LCD` block with a hairline, `PLAY` tall. Each readout is its
  `PHOSPHOR_DIM` label and then a 16-point `PHOSPHOR` number, on one baseline: tempo,
  position, swing, key. Readouts have fixed widths, so nothing moves when a number changes.
- **Field:** a display you type in, `CTRL` tall, outlined in `BOUND`.
- **Key cap:** 10-point mono in `MUTED` inside a hairline box on `BG`.
- **Fader:** a 4-point groove of `LCD` outlined in `BOUND`, lit `PHOSPHOR` up to its level
  (from the centre for pan), with a 4 by 14 cap of ink. On the strip its label stands
  before it and its value after. Press or drag anywhere in its `CTRL` height.
- **Mute and Solo:** 20-point squares, `SP4` apart. Mute on is `BAD` with dark ink, Solo
  on is ink. Under a finger each is a 28-point square in a 44-point one that takes the press.
- **Channel:** rows `LANE` tall, parted by hairlines. Head: swatch, track number, name,
  Mute, Solo. The armed track's head is `RAISED`.
- **Clip:** a flat block of its track's colour with a dark tick along its foot for each
  sixteenth that starts a note. A muted or solo-silenced track's clips are at `DISABLED` strength.
- **Selection:** a 2-point ring standing 2 points clear of the clip. Yours is ink; anyone
  else's is their colour, with their name on a small dark tag inside the clip.
- **Playhead:** a 2-point `ACCENT` line down the lanes of the bar it is in, and that bar's
  number in `ACCENT`. Another person's is 1 point wide in their colour.
- **Step grid:** perforated. Each cell holds a round hole in its middle; the whole cell is
  what you press. A note is a hole filled with the track's colour; its velocity is the
  strength of the fill, down to `VEL_FAINT` (0.4). A long note is a slot from its first
  hole to its last. The step under the playhead is lightened by `NOW`.
- **Person:** a round lamp in their colour, their name, their bar while they play, and
  Follow or Following; while you follow, the chip is outlined in their colour.
- **Status line:** the bottom line. A lamp (`OK` when connected) and the status in mono. Not a control.

## Layout

**Window.** `root` is a column: the face, then `body`. `body` is a row: the ledger column
(`side`, `SIDE_W` wide, `app/side.blood`), a hairline, then `main` (the timeline over the
editor pane). `timeline`, `editor` and everything under them take their width as an
argument, so beside the ledger they lay out narrower: under `STRIP_W` (`DRUM_STRIP_W` for
drums) the strip's faders drop to a second row, under `PATCH_W` the sounds take a row too,
under `FOOT_W` capture goes below the Add buttons, and under `TOP_W` the capture pips are
left out. The face stays the full width of the window. The window opens 1240 by 896: wide
enough for the face in one row when you are alone (`TOP_W`, 1220), tall enough for twenty-three
rows of a chromatic clip beside the ledger, where seventeen showed before the controls
were made compact. 896 was kept: the height the controls gave up went to the grid.

**Timeline.** Top to bottom: the pager (only when the song is longer than a page), the
ruler, the tracks, then Add and capture. A track is its head (`HEAD_W`) and its lane. The
lane is one strip, ruled at bars and beats; clips are rectangles from start to end, `LANE`
tall, drawn `CLIP_TRIM` short so a ring has room. The selected clip has the ink ring, a
clip someone else has open their colour, the ledger's selected line its own ring. An
unheard part is a strip `MINI_H` tall at `UNHEARD` strength along the lane's top. A held
clip is drawn where it will land, with a `DISABLED` shape where it was; a press on an
empty place shows the clip it will make. With a clip selected, the ruler's gutter prints
`MOVE ⌘←→` and `LENGTH ⌥⌘←→`. Rules as built: `docs/SEQUENCER.md`, "Built on `s3-timeline`".

**Narrow windows.** Under `SIDE_FROM_W` (1100) there is no room for both, so the window is
paged: it shows the ledger or the instrument, the whole width, whichever has the keys. Tab
turns the page, and so does a Ledger button that the face gains there. `/` turns to the
ledger and puts the caret in the ask box. The phone gets this layout.

**Ledger column.** Top to bottom: a 2-point rule, ink while the keys work the
ledger; the head (`HEAD_H`: LEDGER, the tab cap, the arrow caps); the lines, newest first,
scrolling; a hairline; the ask box.

- A line is `LIST_ROW` (30) tall: number, the maker's mark, a name, what happened, and a
  detail at the right (`Undone`, `No change`, how long the agent took). The mark is a disc
  in the person's colour, or a square in `AGENT`; an agent's line carries the name of who
  asked. Words that do not fit are cut with `…`. An undone line is at `DISABLED` strength
  with a hairline through its words.
- The selected line has a `PHOSPHOR` bar at its left and a trace of the same (`SELECTED`). Pressing it
  again opens it: the request (muted), each change, the script in a display block
  (`SCRIPT_MAX_H`, then it scrolls), and Undo (primary) or Bring back at the right.
- What the selected line changed is marked in the song: its clips get a ring in the maker's
  colour and the maker's mark in their top-left corner; its tracks get the mark beside
  their name.
- With no lines: `Nothing yet`.

**Ask box.** A `/` cap, a text field in a display (`Ask for a change`), and Ask, which is
primary once there is text. Return sends. While a request is out the field gives way to the
request, a lamp with the working line, and Cancel. A question from the agent stays above
the field in `AGENT` with its square. A failure is one line in `BAD`, the detail under it
in muted, and Show script when there is a script to show. With no agent there is no field:
the line from `agent_off_words` and a Settings button.

**Settings.** A page, not a panel: it takes the place of `body` under the face, so the
transport stays in reach and there is room for more sections. `ui` has no free positioning
for a panel of our own, and its dialogs are drawn from its own tokens and take the keyboard
for themselves. The page is `SETTINGS_W` wide at most and scrolls in a short window. Its
head is SETTINGS and Done; each section is an uppercase title over rows of a
`SETTINGS_LABEL_W` label and its controls. Agent is the only section:

- Provider: a list in a hairline frame, one `LIST_ROW` each. A lamp is lit on the model in
  use, the row of the chosen provider has the selected tint, and at the right is where its
  key is (`From environment`, `In Keychain`, `No key`) and `Not available yet` for the
  three that cannot be called. A connected server's model is the first row.
- Model: a text field for the chosen provider.
- API key: a field whose ink is its ground once anything is in it, so a key is never
  drawn; `N characters` beside it says something is there. Save key (or Return) hands it to
  the key store and empties the field. Remove key shows only for a key in the Keychain.
  The text is held in `State.key_draft` from the first character until it is saved, the
  provider changes, or the page is left. A subscription has no key row.
- Use server model: lit when on. Then any trouble in `BAD`, then Save, primary when
  there is something to save.

**Scale.** Every gap and padding is `SP4` to `SP32`: 4 between the parts of one control, 8
between controls, 12 inside a control, 16 at the window's edge and between groups.

**Edges.** Everything starts at `EDGE` and ends at `EDGE` from the right of its pane. Bar 1
and step 1 both start at `EDGE + HEAD_W + GAP`, and the last bar and step 16 both end at the
right edge, so with 8 bars shown a bar is two steps wide. `app_tests` has a test for this.

**Face.** One row, twice `TRAFFIC_Y` (52) tall, everything in it centred: Play, Click; the
display; Tempo (a strip of minus and plus, then its label), Swing (its fader, then its
label); a strip of Undo and Redo; flexible space; people; the server field and Connect;
Ledger (paged windows only); Settings. The window uses `ui.app.Toolbar.Unified`, which
centres the close, minimise and zoom buttons at y = 26, so they and the controls share a
centre line. It is one row from `TOP_W` (1220) plus the width of the people here; under
that, the people and the connection take a second row. The face has no legends under its
controls: space, ⌘Z, ⇧⌘Z and return are not printed there (see Keys).

**Rows, top to bottom.** Face; bar ruler and channels; Add drums, Add synth and capture; a
hairline; the pane: clip row (title, Duplicate, the tabs, Delete clip at the far edge), the
lit tab's row, beat ruler, the grid, the status line.

**Editor.** The clip row's tabs are Track, Grid, Key (synth only), Move, Time, Notes. One
is lit and its row shows under them; a press on the lit tab folds the row away and gives
the grid the height. Track is the track strip (swatch, name, patch, faders, Delete track at
the far edge). The others are rows of groups: a legend, then a stepper or a strip of
choices, with key caps where a key does the same. Select all and Delete stand apart: they
are things to do, not choices (`Group.apart`). Groups are `SP16` apart
and are packed onto as many lines as the pane needs (`pack_rows`); `ui` has no wrapping
row, so each group is measured first. A control that would do nothing is disabled. The
grid has a column per step: `CELLS_LEAST` (16) columns' width at least, cells no narrower
than `CELL_MIN`, then pages, turned by a stepper in the ruler's gutter (the ruler is `CTRL`
tall then). Holes are `HOLE_D`, and `HOLE_SMALL_D` in cells under `HOLE_FROM_W`
(`HOLE_DRUM_FROM_W` for drums). A note off the grid is drawn as far from the middle of
its cell as it is from its step, in proportion (a quarter of a step late is a quarter of
a cell right), over the step's empty hole and a `GRID_MARK` hairline down that hole's
middle. A row is a stack for this: the tint of a selecting drag lowest, then the notes
off the grid, then the cells (which take the press), then the row's name. A note under 100% chance is an outlined hole filled from
the bottom; repeats are `REP_W` by `REP_H` marks under the hole; a selected note has the
ink ring. Selected notes whose chances differ read `Mixed`; each Repeats count one of
them has is lit. In a window shorter than `ED_FOLD_H` the tab's row starts folded, with
no tab lit, so fourteen rows show at 900 by 700. The status line's far end says what a drag is setting, how many notes are
selected, and how many lie past the clip's end. As built: `docs/SEQUENCER.md`, "Built on
`s2-editor`".

**States.**

| State | Appearance |
|---|---|
| Rest | `RAISED` with a hairline of `LINE` |
| Hover / Pressed | A dark fill lightened by `HOVER` (8% of ink) / `PRESSED` (16%); a fill of ink darkened by the same |
| On, chosen (Click, Solo, the lit tab, the chosen sound) | Ink fill, `BG` ink. Mute on is `BAD` fill, `BG` ink |
| Primary | Ink fill, `BG` ink |
| Delete | `BG` with a hairline and `MUTED` ink; under the pointer `BAD` fill, `BG` ink |
| Disabled | The resting button at `DISABLED` (45%) strength; no hover, no press. In a strip: a ground darker than its neighbours, its label at 45% |
| Focus (text fields) | The `ui` focus ring |
| The pane the keys work | A 2-point rule of ink along its top |

Deleting stays orange under the pointer. Orange on a button reads as a warning, which is
what a delete should say before it is pressed, and red would be a third meaning for the one
red: it already means Play and what is lit.

## Contrast

WCAG ratios, computed from the tokens.

| Pair | Ratio |
|---|---|
| `TEXT` on `BG` / `PANEL` / `RAISED` / `LCD` | 17.7 / 16.9 / 15.2 / 18.2 |
| `MUTED` on the same | 7.8 / 7.4 / 6.7 / 8.0 |
| `PHOSPHOR` on the same | 5.8 / 5.6 / 5.0 / 6.0 |
| `PHOSPHOR_DIM` on the same | 5.7 / 5.5 / 4.9 / 5.9 |
| `OK` / `BAD` / `AGENT` on `RAISED`, their worst ground | 9.6 / 8.2 / 13.9 |
| `FAINT` on `BG` / `PANEL` / `RAISED` / `LCD` | 4.5 / 4.3 / 3.9 / 4.6 (never body text) |
| `BG` ink on `TEXT` / `ACCENT` / `BAD` | 17.7 / 4.7 / 9.5 |
| `BG` ticks and ink on the track colours | 10.9 to 11.7 |
| Track colours on `PANEL` | 10.4 to 11.2 |
| Person colours on `BG` / `PANEL` | 8.8 to 9.9 / 8.4 to 9.4 |
| `BOUND` on `BG` / `PANEL` / `LCD` | 3.2 / 3.0 / 3.3 |
| `MUTED` on the selected line / that line under the pointer / `RAISED` under the pointer | 7.0 / 5.7 / 5.4 |
| `FAINT` on the selected line / `RAISED` under the pointer | 4.1 / 3.1 |
| Disabled label on its button | 3.9 |
| A full-velocity note against an empty hole | 7.9 to 8.5 |
| The softest note (`VEL_FAINT`) against an empty hole | 2.5 to 2.6 |
| Empty hole on the pane: `HOLE` / `HOLE_ALT` on `PANEL` | 1.32 / 1.16 |

The rules, which `app/theme_tests.blood` computes from the tokens and fails on:

- Text (`TEXT`, `MUTED`, `PHOSPHOR`, `PHOSPHOR_DIM`, `OK`, `BAD`, `AGENT`) is at least 4.5:1
  on `BG`, `PANEL`, `RAISED` and `LCD`; `TEXT` and `MUTED` also on a selected line, on that
  line under the pointer, and on `RAISED` under the pointer.
- `FAINT` is at least 3:1 on the same grounds.
- `BG` ink is at least 4.5:1 on `TEXT`, `ACCENT`, `BAD` and every track colour.
- Every track and person colour is at least 4.5:1 on `PANEL`.
- `BOUND` is at least 3:1 on `BG`, `PANEL` and `LCD` (WCAG 1.4.11): an empty field is
  found by its outline. A button's outline is the quieter `LINE` (1.5:1): its fill and its
  label say where it is.
- A disabled label is at least 3:1 on its button, and dimmer than `MUTED`.

The neutrals are pure greys. The track colours share one lightness and one chroma in OKLCH,
and so do the person colours, which is why six tracks sit together and none shouts. The
quiet pairs at the bottom of the table are deliberate: empty holes recede, and a soft note
is still told from an empty hole by its colour.

## Keys

The home row plays notes, so no command is a bare letter. The keys work one of two panes,
the instrument or the ledger (`State.pane`); a 2-point rule of ink along the top of a
pane says which. A press in a pane gives it the keys. While a text field has the caret
neither rule is lit, and what is typed is text and nothing else: no note, no transport, and
⌘Z does not reach the project. Only ⌘, works from inside a field.

Bindings that exist, and so are printed:

| Key | Does | Printed |
|---|---|---|
| space | Play, stop | Not printed (the face has no legends) |
| ⌘Z / ⇧⌘Z | Undo / redo, in either pane | Not printed |
| tab | The other pane (in a paged window, the other page) | In the ledger's head; in Ledger on the face |
| ↑ ↓ (ledger) | Select the line above, below | In the ledger's head |
| return (ledger) | Open or close the selected line | On the selected line |
| ⌫ (ledger) | Undo the selected line, or bring it back | In Undo and Bring back |
| / | Caret to the ask box | Left of the ask box |
| return (ask box) | Send | In Ask, in the wide column |
| esc | Close settings; else let go of selected notes; else close the open line; else back to the instrument. From a field, back to the instrument | In Done |
| ⌘, | Settings | In Settings |
| ⌘D | Duplicate the open clip | In Duplicate |
| ← → | Previous, next clip of the track | Beside the clip's title |
| ⌘← ⌘→ | Move the selected clip a bar (⇧: a beat) | In the ruler's gutter, beside Move |
| ⌘↑ ⌘↓ | Move it to the next track of its kind | Not printed |
| ⌥⌘← ⌥⌘→ | One step shorter, longer (⇧: four) | In the ruler's gutter, beside Length; beside Steps (Grid) |
| ⌥⌘↓ ⌥⌘↑ | The step size before, after | Beside Size (Grid) |
| ⇧ and a press, a drag | Select a note or let go of it; select the notes crossed | Not printed |
| ⌥← ⌥→ | Shift the clip's notes a step | In Left and Right (Move) |
| ⌥↓ ⌥↑ | Transpose a note of the scale | In Down and Up (Move) |
| ⇧⌥↓ ⇧⌥↑ | Transpose an octave | In Down and Up, Octave (Move) |
| ⌘[ ⌘] | Halve speed, double speed | In Halve speed and Double speed (Time) |
| ⇧⌘D | Double the clip | In Double clip (Time) |
| ⌘U / ⇧⌘U | Quantize 100% / 50% | In 100% and 50% (Time) |
| ⌘A | Select every note of the clip | In Select all (Notes) |
| , . | Select the note before, after | Not printed |
| - = | Chance of the selected notes down, up | Beside Chance (Notes) |
| 1 2 3 4 | Repeats of the selected notes | They are the Repeats buttons' words |
| ⌫ | Delete the selected notes | In Delete (Notes) |
| ⇧← ⇧→ | Previous, next page of steps | Not printed |
| ⌘⌫ | Delete the selected clip | Not printed (Delete clip is the editor's button) |
| ↑ ↓ | Previous, next track | Beside the track's name |
| A S D F G H J K L ; ' | Play the selected track | Beside each row of the grid |
| Z / X | Octave down, up (synth) | Beside Octave (Key) |
| return | Connect, from the server field | Not printed |

Return in the name field finishes the rename; nothing is printed for it.

Suggested for the controls that have no key yet (not built; letters are taken):
⌥`1` to ⌥`9` select a track (the digits and `-` `=` are the editor's); `[` and `]` tempo down and up; `\` click;
return keeps 1 bar, ⇧return 2, ⌥return 4; ⇧⌘⌫ deletes the track; ⌘T adds a
synth, ⇧⌘T drums; ⌥M and ⌥S mute and solo the selected track.

Commands are bound in `draw`'s `on_input` on the root (`page_key` in `app/view.blood`), not
with `View.key`: a `View.key` binding fires inside a text field too, which is how ⌘Z in the
ask box would have undone the song. ⌘, is the one `View.key` left.

## What `ui` could not draw

- **Letter-spacing.** There is none, so the labels are uppercase but not tracked.
- **Inset shadows.** Only an outer drop shadow exists. Displays are a darker fill with a hairline.
- **An outline standing off a box.** Borders are inward. A selection ring is a wrapper box
  with 2 points of clearance inside it.
- **Dashed outlines on a box.** Dashes exist only for canvas strokes. Nothing needs them yet;
  a proposed (dashed) clip would have to be drawn on a canvas.
- **Knobs.** A disc and a rotated pointer can be drawn (canvas lines take any angle), but a
  drag reports only where the pointer is, and turning a knob needs the value it had when the
  drag began, which is state this branch does not touch. Tempo keeps its stepper and swing
  and the mixer keep their faders, restyled. See the roadmap.
- **Circles that follow their row.** `corners: .Circle` is crisp on a square box only, so
  holes have fixed sizes and do not grow when rows grow in a tall window.
- **Gradients on pressables.** A two-stop gradient exists; it was not tried with hover and
  pressed fills, so button caps are flat.
- **Free positioning.** There is none. A playhead is a spacer and a line laid over each
  lane, and so is every clip: a row of the lane's stack that starts with a spacer.
- **A drag that knows the modifiers.** `on_drag` does not report them, so the lanes use
  `on_input`, which does, and keep the drag in `State.clip_drag`. A cell of the step grid
  has both: `on_input` hears the press first and takes it when Shift is held, and passes
  any other on to `on_drag`.
- **A shape across two nodes.** A cell cannot draw outside itself, so a note off the grid
  is drawn in a layer under the row's cells, placed by a spacer.
- **Hover or a cursor for part of a node.** A lane is one node, so a clip has no hover
  look and its right edge no resize cursor.
- **Text on a canvas.** There is none; a clip carries no name.
- Horizontal scrolling (vertical only), as before. A clip with more steps than fit is paged.
- **Putting a scroll where you want it.** A scroll's position cannot be set or read from
  `update` or `draw`. The grid cannot open on a clip's notes by scrolling, so it opens
  folded down to them, and its node is named anew for each clip opened so it starts at
  the top.
- **A row that wraps.** There is none: the editor's control groups are measured and
  packed into lines by hand.
- **A partly filled disc.** A chance is a square level inside a round box with
  `clip_children`; it was not tried as an arc.
- **Struck-through text.** There is none. An undone ledger line has a hairline laid over
  its words, as long as the words are (they are monospaced).
- **A secret field.** There is none. The API key field is an ordinary field whose ink is
  the colour of its ground; the characters are still in the field and in `State.key_draft`
  until saved, and can be selected and copied out while they are.
- **Scrolling to a node.** There is none, so moving the ledger's selection with the arrows
  past the bottom of the column does not bring the line into view.
- **Asking what has the focus while drawing.** `draw` cannot, so `State.keys_away` follows
  the root's blur and focus events to know when a field has the caret.
- **A panel over the page.** No free positioning; Settings is a page.

- **A field's placeholder in a colour of ours.** `ui` draws it in its own ink, close to
  `TEXT`, so an empty field's hint reads almost like something typed.

Drawn and working: discs, capsules, per-corner radii (the ends of a strip), baseline
alignment in a row (the display's readouts), hairline borders, canvas triangles (Play),
per-node hover and pressed fills, text in registered faces.

## Known gaps

- Hover, pressed and focus looks have not been seen live; nor has a real click.
- The ledger, ask box and settings were seen in screenshots driven by `STEM_SHOW`, and
  driven by synthetic presses and keys in tests. No real key or click has reached them.
- Your own line and the agent's are both near-white (`TEXT` and `AGENT`): the square and
  the disc tell them apart, the ring colour on a clip barely does.
- A long script line wraps mid-word in the script block.
- Editor rows share the available height (synth 22 to 44 points, drums 32 to 44). A
  pentatonic clip has fifteen rows, so at the default size they are about 31 points tall
  round 16-point holes: airy. The holes cannot follow their rows (see above).
- Anyone else here pushes the face to two rows in the default window: `TOP_W` is 1220
  of its 1240 points. The second row is 34 points.
- The face is not laid out for a window under about 900 points: its one row runs off the
  edge, as it did before the controls were made compact. The phone needs a face of its own.
- Hover and pressed looks of the new strips, and the orange under Delete, were not seen
  live: screenshots do not hover.
- On the phone the ledger's lines are now `TOUCH` tall, where they were 32 points.
- The Undo and Redo marks are font glyphs (↶ ↷) from the system's fallback font.
- The phone host does not register `LABEL`, so labels there are in the system face.
- Screen reader names for the wordless buttons are set with `View.describe`; not checked with VoiceOver.

## Words

Tony reads every string. Keep all user-facing text in `app/words*.blood`, never inline in
`view.blood` or `state.blood`, so it can be reviewed in one place. Names the model defines and
every package shows (step sizes, scales, keys) are in `model/words.blood`.

- A label names the thing or the action in one to three words: `Play`, `Keep 4 bars`, `Undo`.
- Never explain the interface in a sentence. `words are a request, a leading : is a key
  command` is the kind of line that must not ship. If a control needs explaining, change
  the control.
- No constructions of the form "X are Y, Z is W", no chatty lines (`You just played
  something good`), no exclamation marks, no "please", no ellipsis for effect.
- Placeholder text is a short imperative for what to type: `Ask for a change`.
- A ledger line says what happened in the past tense, verb first, then where:
  `Added 6 notes · Bass bar 7`, `Moved clip · Bass bar 1 to bar 5`, `Set sound Keys · Bass`.
  A setting that is a number is the thing and its value: `Tempo 98 BPM`, `Pad volume 65%`.
  The agent's lines are the same lines as a person's: both are in `script/words.blood`.
  Several unlike things in one action are the most telling and a count: `Added track · Lead · +2`.
- Errors say what failed and what to do: `No API key. Add one in Settings.`
- Sentence case. No full stop on a label. Numbers carry their unit.
- When unsure of a string, use the shortest plain one and list it in the hand-off for Tony.
