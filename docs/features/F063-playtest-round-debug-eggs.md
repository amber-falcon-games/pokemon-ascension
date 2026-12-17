# F063 — Playtest round (grove name, Mega names) and debug Find egg / Role points
Status: IN REVIEW
Dependencies: F035b (Hollow Grove), F060 (0.11.0 playtest fixes), F037 (debug give tools), F027 (role affinity)
Owner decision IDs: D112 (0.11.0 playtest), D115 (this round)
Branch / commit: `claude/f063-playtest-round`

## Objective and scope
The owner's next playtest notes (2026-12-16) and the requests that came with them:

1. **Route 101 has two entrances to the secret area.** The second, the north gap, was planted over
   in F060 (commit 76d8a33da3, merged in PR #114 at 16:44). A fresh main ROM has one entrance, the
   lower gap at rows 14–15. This was checked headlessly: the woodland's top-right corner is closed.
   Nothing to change; the owner's ROM predates the merge.
2. **The secret area is also called "Route 101".** The woodland gets its own map section,
   `MAPSEC_HOLLOW_GROVE` ("HOLLOW GROVE", the name the quest docs and the debug checkpoint use).
   On the region map it shows in Route 101's square. Its name now pops up on entry, as other places'
   names do: `show_map_name` was off, and nothing recorded why.
3. **"Rapidash spent energy to retreat" for a Mega Rapidash.** Energy-battle messages
   (`LabQueueMessage`: retreat, guard, counter, trap, element) now use the display name
   ("Mega Rapidash") as the battle's own messages do, except while the Mega Evolution is announced.
4. **Move list padding.** This was already in F060. A screenshot from the fresh main ROM is sent to the owner;
   further spacing waits for their call.
5. **Mega Rapidash icon and back sprite.** This needs new art (ChatGPT prompts given to the owner). The
   current back sprite stays until the new image arrives. **Icon done:** the owner's two-frame icon art
   (`graphics/pokemon/rapidash/mega/source/icon.png`) is now what `f044_sprites.py` turns into the party
   icon (shared icon palette 3, unchanged). **Back done:** the owner's over-the-shoulder art from a
   prompt modelled on Rapidash's own back sprite (`source/back.png`) is the back sprite, scaled to
   64×64 at the same framing as Rapidash's. The Mega palette now includes the back's colours, so the
   front, icon and overworld were re-indexed (same art); Solarush and Rapidashite are byte-identical.
   Checked headless in LAB-023 (Mega Evolve on turn 1): the back sits where Rapidash's does.
6. **Debug "Find egg…"** (Give X…): type part of a name, then pick from the Pokémon that hatch from
   Eggs (regional forms marked A/G/H/P). For a Pokémon without a talent tree, pick its ability
   (hidden one marked "(H)"). Then add up to four of its egg moves, one at a time, or choose Done.
   The Egg carries the moves as the Day Care leaves inherited ones (`Ascension_GrantInheritedEggMoves`).
   A Pokémon with a talent tree takes its ability from its tree's ability nodes (D039-2). Its
   ability question is skipped and the closing message says which ability it will have.
7. **Debug "Role points…"** (Party > Edit Pokemon): choose a party Pokémon. Each pick steps a role's
   points to the next talent gate (0 → 40 → 100 → 180 → 255 → 0), within the 510 total, so role-gated
   nodes (Counter, Omniyena's evolution) can be tested without battling.

## Explicit exclusions
- No new ability override for talent-tree Pokémon (a stored override would be a gameplay and save
  change; DECISION raised to the owner).
- No change to the move list spacing until the owner has seen the current one.

## Acceptance criteria
- [x] The woodland's map section is HOLLOW GROVE; Route 101 keeps ROUTE 101; the build passes.
- [x] An energy-battle message about an un-nicknamed Mega names it "Mega <species>".
- [x] Find egg lists, picks and gives an Egg with chosen egg moves (unit test + headless run).
- [x] Role points steps a role through the gates (unit test).
- [ ] Owner playtest: grove name on entry, retreat message, Find egg, Role points.

## Technical approach and risks
- `MAPSEC_HOLLOW_GROVE` is appended after `MAPSEC_TRAINER_HILL`, so every existing map section
  keeps its value. `MAPSEC_NONE` moves from 0xD5 to 0xD6. A Pokémon whose met location was stored
  as `MAPSEC_NONE` (none known in this game) would now read as met in Hollow Grove.
- Find egg reuses the Find item search screen with its own title.

## Automated tests and regression
- `./scripts/test.sh test/ascension/debug_give.c`
- `./scripts/build.sh`

## Manual playtest
`./scripts/play.sh`, then:
1. Hollow Grove: R+START → Checkpoints → Relic: Hollow Grove, then walk left through the gap. Expect a
   "HOLLOW GROVE" name popup and a single way in.
2. Retreat name: in an energy battle with a Mega (Give X… → Mega kit… → Rapidashite), Mega Evolve,
   then switch out. Expect "Mega Rapidash spent energy to retreat."
3. Find egg: R+START → Give X… → Find egg… → type "eev" → Eevee → pick Wish, Curse → Done.
   Expect "Got a Eevee Egg with 2 egg move(s)" and its ability. Hatch with Party → Hatch an Egg and check its moves.
4. Role points: R+START → Party… → Edit Pokemon → Role points… → choose a Pokémon → pick Defence
   until it reads 100.

## Resource budgets and save compatibility
No save layout change. New map section value 0xD5 for Pokémon caught in Hollow Grove after this
build (older builds show them as met in an unknown place).

## Rollback
Revert the branch's commits; the woodland returns to MAPSEC_ROUTE_101.

## Evidence and acceptance
See PROJECT_STATUS.md for commands, results and build hash.
