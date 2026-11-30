# TALENTS screen: mockup prompt (D042)

The owner asked for a prompt to paste into an image model to mock up a clearer TALENTS screen. Paste everything inside the box. The facts it relies on are listed below it, so the prompt can be edited if the game changes.

```
Design a mockup of a single game screen for a Game Boy Advance Pokémon fan game, in the
pixel-art UI style of Pokémon Emerald (2004). The image should look like a real GBA screenshot:
exactly 240 x 160 pixels, shown scaled up 4x with crisp, nearest-neighbour pixels. Use Emerald's
menu look: white panels with dark navy rounded frames, a dark blue-grey backdrop, and the small
pixel font of Emerald's menus. Use only a few colours per panel, as the GBA does.

The screen is "TALENTS": a skill tree showing how one Pokémon (Charmander, Lv 24) grows. Every
Pokémon has three roles, each with its own colour:
- Assault (red): attacking moves.
- Defence (blue): guarding and countering moves.
- Tactics (green): status, trap and support moves.

The tree must make PROGRESSION ALONG A MOVE LINE obvious. A move grows into a stronger move
along a line, for example Ember → Flame Burst → Flamethrower → Fire Blast. Show each line as a
chain of small node boxes joined by connector lines or arrows. Lines are grouped by role, and
some lines fork: at a fork the Pokémon follows its strongest role, and the other way stays
"not taken".

Show these node states clearly and differently:
- Reached: move name in full colour, solid node.
- Next to unlock: outlined or glowing node with its name.
- Locked (future): grey node showing only "???" (no level on the node itself).
- Not taken (the other side of a fork): faded or crossed out.
- Ability nodes: a different shape (for example a diamond or star), e.g. "Solar Power".

Layout, top to bottom:
1. Header strip: "CHARMANDER  Lv 24   Leaning: Assault", and three short role bars with values
   (Assault 96, Defence 30, Tactics 22).
2. The tree area (most of the screen). Level runs top to bottom (or left to right), with faint
   level markers at the edge ("Lv 15", "Lv 30", "Lv 45"). The three role groups sit side by side,
   each headed by its coloured role name, with a little space between each header and the
   divider line under it.
3. Details box at the bottom, for the node under the cursor (a small hand or arrow cursor):
   "Flamethrower (Assault). Needs Lv 31, Assault 96/100, mastery 3/5."

Example content:
- Assault: Ember (reached) → Flame Burst (reached) → Flamethrower (next) → ??? (locked).
  Scratch (reached) → Slash (reached) → ??? (locked).
- Defence: Defense Curl (reached) → a fork into Protect (taken) or Endure (not taken).
- Tactics: Growl (reached) → Smokescreen (reached) → ??? (locked).
- Abilities: Blaze (reached, Assault) → ??? (locked).

Make three variations side by side:
A. Vertical lines: each move line runs down the screen in its role's column.
B. Horizontal lines: each move line is a row running left to right, rows grouped by role.
C. Your own best idea for a GBA-sized tree where the lines read at a glance.

Keep the text legible at GBA resolution: at most about 9 characters per node (abbreviate, e.g.
"Flamethr."), and no more than about 12 visible nodes; the tree scrolls.
```

## Facts behind the prompt (current game rules)
- Three roles: Assault, Defence and Tactics. Role affinity runs 0–255 per role, 510 in total.
- A node opens with its level, its role's affinity (by level: 0 up to Lv 15, 40 to Lv 30, 100 to Lv 45, 180 beyond), and mastery pips on its branch (1, 3, 5, then 7).
- At a fork, the leading role picks the path. The other path is not taken.
- A Pokémon's ability is its latest unlocked ability node.
- Screen: 240 × 160 pixels, 8 × 8 tiles, 16-colour palettes.
