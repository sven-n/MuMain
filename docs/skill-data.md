# Skill data

The skills the game knows are data in `Data/Skills/Skills.json`, loaded at
start into the skill table; a problem in the file stops the game with a
message that names the entry and the field. The file replaces
`Skill_<lang>.bmd`. The skill editor (**Windows > Skill Editor**) saves it.

## The file

```json
{
  "formatVersion": 1,
  "skills": [
    {
      "number": 1,
      "displayName": {"en": "Poison", "es": "Veneno", "pt": "Veneno"},
      "requirements": {"level": 30},
      "energyPerLevel": 100,
      "damage": 12,
      "mana": 42,
      "distance": 6,
      "classRequirements": {"darkWizard": 1, "magicGladiator": 1},
      "type": "debuff",
      "masteryType": "poison"
    }
  ]
}
```

The entries are sorted by number. A field whose value is 0 is left out.

| Field | Meaning |
|---|---|
| `number` | The skill number the server sends (1 to 65534; 65535 is the packets' "no skill"). The table has a row for every number up to the highest one in the file; a number without an entry reads as an empty row and is no skill. |
| `name` | Optional: the name other data uses for the skill, letters and digits, used once. |
| `displayName` | The name, in every language the game has; a language without one shows the English. A name longer than 49 letters is cut. |
| `requirements` | What the hero needs to use the skill, named as the items name them: `level`, `strength`, `dexterity`, `leadership` and, for a skill without a `level`, `energy`. |
| `energyPerLevel` | For a skill with a `level`: the factor the energy it needs grows with: 20 + factor × level × 4 / 100 (10 + ... for a Dark Knight, × 3 / 100 for Summon Explosion and Requiem). Only with a `level`. |
| `damage` | The skill's damage; for a brand skill, how many seconds the skill it gives can be used. |
| `mana`, `abilityGauge` | What a cast costs: mana and AG. |
| `distance` | The range, in tiles. |
| `delay` | The cooldown, in milliseconds. |
| `masteryType` | The element whose set options raise the skill's damage: `ice`, `poison`, `lightning`, `fire`, `earth`, `wind` or `water`; left out for none (`none` is not a name). |
| `useType` | `master` a master skill, `brand` a brand, `masterTree` a master tree skill, `masterTreeCast` a master tree skill that is cast (`SKILL_USE_TYPE_*`); left out for a normal skill (`normal` reads the same). |
| `killCount` | The kills a guild or Illusion Temple skill costs. |
| `classRequirements` | The classes that learn the skill and the class stage they need, by class: `darkWizard`, `darkKnight`, `fairyElf`, `magicGladiator`, `darkLord`, `summoner`, `rageFighter`. A class that is left out can't learn it. |
| `type` | `buff`, `debuff` or `friendly` (`eTypeSkill`); left out for an attack (`attack` reads the same). |
| `buff` | The buff the skill casts, by buff number (`Data/Buffs/Buffs.json`); a master skill without one casts the buff of the base skill it builds on. Left out for none. |
| `icon` | The icon the HUD draws: `{"atlas": "skill2", "column": 3, "row": 8}`, an atlas (`skill1`, `skill2`, `skill3`, `command`: 12 x 9 cells; `master`: 25 x 18) and a cell. Left out, the HUD picks the icon by its rule for the skill number. |

A master skill's place in the master skill tree (its rank, the skill it builds on and its icon) is in
`Data/Skills/MasterSkills.json`.

A number or a name used twice, an unknown class, a value out of its field's range or a
field of the wrong form stops the game. A field the game doesn't know, a text in
a language the game has no texts in and a name longer than 49 letters (it is
cut) are warnings. All of them go to the log and show in the editor's Data Checks
(area **Skills**, [dev-editor.md](dev-editor.md#data-checks)).
## Master skills

`Data/Skills/MasterSkills.json` holds what belongs to a master skill only, as
OpenMU keeps it apart from the skill (`MasterSkillDefinition`): its place in
the master skill tree and what it adds to the buff its skill casts. The skill
itself (its name, needs, cost and the buff it casts) is in `Skills.json`.

```json
{
  "formatVersion": 1,
  "masterSkills": [
    {"skill": 420, "rank": 4, "brand": 28, "magicIcon": 120, "raises": "greaterDamageBonus", "how": "multiply"},
    {"skill": 422, "rank": 5, "brand": 420, "magicIcon": 122, "raises": "greaterDamageBonus", "how": "multiply",
     "extendsDuration": true}
  ]
}
```

The entries are sorted by skill. A field whose value is 0 is left out.

| Field | Meaning |
|---|---|
| `skill` | The skill number, a skill of `Skills.json`. |
| `rank` | The rank in the master skill tree (1 to 255). |
| `brand` | The skill the tree needs learned before this one; the HUD's brand tooltip names it. |
| `magicIcon` | The icon in the master skill atlas (25 per row), which the HUD also takes for a master skill that is cast. |
| `raises`, `how`, `extendsDuration` | What the skill adds to the buff its skill casts ([buff-data.md](buff-data.md#master-skills)). |

No editor tool writes `MasterSkills.json` yet; the Skill Editor edits
`Skills.json` only.

## Master skill tree

`Data/Skills/MasterSkillTree.json` lays out each class's master skill tree,
one entry per node, sorted by class and index:

```json
{
  "formatVersion": 1,
  "nodes": [
    {"classes": ["darkKnight"], "index": 1, "skill": 300, "requiredPoints": 1, "maxLevel": 20, "arrow": 4,
     "defaultValue": 12.04}
  ]
}
```

| Field | Meaning |
|---|---|
| `classes` | The classes whose tree has the node: `darkWizard`, `darkKnight`, `fairyElf`, `magicGladiator`, `darkLord`, `summoner`, `rageFighter`. |
| `index` | The node's place in the tree (1 to 255), unique per class. The server names a learned node by it. |
| `column` | The column, 0 to 2 from the left; left out for 0. |
| `skill` | The master skill of the node, a skill of `Skills.json`. Its rank comes from `MasterSkills.json`. |
| `requiredPoints` | The master level points one level costs. |
| `maxLevel` | The highest level. |
| `arrow` | The arrow the tree draws from the node; left out for none. |
| `requiredSkills` | Up to two skills that need level 10 before this node can be learned; left out for none. |
| `defaultValue` | The value the tooltip shows before the skill is learned; -1 for a tooltip without a value. |

`Data/Skills/MasterSkillTooltips.json` holds the tooltip texts of the nodes,
one entry per skill and its `classes`, sorted by skill. The texts are printf
formats in every language, shown in the player's language and in English
where it has none:

| Field | Meaning |
|---|---|
| `levelLine` | The rank, level and highest level, e.g. `Rank %d, Skill Level: %d/20`. |
| `effect` | What the skill does, with its value (`%0.2f`); `#` starts a new line. |
| `pointsLine` | The points one level costs. |
| `brandRequirement`, `rankRequirement`, `firstSkillRequirement`, `secondSkillRequirement` | The requirement lines, without values. |

A text has at most 63 characters and three numbers (`levelLine`) or 255
characters and two numbers (the others); a number is `%d`, `%f` or another
whole number or float conversion, without a width and with at most one digit
of precision (`%0.2f`). An English text outside these limits stops the game,
a translation outside them is left out with a warning. A node or tooltip
twice for one class, an unknown class and a value out of its range stop the
game too. No editor tool writes these files yet.

`tools/convert_master_skill_tree.py` converts a Season 6 `MasterSkillTreeData.bmd`
and `MasterSkillTooltip_<lang>.bmd` into these files.

Checks across the files: an entry for a number without a skill in
`Skills.json`, an attribute that is no power-up of the buff the skill casts
(`buff` in `Skills.json`, of the skill or a base skill below it) and a skill
twice are problems of `MasterSkills.json`. An item's `skill`, the
`skillName:`/`skillMana:` values of its tooltip lines and a buff's
`cancelSkill` that name no skill of `Skills.json` are errors. They show in the
editor's Data Checks, area **Skills** (the buff checks of the master skills in
area **Buffs**).

## Compared with the original client

- The original client read the skills from `Skill_<lang>.bmd`, one file per
  language, in English, Portuguese and Spanish, each with all 650 records.
  The JSON has one entry per skill and the names in every language.
- The Portuguese and Spanish files were older copies: their Summon Goblin and
  Summon Soldier needed other energy, Energy Ball another level, and about
  forty names longer than 32 letters ran into the record and overwrote the
  level, damage, mana and range of their skill. The file takes every value
  from the English one; a player's language no longer changes a skill.
- The Portuguese and Spanish names were written in Windows-1252 and read as
  UTF-8, so every accented letter showed wrong; the JSON is UTF-8.
- The class requirements were seven columns in a fixed order; the JSON names
  the classes.
- The records' duty classes, item skill flag and damage kind
  (RequireDutyClass, ItemSkill, IsDamage) are gone: the client never read them.
- The master skill tree came from `MasterSkillTreeData.bmd`, a fixed table of
  512 nodes, and its tooltips from `MasterSkillTooltip_<lang>.bmd`, of which
  the client read only the English one. The JSON has no fixed size, and the
  tooltips show in the player's language.
- Some Rage Fighter tooltips wrote `%0.2` without its conversion letter, so the
  client printed garbage instead of the value; the JSON has `%0.2f`. The
  Portuguese texts that wrote `%0,2f` are left out.
