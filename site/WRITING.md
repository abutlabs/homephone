# Writing a build step

The build guide borrows its shape from The Gray Tutor: short steps, each ending with
something that works and a way to know you understood it.

## Shape of a step (`src/content/docs/build/*.mdx`)

1. **One opening sentence**: what this step adds and why.
2. **New words** (`<div class="new-words">`): every term used here for the first time,
   one line of plain English plus a tiny example. Then run the glossary script (below).
3. **Try it** (optional): a widget, where poking at something teaches more than a
   picture. The prose must stand without it.
4. **The steps**: numbered, one action each, columns and pins in bold.
5. **Check** (`<div class="check">`): what to measure or run, and what you should see.
   Add a photo of what it should look like once we have one.
6. **Milestone** (`<div class="milestone">` with Fritz), only when something real
   starts working (the bell rings, the board is finished).
7. **Check your understanding** (`<Check questions={[…]} />`): three questions about the
   idea, not the wiring. 2–5 options, exactly one right, a reason on every option,
   wrong ones included (the build fails otherwise). Wrong options are mistakes people
   really make. Move the right answer around.
8. **What you have**: what works now, then one sentence on why the next step comes
   next, and the link.

## Widgets (`src/components/`)

- `Fritz`: the mascot. Tap him and he rings. `face`: happy, wow, wink, oops.
- `Check`: the quiz.
- `RotaryDial`, `RingCadence`, `Breadboard`, `CallFlow`: the interactive pieces.
- `BoardLayout step={n}`: the breadboard after build step n, drawn from
  `board-layout.ts`. Every part and wire is one entry there: its holes, the step that adds
  it and its instruction number. Change a hole in a step's text and in `board-layout.ts`
  together. The build fails if two things share a hole or anything sits under the
  AG1171's body (rows h–j and the bottom rails, columns 29–54).

A widget works on a 375 px phone with no sideways scrolling, puts nothing behind a
hover, respects `prefers-reduced-motion`, and keeps its text as HTML, not SVG text, so
it never stretches.

## Photos

`src/assets/photos/`. Strip location data first (the phone camera stores GPS), resize to
about 1600 px, under 1 MB. Alt text says what the photo shows.

## Glossary

`src/content/docs/glossary.md` is generated from the New words boxes: after adding words,
run `python3 scripts/glossary.py` in `site/`. Don't edit the glossary by hand.
