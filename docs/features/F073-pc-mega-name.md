# F073 — PC box panel names a Mega in full
Status: BUILT (PR pending)
Dependencies: F034c (Mega names), F044 (Mega Rapidash)
Owner decision IDs: none new (owner playtest, 2026-12-22: the PC box data panel doesn't show Rapidash as Mega)
Branch / commit: `claude/pc-box-mega-name` from main 492b6d9b

## Objective and scope
A Mega form's species name is its base's, so the PC's data panel (left, under the picture) showed a Mega Rapidash as "Rapidash" on both lines. Now:
- the species line reads "/Mega Rapidash" for any Mega;
- the name line reads "Mega Rapidash" for a Mega that was never nicknamed (a nicknamed Mega keeps its nickname), as the party and battle already do.
A name too wide for the 72-pixel panel, even in the narrowest font, is shortened to "M.Charizard X" (the party screen's rule), via `Ascension_EvolvedFormNameToFit`. The species line is now sized by its own text (it was sized by the name line's).

## Explicit exclusions
No change to stored names or to other screens.

## Acceptance criteria
- [x] Full form name when it fits, "M." when not, non-Megas unchanged (test).
- [ ] Owner playtest: a Mega in the PC shows "Mega Rapidash" / "/Mega Rapidash".

## Technical approach and risks
`SetDisplayMonData` in `src/pokemon_storage_system.c` (both party and box branches share the text step). Widths come from the window template, as the window may not exist yet. Risk: none beyond the panel's text.

## Automated tests and regression
`test/ascension/mega_names.c` ("the PC panel's form name"); the full suite.

## Manual playtest
1. Get a Mega Rapidash (Lab LAB-023 or debug Give), deposit it in the PC.
2. Hover it in the box and in the party list: "Mega Rapidash" and "/Mega Rapidash". A Mega Charizard X reads "M.Charizard X" where the full name does not fit.
3. Nickname it: the name line shows the nickname, the species line still "/Mega Rapidash".

## Resource budgets and save compatibility
No save change.

## Rollback
Revert the PR.

## Evidence and acceptance
See the PR.
