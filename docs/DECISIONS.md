# Decisions

What Tony has decided, newest last. Each entry: the decision, then why or what it rules out.

## 2026-12-23: product

- **For ideation and fun first.** Tony is a long-time Ableton user who wants to make music
  with friends. When a choice trades polish or depth for speed of getting an idea down, take speed.
- **Live and async on one persistent project.** It works with one person or five in it.
- **Anyone edits anything**, merged per note and per parameter. No locks, no track ownership.
- **Each person has their own transport** and hears their own local render. Following
  someone else's playhead is optional. No networked real-time jamming.
- **Timeline first**, not a clip-launch grid.
- **Sound: built-in instruments, samples and loops, audio recording.** No VST/AU hosting.
- **Ideation features to build around:** always-on capture (pull the last few bars you
  played into the timeline after the fact), takes and variations (alternates instead of
  overwriting), private sketch space (try things unheard, then publish).
- **iPhone (Duo, 7.6" open / 5.4" closed):** open, a reduced editor; closed, an instrument,
  a transport and mixer remote, and an idea recorder. Deep editing stays on the Mac.

## 2026-12-23: technology

- **Blood wherever possible** (https://blood-lang.org). Known cost: pre-alpha, no
  compatibility promise, and its maintainers do not take outside pull requests.
- **PsychoScript for plugins and scripting** (https://psychoscript.com), for control and
  composition only: note generators, automation, patches wired from built-in DSP, editor
  tools. It is a garbage-collected VM, so it never runs on the audio thread. Use its
  pure-Blood implementation.
- **Blood's `ui` package on both macOS and iOS**, as native as that allows. Tony wants to
  fix its iOS gaps rather than write a second UI in Swift.
- **Hosting: a standalone server, and later hosting from the desktop app.** Identity and
  access come from Tailscale; stem has no accounts.
- **Milestone 1 is "two Macs, one loop":** a thin slice through every layer before depth in any.

## 2026-12-23: how we work

- **Tony mostly works from his phone** over a terminal, sometimes at the desk. Progress is
  reviewed on a tailnet-only preview page of screenshots and rendered audio
  (`scripts/preview`), not by screen share or video.
- **Many agents on many computers.** Process lives in the repo (`AGENTS.md`, `scripts/`,
  `docs/`) so nothing has to be explained twice.

## 2026-12-23: visual language

- **Calm, modern, native; dark only; one touch-sized component set for Mac and iPhone.**
  Rules out an Ableton-density Mac UI and a separate phone component set.
- **Track colour fills, person colour outlines.** Details in `docs/DESIGN.md`.
- **Direction: Slate, "for now".** Warm charcoal, striped neutral clips, monospaced numbers. Open to revisiting.
- **`blood build` at the repo root must just work.** The root is the desktop app package.

## 2026-12-23: a shared agent, and a new look

- **Every project has one agent that all collaborators share.** You type plain language into
  a box; the agent writes PsychoScript and runs it against the song. Nobody has to learn a
  command syntax.
- **Speed and accuracy of the agent's actions come first.** Every action must show exactly
  what it changed and how to undo it.
- **Look: a cross of Console and Phosphor** (`docs/design/directions.html`). Everything stays
  usable with the mouse; the keyboard is the fast path. This replaces "Slate, for now" once a
  concept from `docs/design/agent.html` is chosen. Light or dark is not yet decided.

## 2026-12-23: Ledger, and how the agent is configured

- **Build concept C, "Ledger"** (`docs/design/agent.html`): one numbered list of everything
  anyone did, people and agent alike, newest first; any line can be opened and undone by
  anyone. The look is C as drawn: black, amber monospaced text, labelled hardware controls.
- **Tony is very particular about user-facing text.** The rules are in `docs/DESIGN.md`
  under Words, and every string the app shows lives in `app/words*.blood` so it can be read
  and edited in one place. The ask box takes plain language only: no command syntax.
- **Model providers:** Claude, OpenAI, an OpenAI subscription sign-in, and any
  OpenAI-compatible endpoint. A settings page will hold the model configuration and other
  settings. The first spike goes through Claude only.
- **Keys and sign-in details are stored securely** (the system keychain), never in the
  settings file, the project or the repo. For development, environment variables are enough;
  a git-ignored `.env` holds them (`.env.example` lists the names).
- **The agent is optional.** With no key and no server model, the app works as before and
  the agent is simply absent.
- **A server can hold its own keys and offer its model to connected clients.** Each person
  has a setting, "use the server's model", on by default; with it on and a server model on
  offer, their requests go through the server. Otherwise their own provider is used.
  *My reading, to confirm:* the server makes the model call itself, so its keys never
  travel to clients; a settings page lists the server's models beside the local ones.

## 2026-12-23: the clip sequencer

- **Focus on the clip sequencer.** A clip has a step count (1 to 64) and a step size (1/8,
  1/16, 1/32, triplets), is exactly as long as its steps, and can start anywhere: the
  timeline stops being a grid of one-bar slots.
- **Kept phrases keep the player's timing; Quantize is a button** with a strength.
- **First tools:** shift and rotate, double and halve, all 12 notes with scales, per-note
  chance and repeats. The plan and the open points are in `docs/SEQUENCER.md`.

## 2026-12-24: finishing the sequencer

Passed on by the coordinating agent as Tony's, with the work on `s6-song-finish`:

- **Weak spots are made right, not listed.** An agent that finds wording or a rough edge
  in its own area fixes it and says what it chose, instead of handing back a list to review.
- **A new clip takes the key of the clips around it:** the nearest earlier clip on its
  track, else the nearest later one there, else the nearest on any track, else the
  default. One rule, wherever a person makes a clip.
- **An agent run's ledger line says what was done, in a person's words.** One change is
  its own line; several are the most telling and a count.

## 2026-12-24: Blood colours by default

Tony: "make the default color scheme blood-like, and by that i mean similar color scheme to the blood website and demos". The tokens in `app/theme.blood` now follow blood-lang.org: ground `#0a0a0a`, grey ink (`#f2f2f2`, `#a2a2a2`, `#707070`), rules `#262626`-ish, and its red (`#dc1f3a` for Play, `#ff4258` for what is lit). Track fills are the site's pale pink, gold and mauve plus three more pales. He also finds the 44-point capsule buttons toy-like on the Mac; options are in `docs/design/controls.html`, his to pick. That reopens "one touch-sized system" for the Mac only: the phone keeps 44 points.

Later the same day:

- **Compact controls on the Mac.** Tony chose option 2 of `docs/design/controls.html`: "i
  agree, compact is a better direction". Controls are 26 points tall with 3-point corners,
  choices that belong together are joined into one strip, Play is the one large button.
  **The phone keeps 44 points**, and so does a window narrower than `NARROW_W`: `sizes` in
  `app/theme.blood` is the one place that decides.
- **The palette follows rules, and a test holds them.** Tony: "tweak the theme as well, to
  ensure the color scheme palette follows best design guidelines for contrast and cohesive
  colors". Neutrals are pure greys; track and person colours each share one lightness and
  chroma in OKLCH; `BAD` is orange so it is never taken for the red; a text field is
  outlined at 3:1 (`BOUND`). The ratios are in `docs/DESIGN.md` and `app/theme_tests.blood`
  fails if a token breaks one.
- **Red is rare:** Play, the display's numbers, levels, lit lamps, the bar on the selected
  line. What is chosen or on is ink. *Done on that reading, to confirm:* the rule along the
  top of the pane the keys work and Solo when on were red and are now ink; the selected
  line's wash was 16% red and is 6%.
- *Done to fit the face in one row, to confirm:* the face has no legends under its
  controls, as in the mockup, so space, ⌘Z, ⇧⌘Z and return are no longer printed there.
