# Buff data

The buffs and debuffs the game shows are data in `Data/Buffs/Buffs.json`,
loaded at start; a problem in the file stops the game with a message that
names the entry and the field. The file replaces `BuffEffect_<lang>.bmd`.
The design and the steps still to come are in
[the buffs design](superpowers/specs/2026-11-08-buffs-design.md).

## The file

```json
{
  "formatVersion": 1,
  "buffs": [
    {
      "number": 6,
      "name": "infinityArrow",
      "kind": "buff",
      "group": 6,
      "displayName": {"en": "Infinity Arrow", "es": "Flecha Infinita", "pt": "Flecha do Infinito"},
      "description": {"en": "Arrows are not consumed.", "es": "Las flechas no se consumen."},
      "family": "infinityArrow",
      "cancelSkill": 77
    }
  ]
}
```

| Field | Meaning |
|---|---|
| `number` | The effect number the server sends (1 to 255); the icon is the one of that number. The game shows buffs 1 to 205 only (`eBuff_Count`); a higher number is a warning. An effect number the server sends that has no entry gets no icon or tooltip, and none of the effects the game starts when a buff arrives (its countdown, its arrival effects); checks of whether a character has the buff still see it. |
| `name` | The name other data uses for the buff: letters and digits, used once. |
| `kind` | `buff` or `debuff`. On the buff strip, buffs come first and debuffs last. |
| `group` | Buffs of one group are the same kind of effect. The cash shop asks before an item replaces an active buff of its group. |
| `displayName` | The name in the tooltip, in every language the game has; a language without one shows the English. |
| `description` | The tooltip lines under the name, separated by `\n`; left out for none. A buff with power-ups shows its value lines instead when it has none (see "The buff tooltip"), so a description is for what the lines can't say: a switch without a number (Seal of Mobility), a condition ("Only in Vulcanus") or a buff without values (Poison). |
| `item` | The item that gives the buff (`group`, `number`); left out for none. The item's tooltip shows the buff's values and duration (see [Values](#values)). Moving the item in the item tools does not move this link yet (the Buffs tool will); the buff then names a missing item, an error. |
| `duration` | How long the buff lasts in seconds, in the [value format of the item options](item-data.md#item-options) (`{"values": 1800}`, without `per` terms), when the server sends no time; left out when only the server knows it. Only an item buff's countdown uses it. |
| `powerUps` | What the buff raises, in their order: each an `attribute` and its value in the item options' format under `add`. `addFinal` and `percent` are read, but the client adds every value as `add` (a warning). See [Values](#values). |
| `family`, `tier` | Buffs of one family are tiers of the same buff: when several are on, the buff strip shows only the highest tier. `tier` is left out for 0, the lowest. The Rage Fighter's party buffs are found by family: any tier of `increaseHealth` or `increaseBlock` gets the aura light, the MU Helper's recast check and the character window's boosted line. |
| `hidden` | `true`: the effect gets no icon on the buff strip. |
| `showTime` | `false`: no time bar, countdown or time line for the buff, even when the server sends its time. Left out, the buff shows its time. The shipped file shows it for the 48 buffs the Season 6 client kept a time for (items, seals, scrolls, elixirs, Expansion of Wizardry), for Expansion of Wizardry's master skill buffs (138, 139) and for the item buffs with a duration it left out (104, 115 to 118). It hides it for the others, skill buffs like Greater Defense among them. |
| `cancelSkill` | A right-click on the icon asks to cancel the buff and sends this skill to the server. The server decides whether it may be cancelled; OpenMU allows it for Infinity Arrow and Expansion of Wizardry and their strengthened tiers (skills 77, 441, 233, 380, 383). |

A number or a name used twice, one tier of a family used twice, or a family of
buffs and debuffs stops the game. An item the item list does not have is an
error: the buff gets no duration or values from it. A field the game doesn't
know, a text in a language the game has no texts in, and a name longer than 49
letters (it is cut) are warnings. All of them go to the log and show in the
editor's Data Checks (area **Buffs**, which checks `Data/Skills/MasterSkills.json`
and `Data/Buffs/BuffTexts.json` too,
[dev-editor.md](dev-editor.md#data-checks)).

## Values

The values and durations of the 45 buffs that items give (scrolls, elixirs,
seals, the Jack O'Lantern and cherry blossom items, talismans) are Webzen's
Season 6 numbers, as the item add option table (`ItemAddOption.bmd`) has them.
The file is unchanged, but the client reads only its guardian (380) options
now; a test checks that every item buff keeps its row. The character stats, the
Scroll of Battle's critical damage rate, the countdown of an item buff without
a time from the server and the item tooltips read them from here; an item's
tooltip shows its buff's first value as `{addOptionValue1}`, the second as
`{addOptionValue2}` and its duration as `{addOptionDuration}`.

```json
{"number": 45, "name": "scrollOfDefense", "kind": "buff", "group": 68,
 "item": {"group": 14, "number": 73},
 "powerUps": [{"attribute": "defenseBase", "add": {"values": 60}}]}
```

- **Attributes.** OpenMU's attribute names in camelCase where OpenMU has the
  attribute (`defenseBase`, `attackSpeedAny`, `experienceRate`), else a name
  of Webzen's add option (`disableExperience`, `mobility`,
  `vulcanusItemDropRate`, `partyExperienceBonus`, `vitalityBonus`). The list
  is `BuffAttributes.h`; another name is an error. A `per` term on a hero
  attribute the client doesn't read is a warning: the term adds nothing.
- **The character stats.** They add up the power-ups of all the hero's buffs
  by attribute: physical damage `physicalBaseDmg` and `baseDamageBonus`,
  wizardry `wizardryBaseDmg` and `baseDamageBonus`, defense `defenseBase`,
  the stats `totalStrength`, `totalAgility`, `totalVitality`, `totalEnergy`
  and `totalLeadership`. A new buff with one of them counts without code; a
  debuff doesn't: a value only raises its attribute, and the format has no
  decrease yet, so the stats don't count a debuff's power-ups, and they are a
  warning (an item's tooltip still shows them). The
  Seal of Strength (13/96) counts this way; the original client had no check
  for it, so its +50 damage and +60 defense never showed. Elixirs of different
  stats add up too, where the old checks counted only the first of them;
  OpenMU lets a character have one elixir at a time, so nothing changes there.
  The Scroll of Battle adds `criticalDamageChance` the same way.
- **The Christmas buffs still in code.** The Santa NPC's event buffs
  (Blessing of Xmas, Strength of Santa, Defense of Santa) are still added by
  their own checks in `ZzzInfomation.cpp` and have no `powerUps` yet. A
  power-up given to one of them counts twice unless the same change removes
  those checks.
- **Numbers.** As Webzen's data gives them: a rate in percent
  (`experienceRate` 150 is 150 %), the auras' value per level of the hero
  (`{"values": 0, "per": [{"attribute": "level", "times": 10}]}`). Each is one
  number: a list (`[1800]`) is one value per item level, and a buff has none,
  so a list stops the game.
- **No duration.** The cash shop's scrolls and seals (Scroll of Quickness,
  Scroll of Defense, Seal of Wealth) have none: Webzen's server takes their
  time from the purchase, so only the time the server sends shows.
- **OpenMU.** OpenMU stores some of these another way or with other numbers:
  the Scroll of Defense and Jack O'Lantern Cry as final defense (+30 and +50),
  Jack O'Lantern Blessings for 32 minutes, Gladiator's Honor for 30, the cash
  shop's items for 30. The planned sync with the server compares them.

## Skill buffs

The 19 buffs a skill casts that OpenMU defines (Greater Damage and Defense,
Soul Barrier, Critical Damage Increase, Infinity Arrow, Swell Life, Damage
Reflection, Berserker, Expansion of Wizardry, the Rage Fighter's Ignore
Defense, Increase Health and Increase Block, and their master skill versions)
have `"valuesFrom": "caster"` and OpenMU's numbers (its effect initializers,
`VersionSeasonSix/SkillsInitializer.cs`). The skill tooltip shows them with the
hero as the caster; nothing else reads them yet.

```json
{"number": 5, "name": "criticalDamageIncrease", "valuesFrom": "caster",
 "duration": {"values": 60, "per": [{"attribute": "totalEnergy", "divisor": 10}], "maximum": 180},
 "powerUps": [{"attribute": "criticalDamageBonus", "add": {"values": 0, "per": [
   {"attribute": "totalEnergy", "divisor": 30}, {"attribute": "totalLeadership", "divisor": 25}]}}]}
```

- **Numbers.** As OpenMU writes them: decimals and negatives (`0.10`, `16.8`,
  `-0.4`), `times` and `divisor` too, summed as decimals and cut to a whole
  number only where one shows, so the tooltip equals the server. The tooltip
  cuts each gray part of a flat value on its own too, so the parts can add up
  to a little less than the white total, which is cut once (Critical Damage
  Increase at 2000 energy and 1510 command: +66 and +60 under +127, of
  66.7 and 60.4). An owner's
  buff (an item) keeps whole numbers. `maximum` stops a value or a duration;
  the master skills' parts come after it. A caster's duration may have `per`
  terms; an owner's may not.
- **Units.** Each attribute in `BuffAttributes.h` is flat (`criticalDamageBonus`
  126) or a fraction OpenMU keeps as one (`soulBarrierReceiveDecrement` 0.30),
  which the tooltip shows in percent. `criticalDamageChance` stays in percent,
  as the Scroll of Battle has it. `maximumWizBaseDmgIncrease` stands for
  OpenMU's x1.0 placeholder that a master skill raises; it is no OpenMU name.
- **Terms.** A term reads the caster's `level`, `totalLevel`, `masterLevel`,
  `totalStrength`, `totalAgility`, `totalVitality`, `totalEnergy`,
  `totalLeadership`, `totalStrengthAndAgility`, `maximumMana`,
  `nearbyPartyMemberCount`: the party members the client sees, the hero not
  counted, like OpenMU's count of the members in the caster's view, or
  `defenseRatePvm`: the defense rate the character window shows before buffs.
- **Chains.** Berserker's class rules multiply one power-up by another:
  `"multipliedBy": "berserkerManaMultiplier"` multiplies a power-up by that one
  (the physical damage bonus), `"valueOf"` adds that one's value to its own
  (the curse multiplier), or the values of a list of them (the wizardry
  multiplier adds the mana and the proficiency multipliers). Both name other
  power-ups of the same buff; one that leads back to where it starts stops the
  game. The proficiency multiplier, which Berserker Proficiency (470) raises,
  also multiplies the final wizardry and curse damage, so it has a line of its
  own. Berserker's
  defense rule (`ClassSummoner.cs`) is left out until it is checked in game.
- **The character stats** don't sum a caster's buff like the others: only
  the server knows the caster's attributes. The character window reads the
  server's values for Critical Damage Increase, Expansion of Wizardry,
  Increase Health, Increase Block and Berserker's damage (see "What the server
  sends"), and its own formulas for the hero only on a server that sends none.
- **No values.** Buffs OpenMU doesn't define have none: 9 Swell Mana and the
  next-season skills' 136, 140, 142 and 149. 143, 150 and 151 are strip
  entries; skills 441, 469 and 470 cast 6 and 81, as OpenMU does (`buff` in
  `Data/Skills/Skills.json`).
- **Texts.** The tooltip lines come from `Data/Buffs/BuffTexts.json`, in the
  format of the item option texts: a value line per attribute
  (`"criticalDamageBonus": "Critical damage +{value}"`), a label per term
  attribute (`"termTotalEnergy": "energy {value}"`), and `duration`, `base`,
  `seconds`, `maximum`, `ruleDivisor`, `ruleTimes` and `dependsOnCaster`. An
  attribute without a text shows no lines (Infinity Arrow's arrow use, which
  the tooltip's banner already says). Every text is in all 12 client
  languages.

## What the server sends

OpenMU sends the open source client an extended C1 07 for each effect on the
hero (MUnique/OpenMU#1476): at its start, a recast and a shortened time, the
seconds left and the effect's finished values, each named by OpenMU's
attribute id. The others and the end come as the short C1 07.

- **Ids.** `BuffAttributes.h` holds OpenMU's id of each attribute that OpenMU
  has (`Stats.cs`); `maximumWizBaseDmgIncrease` carries that of
  `MaximumWizBaseDmg`, which it stands for. A value of an id the list lacks,
  or of a kind the client doesn't know, is left out and named once in
  `MuError.log`.
- **Time.** The sent seconds win and restart the buff's time; 0 means the
  server sends no time for the buff (its admin turned it off on the "Effect
  times" page), so the buff shows none. A server without the extended packet
  sends a time only for item buffs (0x2D); without one, an item buff counts
  down its `duration`. Each buff keeps its own time, by its number. Its last
  minute counts down in seconds. Times and values the server sent reset
  when the hero joins a world (login, character switch, another server).
- **Values.** They count only for buffs whose values come from the caster:
  the buff tooltip and the character window read them, a factor (OpenMU's
  Multiplicate, 1.22) as what it adds (22 %). Berserker's are chained as its
  entry says (the damage bonuses times the mana multiplier). Item buffs keep
  their own numbers, since OpenMU counts some at another step (Scroll of
  Defense: base defense +60 here, final defense +30 there).
- **Units.** An attribute OpenMU keeps in another unit converts with its
  `openMuScale` in `BuffAttributes.h`: the critical damage chance is a
  fraction there (0.2) and a percent here (20).
- **Maximums.** A sent value stops at its power-up's `maximum` where OpenMU
  applies it outside the effect (Berserker's life decrement at -10 %); where
  a master skill raises the attribute, the value is the base stopped at its
  maximum plus the master part, and passes the maximum.
- **The character window** sums an attribute's sent values over the hero's
  buffs whose values come from the caster, so the master skills' buffs (138,
  139, 155) count like their base skills': critical damage, the minimum
  wizardry damage, vitality, Increase Block's defense rate (a flat value in
  OpenMU, a percent in the client's own formula) and Berserker's damage.
  Without sent values it keeps the original client's formulas for the base
  buffs. Not read yet: the maximum wizardry damage factor (138, 139), the final
  defense (154) and the critical damage chance (139, 148) of the master skills'
  buffs.
- **Two parts.** Where an effect adds to an attribute before and after its
  factors, the server sends both parts (an AddFinal and then an AddRaw value),
  and the tooltip and the window add them up. An attribute's `rawPartTimes` in
  `BuffAttributes.h` names the hero attribute OpenMU multiplies the AddRaw part
  by: Increase Block's master skill buffs (153, 154) send a flat 52 and 0.44 of
  the defense rate, 316 at a defense rate of 600. An AddRaw value without an
  AddFinal one of its attribute isn't multiplied: OpenMU before
  MUnique/OpenMU#1637 sends both parts added up as one AddRaw value (52.44),
  which the client shows as it came. So a server whose admin removed the flat
  power-up of 153 or 154, which then sends 0.44 alone, shows about +0. The
  client's defense rate
  leaves out a debuff that lowers it (OpenMU's `DecreaseBlockEffectInitializer`),
  so while one is on the client shows a little more than the server counts (316
  instead of 307 under one that takes 20). It also leaves out the shield mastery
  master skills (OpenMU's `BonusDefenseRateWithShield`: Grand Master, High Elf
  and Lord Emperor, who get the buff in a party), so with one and a shield the
  client shows a little less.

## The buff tooltip

The tooltip of a buff icon shows its name, its value lines and its time:

- a buff whose values come from the caster: a line per value the server sent
  ("Critical damage +136"); without them its lines with "?" and the gray
  "The value depends on its caster", leaving out the parts only a master
  skill fills;
- another buff with a `description`: the description;
- another buff with power-ups: a line per power-up with its number from this
  file ("Defense +60"), so a changed number shows in every language.

## The time on the strip

A buff icon with a known time gets a bar under it (unless its `showTime` is
`false`), as wide as the icon and 2 dp tall, in the gap between the rows: 1 dp
under the icon in the legacy theme, right under the modern theme's 1 dp icon
border (22 dp wide there). It empties from right to left with the time left: green for a buff,
red for a debuff (the tokens `buff-bar`, `debuff-bar` and `buff-bar-empty` in
each theme's `tokens.ini`). A buff without a known time has no bar. In its
last seconds the icon darkens a little (`buff-countdown-shade`) and shows the
whole seconds left (8, 7, 6 ...). The player picks under how many seconds in
the options window's Interface tab, "Buff countdown" (Off, or 5 to 30 s; `[UI]
BuffCountdownSeconds` in `config.ini`, 10 by default).

The server decides which times it sends (OpenMU's Effect times page,
`SendDuration` per effect) and this file which times the client shows: a time
the server sends for a buff whose `showTime` is `false` stays hidden. An admin
who turns a time on in OpenMU ships the same change in the players'
`Buffs.json`.

## Master skills

`Data/Skills/MasterSkills.json` says, per master skill, what it adds to the
buff its skill casts, in OpenMU's shape (`AddMasterSkillDefinition`). The file
also holds the master skill's place in the tree; its format is described in
[skill-data.md](skill-data.md#master-skills).

```json
{"formatVersion": 1, "masterSkills": [
  {"skill": 422, "raises": "greaterDamageBonus", "how": "multiply", "extendsDuration": true},
  {"skill": 441, "raises": "attackDamageIncrease", "how": "add"}]}
```

- **The value** is the one the server sends for the hero's skill level
  (`CSkillTreeInfo::GetSkillValue`): a percent where OpenMU divides by 100.
- **`how`**: `add` adds it (a fraction's attribute takes it as a percent, so 10
  adds 0.10, and an attribute with a `rawPartTimes` takes it as a percent of
  that hero attribute, so Increase Block's 569 adds 44 % of the defense rate);
  `multiply` multiplies the value by 1 + value / 100, several of
  them adding up to one factor as OpenMU sums them (Greater Damage's 420 and
  422). `extendsDuration` adds the value in seconds to the duration.
- **Which count.** The tooltip of a skill counts the learned master skills from
  that skill down to its base skills (422, 420, 28), as OpenMU counts the cast
  skill and its base skills, after the value's maximum.
- **The buff** a master skill adds to is the one its skill casts: the `buff`
  of the skill in `Skills.json`, or of a base skill below it.
- **Checks.** A skill twice stops the game; an attribute that is no buff
  attribute and an attribute that is no
  power-up of the skill's buff are errors; an entry that adds nothing is a
  warning.
- **Not yet.** Soul Barrier's extra mana toll per level of its strengthener is
  OpenMU code (`SoulBarrierStrengSkillAction.cs`), not data, and the tooltip
  leaves it out.

## Compared with the original client

- The original client read the buff names and descriptions from
  `BuffEffect_<lang>.bmd`, which existed only in English, Portuguese and
  Spanish. The Portuguese and Spanish files were written in Windows-1252 and
  read as UTF-8, so every accented letter showed wrong; the JSON is UTF-8.
- Descriptions were never formatted: "%%" showed as two percent signs.
- The buff strip's tiers, hidden effects and right-click cancels were written
  in code (`BuffStrip.cpp`).
- A right-click on the strengthened Infinity Arrow and Expansion of Wizardry
  (buffs 143, 138, 139) cancelled nothing: the code knew only the first tier's
  skill.
