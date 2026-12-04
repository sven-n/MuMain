# Item data

All item definitions (names, size, slot, stats, requirements, tags and
rules) live in JSON files in `src/bin/Data/Items/`, one file per item
group; the item models are in `src/bin/Data/Items/Models/` (see
[Item models](#item-models)). The client loads them once at startup into an in-memory item
database; `Item_<lang>.bmd` is no longer read by the game.

The data matches OpenMU's `ItemDefinition` where both sides have the same
fields, so it can be exchanged with the server (see [Item Sync](#item-sync)).

---

## Files

| File | Group |
|---|---|
| `Group00_Sword.json` … `Group15_Etc.json` | 0–15, named after the `ITEM_GROUP_*` constants |
| `Stats/ItemStats.json` | What the + level, excellent options, ancient sets and option level add to the stats and requirements; see [Item stats by level](#item-stats-by-level) |
| `Tooltips/Tooltip.json` | The item tooltip's shared texts and layouts: which stat and requirement lines a tooltip shows; see [Tooltip layouts](#tooltip-layouts) |
| `Tooltips/GroundLabels.json` | The looks of the item names on the ground: the label styles and the standard rules; see [Ground labels](#ground-labels) |
| `Tooltips/NameCases.json` | The cases each language declines item names in, for texts that name items with a case; see [Name forms](#name-forms) |
| `Options/*.json` | The option definitions, one file per option group (luck, the additional option and the excellent options so far); see [Item options](#item-options) |
| `Options/OptionRules.json` | Not read by the game: which option definitions an item's data gives it, for the editor; see [Option rules](#option-rules) |
| `Tooltips/OptionTexts.json` | The texts of the options' tooltip lines; see [Item options](#item-options) |
| `Sync/KnownDifferences.json` | Not read by the game: the differences from the server that MuEditor's Item Sync marks as wrong in the client or wrong in the server; see [Item Sync](#item-sync) |

The file name is only a convention; the group comes from the file content.

```json
{
  "formatVersion": 1,
  "group": 0,
  "items": [
    {
      "number": 5,
      "name": {
        "en": "Blade",
        "de": "Klinge",
        "es": "Espada",
        "pt": "Lâmina"
      },
      "width": 1,
      "height": 3,
      "slot": "mainHand",
      "skill": 22,
      "level": 36,
      "durability": 39,
      "damageMin": 36,
      "damageMax": 47,
      "attackSpeed": 30,
      "attackType": 1,
      "requirements": { "strength": 80, "dexterity": 50 },
      "classRequirements": { "darkWizard": 1, "darkKnight": 1, "fairyElf": 1, "magicGladiator": 1, "darkLord": 1 }
    }
  ]
}
```

- An item is identified by its group and `number` (0–511), the same as
  on the server.
- **Fields with their default value are left out.** Missing fields get the
  default: `0`/`false`, no slot (not equippable), no wing tier, no weapon
  kind, no tags,
  and the rule flags at their defaults (see [Rules](#rules)).
- Items are sorted by number and the fields always come in the same order,
  so saving unchanged data gives the same file.
- Files are UTF-8 with LF line endings.
- **The item files list every number the client uses.** An entry without
  a name (`{ "number": 73 }`) is a number the client uses without an
  item there: Sphere 4 and 5 (12,73 and 12,74) have their models and code
  names them, but there is no item for them yet. The game treats such a
  number as empty, and only its number is checked. It has no `name` key
  at all: an empty name (`"name": ""`) is an item without its English
  name and stops the start. Every number with a
  model entry has an entry here, an item or one without a name; a model
  entry without one is an error in **Data Checks** (the game runs, and a
  save is not refused). An entry
  without a name becomes an item when it gets an English name (Item
  Basics, or an import that brings the name).

### Names and translations

`name` holds the item's names by language: `en` (English, required for an
item) first,
then the translations sorted by language code. The codes are the same as
for the UI texts (`de`, `pt`, `es`, …). A plain text (`"name": "Kris"`) is
read as the English name only; saving writes the object form.

- The game shows the name in the current UI locale (options window
  → language). Items without a translation show the English name.
  Switching the language updates item names immediately.
- A name that is the same in a language (*Kris*, *Zen*) is written like the
  English one (`"de": "Kris"`), so the translations tool does not count it
  as missing.
- Logs always use the English name and the item id, e.g.
  `Short Sword (0,1)`, never a translation.

#### Name forms

Texts can name an item by its number, `{item:14,25}` (see
[Texts that name items](translation-system.md#texts-that-name-items)). In a
language that declines names a text can ask for a form, `{item:14,25:acc}`,
and the item gives it in `nameForms`, after `name`:

```json
"name": { "en": "Tear of Elf", "de": "Träne der Elfe", "pl": "Łza Elfa" },
"nameForms": { "pl": { "gen": "Łzy Elfa", "acc": "Łzę Elfa" } },
```

A name line with a text (a name at a level, written in place or a shared text,
`"@x"`) has its forms after its `text`; a line written as `{name}` uses the
item's. The cases are `gen`, `dat`,
`acc`, `ins` and `loc`; `Tooltips/NameCases.json` gives the ones each language
uses:

```json
{ "formatVersion": 1, "languages": { "de": ["gen", "dat", "acc"], "pl": ["gen", "dat", "acc", "ins", "loc"] } }
```

A missing form shows the name itself. Forms in English, in a language or case
the file does not give, or in a language the name has no text of its own in are
never shown; loading warns about them. Item Translations edits the forms.

### MU Helper pickup filters

**Pick All** collects every eligible drop. **Selected** applies the enabled
categories and Extra Items; with neither mode selected, retained filters collect
nothing. Pick All takes precedence if an older save has both modes set, matching
the original client and OpenMU's offline leveling.

Extra Items uses case-sensitive substrings of the localized inventory-style name,
including names selected by level. For example, `Box of Luck` does not match
`Heart of love`, medals or Kundun boxes that share its item id. This is not always
the ground label: summoned creatures and spirits can use different word order or
names, ancient set prefixes are omitted, and money uses `Zen +amount`. A language
change may require updating saved keywords; option words follow the UI language
too. Ordinary equipment keeps contiguous keywords such as `+7+Skill` in English.
`+N` matches the displayed name's number, not necessarily the raw source level:
Kundun tiers use their displayed numbers, while seeds and some quest items omit
their source level. Jewel and stone bundles show their count instead (`x10` to
`x30`), so a keyword such as `Bless +2` no longer matches them; `Bless x20` does. Unmapped variant levels fall back to the base
name and `+level`.

A saved keyword holds **at most 14 encoded bytes** (14 single-byte characters,
fewer when characters need multiple bytes); longer or unencodable keywords are
discarded when saving and will be absent after relog. Use short substrings such as
`Heart`, `Kundun`, `Crest` or `+7+Skill`, rather than a long full name or combined
option string. The Zen category selects money; other enabled categories and extra
keywords remain independent.

OpenMU's offline leveling reads the same saved list but uses its own rules:
case-insensitive server item-definition names, without these localized level
variants or option words. An online keyword need not select the same items offline.

### Fields

| Field | Meaning |
|---|---|
| `tags` | Categories the game code asks for, e.g. `["mount", "flying"]`; see [Tags](#tags) |
| `nameForms` | Forms of the name for texts that ask for a case, per language: `{"pl": {"acc": "Łzę Elfa"}}`; see [Name forms](#name-forms). A client-only field; the bmd import keeps it |
| `levelValues` | Values of the description's own placeholders, one per item level from +0: `{"stat": ["ENG", "STA", ...]}` makes `{stat}` "ENG" at +0 and "STA" at +1. Each value is a text with its translations (written like `name`) or a shared text (`"@name"`), without placeholders. A line that shows one is shown only at levels that have a value. The Fruits' `{stat}` is one. A client-only field; the bmd import keeps it |
| `description` | Lines the tooltip shows for the item, e.g. the Jewel of Bless's "It is used to increase your item level up to 6"; see [Descriptions](#descriptions). A client-only field; the bmd import keeps it |
| `nameLines` | How the game names the item (its tooltip, the repair window, windows, messages and ground labels) and the tooltip's name color, when not the standard name and color (see [Name lines](#name-lines)). Each is written like a `description` line without `bold` and `after` (the name is always bold and first), its text is checked like one, and its `text` and `color` may be left out. Name lines are in the item names' language (English with the options' "Translate item names" off), and a text that is empty in it keeps the standard name. A client-only field; the bmd import keeps it |
| `groundLabels` | The styles of the item's name on the ground, by level: `[{"style": "giftBoxPink", "levels": [0, 1]}, {"style": "white"}]`. The first rule whose `levels` hold gives the style; at a level none holds at, the standard rules do (see [Ground labels](#ground-labels)). A client-only field; the bmd import keeps it |
| `tooltipLayout` | The [tooltip layout](#tooltip-layouts) the item uses, a preset like `"noClassLines"` (left out: `default`; `"default"` is read as left out, and a save leaves it out). A client-only field; the bmd import keeps it |
| `tooltipLayoutChanges` | The item's own changes to its tooltip layout: `{"hide": ["blankAfterOptions"], "add": [{"after": "classLines", "lines": [{"text": ""}]}]}`, the ids of the layout lines it leaves out and the lines it adds after a line, each written like a `description` line without `after` (see [Presets](#presets)). A client-only field; the bmd import keeps it |
| `width`, `height` | Size in inventory slots |
| `slot` | Equipment slot: `mainHand`, `offHand`, `helm`, `armor`, `pants`, `gloves`, `boots`, `wings`, `pet`, `pendant`, `ring`. Left out = not equippable |
| `wingTier` | Only for wings: `small`, `first`, `second`, `third`. The wing formulas (defense, defense per level, damage increase, absorption) depend on it; excellent second and third tier wings get no extra durability, and the chaos mix knows a wing's tier from it |
| `weaponKind` | Only for weapons and shields: `sword`, `glove`, `axe`, `mace`, `spear`, `bow`, `crossbow`, `staff`, `book`, `shield`, as OpenMU's item groups 0 to 6: swords and the Rage Fighter's gloves (group 0; gloves are the items only the Rage Fighter may use), axes (1), maces and sceptres (2), spears (3), bows and crossbows (4: bows have the slot `offHand`, crossbows `mainHand`; arrows and bolts have no weapon kind), staffs, sticks and books (5: books have the slot `offHand`) and shields (6). While an item has the weapon kind its group gives, the bmd import and the item editor (also when it moves an item to another number) keep it matching the group, the slot and, in group 0, the class requirements (a group gives its kind only on that kind's slot, and in group 4 only to two-handed items), so a new weapon gets one too; a kind written in the file that differs from the group's stays as long as it differs. Which bow or crossbow a character holds (its animations, arrows and damage), the elf's arrows-only rule, a spear's reach and Impale, the shield defense set option, the bonus of leveled arrows and bolts, a staff's damage (it counts for the left hand), which right-hand weapons a summoner may hold in the left hand (not staffs or books), the character window's wizardry line, the tooltip's magic power line, the knight skills that need a weapon without a staff or book, Death Stab, Death Cannon and Spiral Slash, the weapon in the left hand that adds its magic options, the dual wield of Dark Knights, Magic Gladiators and Rage Fighters, and the weapon that moves into an empty right hand depend on it |
| `potionPriority` | Only for potions with the `healingPotion`, `manaPotion`, `complexPotion` or `shieldPotion` tag: which one of a kind the game takes first, the higher the earlier (0 or left out = last; equal ones take the higher group and number first). The shipped potions count up with their size, so the largest is taken first. A client-only field (OpenMU has none); the bmd import keeps it |
| `statProfile` | The item's profile in the [item stat file](#item-stats-by-level): what its + level, excellent options, ancient set and option level add to its stats and requirements. `"default"` names the default. The [profile rules](#item-stats-by-level) of the item stat file say which profile an item's data gives it: in the shipped file `sceptre` for the items with the `sceptre` tag, `book` for summoner books, `shield` for shields, `weapon` for the other items with a weapon kind (not arrows and bolts), `armor` for helms, armour, pants, gloves and boots, `scroll` for the items of group 15 with requirements, `orb` for the items of group 12 with stat requirements (the orbs, crystals and the Dark Lord's scrolls), `helper` for the items of groups 13 and 14 with a base level requirement (`requirements.level`; the Transformation Ring's comes from `requirementsByLevel`, so it has the default), and a wing tier's profile for wings (`firstTierWing`, `secondTierWing`, `secondTierCape` for the second tier capes, `thirdTierWing`, `smallWing`). While an item has the profile its data gives, the bmd import and the item editor keep it matching (also when it moves an item to another number); a profile written in the file that differs from it stays as long as it differs: the Horn of Fenrir's data gives `helper`, and it names `"default"`. A left-out profile always follows the data; while the data gives one, the item has the default and loading warns about it, as for item files saved before the field. An item whose data stops giving its profile loses the profile's terms: a bow made one-handed, which is then no bow, loses the `weapon` profile's strength per option level |
| `options` | The [option definitions](#item-options) the item can have, by name: `["luck"]`. The game reads only this list: an item without it has no options. An item file saved before the field has no lists, and the item editor keeps an empty list as it keeps any list that differs from the rules, so such a file needs its lists written into it (the shipped files have them). The [option rules](#option-rules) say which list an item's data gives it; while an item has that list, the bmd import and the item editor keep it matching (also when they move an item to another number), and a list written in the file that differs from it stays as long as it differs, an empty one too. Saving writes it in the order the game takes the definitions in (by type, then by name) |
| `twoHanded` | Weapon needs both hands |
| `maximumSockets` | How many socket slots for seed spheres the item can have, 0 to 5 (OpenMU's `MaximumSockets`); left out = 0, no socket item. The client shows and counts the socket options of items above 0. The bmd import keeps it |
| `skill` | Skill the item gives |
| `level` | Item level (the drop level); also used in price and damage calculations |
| `durability`, `magicDurability` | Durability at item level 0; an item with `magicDurability` (staffs, sticks, books) uses it as its maximum durability instead |
| `damageMin`, `damageMax`, `attackSpeed`, `walkSpeed`, `magicPower` | Weapon values. Damage and magic power go up to 65535 (later items pass 255); the [bmd exports](#import-from-bmd--export-as-bmd) take up to 255 |
| `excellentBonus` | A fixed excellent bonus of damage and magic power instead of the [item stat file's](#item-stats-by-level) excellent term; left out = the term. The Chaos Dragon Axe has 15, the Chaos Nature Bow 30 and the Chaos Lightning Staff 25. The bmd import keeps it |
| `excellentRaisesLevel` | `false`: excellent options do not raise the level requirement by the [item stat file's](#item-stats-by-level) `excellentLevelAdd`. Left out = they do. The shipped data has it on the Dragon Knight, Venom Mist, Sylphid Ray, Volcano, Sunlight and Storm Blitz armour, the Bone Blade, Explosion Blade, Soleil Scepter, Sylph Wind Bow, Grand Viper Staff and Storm Blitz Stick, the lucky items and the Horn of Fenrir. The bmd import keeps it |
| `defense`, `magicDefense`, `blockRate` | Armor and shield values |
| `attackType` | Which [ancient bonus](#item-options) an item of an ancient set has: 1 strength, 2 agility, 3 energy, 4 vitality, until the item sets link one |
| `sellValue` | Value factor used by the price calculation of some items |
| `buyPrice` | Fixed price; when set, it replaces the calculated price |
| `requirements` | `level`, `strength`, `dexterity`, `energy`, `vitality`, `leadership`. The stat requirements of the orbs, crystals and scrolls (groups 12 and 15, without a slot) are the values the game asks for, as OpenMU stores them: their profiles keep them as they are. The original client's bmd files hold weights for them, which Import from bmd turns into the values and Export as bmd and Export as S6E3 turn back (the smallest weight that gives each value). Which ones convert follows the item's profile: a requirement it keeps as it is while the default grows it (an orb given the default profile holds weights like any item) |
| `requirementsByLevel` | A requirement for each item level 0 to 15 (one number for all of them, or 16), instead of the [item stat file's](#item-stats-by-level) formula; above +15 the +15 value counts. The Orb of Summoning has `{"energy": [30, 60, 90, 130, 170, 210, 300, 500, 0, ...]}` and the Transformation Ring `{"level": [20, 20, 20, 50, ...]}`. The base value of that requirement is not used. The bmd import keeps it |
| `classRequirements` | Per class (`darkWizard`, `darkKnight`, `fairyElf`, `magicGladiator`, `darkLord`, `summoner`, `rageFighter`): 0 = cannot use, otherwise the class level needed, 1 to 3 (first to third class; above 3 is a warning, as no character reaches it) |
| `resistances` | `ice`, `poison`, `lightning`, `fire`, `earth`, `wind`, `water` |
| `petStats` | Only for the Dark Lord's pets (`darkLordPet` tag): the formulas of their damage, attack speed and attack success rate, which the pet window shows and the command row's hint counts; see [Pet stats](#pet-stats). A client-only field (OpenMU keeps the Dark Raven's in its `ClassDarkLord` attribute relationships and has no Dark Horse damage); the bmd import keeps it |
| `tradable`, `droppable`, `storable`, `sellable`, `personalShopSellable`, `repairable` | What a player may do with the item; see [Rules](#rules). Only `false` is written |
| `droppableWhileRented`, `personalShopSellableWhileRented`, `sellableWhenRentalExpired` | What changes for a rented item; see [Rules](#rules) |

### Tags

A tag puts an item into a category that the game code asks for. An item
can have several tags; the file lists them in the order below.

| Tag | Meaning |
|---|---|
| `cape` | A cape (Cape of Lord, Cape of Fighter, …); second tier capes have their own wing formulas, and their defense set option counts |
| `mount` | Can be ridden (Uniria, Dinorant, Dark Horse, Fenrir) |
| `hornMount` | A mount summoned by a horn (Uniria, Dinorant, Fenrir) |
| `flying` | A mount that can fly (Dinorant, Dark Horse, Fenrir), needed for Icarus; see [Flight equipment](#flight-equipment) |
| `darkLordPet` | Dark Horse and Dark Raven |
| `guardianPet` | Demon and Spirit of Guardian |
| `pandaOrSkeleton` | The panda and skeleton pets and transformation rings |
| `transformationRing` | Rings that change the character's look: a second one cannot be dragged onto a ring slot, the Kanturu entry and `/move` to Icarus refuse them, and the move window offers no Icarus with one that is not the panda or skeleton ring |
| `jewel` | Jewels of Bless, Soul, Life, Chaos, Creation and Guardian, and the ten bundles of jewels and stones (Lahap's): they play the jewel sound when picked up or dropped by a monster, and MU Helper's Jewel/Gem option picks them up |
| `refineStone` | Lower and Higher Refine Stone |
| `socketSeed`, `socketSphere`, `socketSeedSphere` | Socket system items |
| `healingPotion`, `manaPotion`, `complexPotion`, `shieldPotion` | Potions the hotkeys look for; a skill without enough mana takes a mana potion and the MU Helper a healing potion. They take the one with the highest `potionPriority` first, then the highest group and number |
| `elitePotion`, `elixir`, `buffScroll`, `battleOrStrengthScroll` | Cash shop potions and scrolls |
| `ammunition` | Arrows and bolts |
| `bloodCastleTicketPart` | Scroll of Archangel and Blood Bone |
| `secondClassQuestItem`, `thirdClassQuestItem` | Class change quest items |
| `needsHeroStatusQuest` | A scroll or crystal the client only asks the server to learn after the hero status quest (the third quest of the second class): Nova, Wizardry Enhance, Destruction, Multi-Shot and Recovery |
| `summonerBook` | Summoner books |
| `divineArchangelWeapon` | The Divine weapons of the Archangel |
| `sceptre` | The Dark Lord's sceptres |
| `magicSword` | The Magic Gladiator's swords with magic power |
| `luckyItem` | The lucky set armour (numbers 62 to 72 of groups 7 to 11): no repair cost and no price, a maximum durability of 255, no stat requirements in the tooltip (the shipped ones also have `excellentRaisesLevel: false`); only Jerridon's mix and the lucky item window's refinery take them, and of the jewels only the Jewels of Extension and Elevation act on them |
| `cashShop` | Items from the cash shop. Only information for now (for the editors and the OpenMU exchange); no client code reads it |
| `gambleItem` | Gamble items |
| `gemJewelry` | The gem rings and necklaces from the cash shop |
| `luckyItemTicket` | Lucky item tickets |
| `valuable` | The game asks for confirmation before the item is sold or dropped |

Wings need no tag: an item is a wing when its `slot` is `wings`. Which lines an
item's tooltip leaves out (its class lines, its durability line, …) is no tag
but its [tooltip layout](#presets). An item file that still has one of the
former tags `noClassLines`, `noDurabilityLine`, `noLevelRequirement` or
`noBlankAfterOptions` still loads: the tag is read as what replaces it (the
preset `noClassLines`, `noDurabilityLine` or, with both, `noClassOrDurabilityLines`;
the line ids `requiredLevel` and `lackingLevel`, or `blankAfterOptions`, among
the item's own `hide`), with a warning, and Save Items writes that instead.
An item that names another layout itself is an error, since which of the two
it means is the author's call. A condition can't name them either
(`"!tag:noDurabilityLine"`): nothing in a condition stands for the item's
layout, so it is an error that says what replaced the tag; the line it left out
for those items needs no condition, as their layout leaves it out.

### Tooltip layouts

`Tooltips/Tooltip.json` says which lines an item tooltip shows besides the
item's own description: the blank rows between its parts, damage, defense,
magic defense, defense rate, the speeds, the resistances, the requirements with
their "(lacking …)" lines, the class lines ("Can be equipped by …"), the boots'
and gloves' texts from +5, the wizardry, curse and pet attack increases, and a
timed item's end. It has the **shared texts**, by name and with their
translations, and the **layouts**: `default`, and the [presets](#presets) made
from it.

```json
{
  "formatVersion": 2,
  "texts": {
    "defense": {"en": "Defense: {defense}", "de": "Verteidigung: {defense}"},
    "lacking": {"en": "(lacking {missing})", "de": "(fehlt {missing})"},
    "canBeEquippedBy": {"en": "Can be equipped by {className}", "de": "Kann von {className} ausgerüstet werden"}
  },
  "layouts": [
    {
      "name": "default",
      "lines": [
        {"id": "firstRow", "text": ""},
        {"section": "name"},
        {"id": "blankAfterName", "text": ""},
        {"section": "itemCases"},
        {"text": "@defense", "when": ["defense"], "colors": [{"when": ["defenseHarmonyBonus"], "color": "yellow"}, {"when": ["armour", "excellent"], "color": "blue"}]},
        {"section": "description"},
        {"id": "durability", "text": "@durability", "when": ["hasDurability", "!timed"]},
        {"id": "requiredLevel", "text": "@requiredLevel", "when": ["requiredLevel"], "colors": [{"when": ["missingLevel"], "color": "red"}]},
        {"id": "lackingLevel", "text": "@lacking", "values": {"missing": "missingLevel"}, "when": ["requiredLevel", "missingLevel"], "color": "red"},
        {"section": "classes"},
        {"id": "classLinesBlank", "text": ""},
        {"id": "classLines", "text": "@canBeEquippedBy", "forEachClass": true, "when": ["!allClasses"], "colors": [{"when": ["!classUsable"], "color": "darkRed"}]},
        {"text": "@increasesMovingSpeed", "when": ["boots", "level>=5"], "color": "blue", "bold": true},
        {"id": "blankBeforeOptions", "text": "", "when": ["hasOptions", "!tag:gemJewelry"]},
        {"section": "options"},
        {"id": "blankAfterOptions", "text": ""},
        {"section": "afterOptions"},
        {"text": "@expiredItem", "when": ["timed", "expired"], "color": "red"},
        {"text": "{expireDate}", "when": ["timed", "hasExpireDate"], "color": "blue"}
      ]
    },
    {"name": "noClassLines", "base": "default", "hide": ["classLinesBlank", "classLines"]}
  ]
}
```

A layout line has:

- **`id`**: a name of letters and digits, for the presets and the items that
  hide the line or add lines after it; most lines have none.
- **`text`**: `"@name"` for a shared text, a text written in place (with its
  translations, as in a description), or `""` for a blank line. Its
  placeholders are the [built-in values](#description-placeholders) and those
  the line's `values` names (the stat file's tables, which descriptions can
  use, aren't checked here, so a layout can't use them yet).
- **`when`**: the line shows only when every entry holds. An entry is
  - a built-in value, which holds when it is not 0 (`"defense"`,
    `"missingStrength"`), or a built-in value compared with a whole number by
    `=`, `!=`, `<`, `<=`, `>` or `>=` (`"durability=2"`, `"level!=1"`); the
    number is an `int`, from -2147483648 to 2147483647, with an optional `-`;
  - a state (below);
  - `"tag:<tag>"`, which holds when the item has that [tag](#tags);
  - `"class:<class>"`, which holds when the hero is of that class (written as in
    `classRequirements`: `darkLord`, `summoner`, …), whatever its rank. A line
    that says which class can use the item is white for it and dark red for
    the others, as the class lines the game writes.

  A `!` in front turns an entry around: `"!tag:luckyItem"`. Without `when`
  the line always shows.
- **`color`**: the line's color, white when left out. The color names are
  those of a description line.
- **`colors`**: rules `{"when": [...], "color": ...}`. The first rule whose
  `when` holds gives the color, else `color` does.
- **`bold`**: `true` for a bold line.
- **`values`**: a placeholder of the text and the built-in value it shows on
  this line. One "(lacking {missing})" serves every requirement this way.
- **`forEachClass`**: `true` writes the line once for each class the item's
  `classRequirements` name, in their order, with `{className}` the class at the
  level the item needs (Dark Knight, Blade Knight or Blade Master) and the state
  `classUsable` for that class. A level the class skips names its next one,
  the first that can use the item (a Magic Gladiator's `2` is the Dual
  Master); a level above `3` names none and writes no line, and the item data
  warns about it. The default layout's class lines are such a
  line: white for the hero who can use the item, dark red for the others, and
  none when every class can from its first class (`allClasses`). On any other
  line, a layout's, an item's own or a ground label rule, `{className}` is
  empty and `classUsable` never holds, so naming them there is a warning.

The **states** a condition can name:

| State | Set when |
|---|---|
| `hasDamage` | The item has damage above 0 to show; for a skill book, its skill's |
| `skillBook` | A skill book or scroll (group 15): its damage line is wizardry damage |
| `twoHanded` | A two-handed weapon |
| `excellent`, `ancient` | An excellent or ancient item |
| `damageHarmonyBonus`, `defenseHarmonyBonus` | A Jewel of Harmony option raises its damage or defense |
| `strengthReduced`, `dexterityReduced` | A Jewel of Harmony option or a socket lowers that requirement |
| `strengthRequired`, `dexterityRequired` | The item asks for that stat at all (its own requirement, before the reductions): a reduction to 0 still shows the line, at 0 |
| `armour` | A helm, armor, pants, gloves or boots (groups 7 to 11) |
| `wizardryWeapon` | A staff, a book, or a Magic Gladiator's sword with magic power |
| `hasDurability` | The item keeps a durability: an item of groups 0 to 11 or 13 with a `durability` or `magicDurability`, or the wings and capes 12/0–6, 12/36–43 and 12/49–50 |
| `timed` | A timed item, one that expires |
| `hasOptions` | The item has options to show: a skill, luck, an additional or an excellent option |
| `skillLuckOrOption` | The item has its skill, luck or an additional option; excellent options don't count |
| `setItem` | An ancient item of a set: its discriminator names one of the item's sets, whose name the item's name starts with (`ancient` is any discriminator) |
| `socketItem` | An item that can have sockets |
| `upperTierWings` | Wings or a cape of the second or third tier (`wingTier`) |
| `allClasses` | Every class can use the item from its first class: its `classRequirements` name all seven at level 1, the original client's rule. An item that a class can use only from its second or third class shows its class lines |
| `classUsable` | On a line with `forEachClass`: the hero is that class at the level the item needs or above |
| `boots`, `gloves` | Boots (group 11) or gloves (group 10) |
| `expired` | A timed item whose time is up |
| `hasExpireDate` | A timed item that isn't expired and whose end the server has sent (`D2 12`). The server sends the date a moment after the item, and only for the inventory, so a rented item in the Chaos Machine or in another player's shop shows its tooltip without the end |

A **section** is a part of the tooltip the code still writes, and the lines
of a layout go between them: the lines after a section come right after what
the code writes there, and the lines before the first section come first.

| Section | What the code writes there |
|---|---|
| `name` | The shop prices, and the item's name |
| `itemCases` | The lines of the items that need the game: the reset fruits' points, the Talismans' saved places, the socket seeds and spheres, the Sign of Dimensions' count |
| `description` | The item's own texts: the code's texts for particular items, the item's [description](#fields) |
| `classes` | Nothing: the class lines and the boots' and gloves' texts are layout lines |
| `options` | The Jewel of Harmony, excellent and other options |
| `afterOptions` | The description's lines after the options and the Horn of Fenrir's lines; the set and socket options come after the lines of this section |

Each layout has the six sections once each, in this order.

#### Presets

A layout with a `base` is a **preset**: its base's lines without the lines
whose `id` its `hide` lists, and with the lines of each `add` entry right after
the line of that entry's `after` id (`{"after": "classLines", "lines": [...]}`),
so a change to `default` reaches every preset. A preset can be based on another
one. An item uses a preset with `tooltipLayout`, and changes its layout itself
with `tooltipLayoutChanges` (the same `hide` and `add`, the added lines written
as its description lines are, with `levels`); without either it uses
`default`. So no item writes the blank rows or the class lines itself, and an
exception is a preset or an item's own change, without code. The shipped
presets:

| Preset | What it leaves out | Items |
|---|---|---|
| `noClassLines` | The class lines and the blank row before them | 72: the Jewel of Chaos, the Gem of Secret, the Bundles of Jewel of Bless and Soul, the ribbon boxes, the Armor of Guardsman, the event transformation rings (Elite Skeleton, Jack O'Lantern, Christmas, GM, Snowman, Panda and Skeleton Ring), the seals, the talismans, the Chaos Cards, the Rare Item Tickets, the elite potions, the buff, battle and strength scrolls, the elixirs and the Summoner Character Card |
| `noDurabilityLine` | The durability line, where an item shows none or its description has its own (a stack's "Number of items", a ticket's "usable … times") | 30: arrows and bolts, the Guardian Angel and the Imp, the Horns of Uniria and Dinorant, the Dark Horse and Dark Raven, the quest items (Contract, Order, Scroll of Archangel, Blood Bone, Invisibility Cloak, Wizard's Ring, Splinter of Armor, Bless of Guardian, Claw of Beast, Fragment of Horn), the Invitation to Santa Village, the Pet Skeleton and the lucky item tickets |
| `noClassOrDurabilityLines` | Both (based on `noClassLines`) | 27: the Transformation Ring, the Absolute Weapon of Archangel, the Horn of Fenrir, the event tickets (Devil Square, Blood Castle, Kalima, Illusion Temple, Chaos Castle, Doppelganger, Varka), the reset fruits, the Talisman of Mobility, the gamble items and five pets (Demon, Spirit of Guardian, Rudolf, Panda, Unicorn) |

Loch's Feather hides its level requirement itself (`requiredLevel`,
`lackingLevel`), and the Pet Skeleton and the Invitation to Santa Village the
blank row after the options (`blankAfterOptions`), so their lines there follow
the options directly. Every item with `elitePotion`, `buffScroll`, `elixir`,
`gambleItem`, `battleOrStrengthScroll` or `guardianPet` uses a layout without
the class lines, as the original client's list did; one whose layout has them
is a warning.

**Errors** when the item data loads: a `Tooltip.json` of `formatVersion` 1,
from before the code lines became layout lines (its layout lacks them and their
sections; copy its changes into this client's file), a `@name` that is not a shared text (in a
layout or a description), an entry of `when` that is neither a value, a
comparison of a value with a whole number, a state nor a known tag, an unknown
color, a placeholder that is neither built in nor named by the line's
`values`, a shared text of a description that names a table itself (it names one only through the line's
`values`, which the table checks and the editor's table counts and rename read), a translation whose placeholders
are not those of the English text,
a text (other than a blank line) without its English text, a language code
that has more than letters, digits and `-`, a `values` entry that names no
built-in value, missing or misplaced sections, no layout `default`, two lines
of a layout with the same `id`, a preset whose `base` is no layout (or whose
bases go round in a circle), a `hide` or `after` id its base doesn't have, and
an item's `tooltipLayout` the file doesn't have or a `tooltipLayoutChanges` id
its layout doesn't have. The messages suggest the name meant for a typo.
**Warnings**: a shared text that neither a layout nor a description uses, a
`values` entry the text does not have (a layout's or a description's line),
`{className}` or `classUsable` on a line without `forEachClass`, and
a translation in a language the game has no texts in (as for item names).

### Flight equipment

Wings (capes included) and mounts with the `flying` tag let a character fly.
An item at 0 durability does not count. Icarus requires flight equipment:
without it the character cannot warp or move there (a rule of the warp list,
[warp-list.md](warp-list.md#equipment-rules)), and in Icarus the last
flight equipment cannot be taken off, neither by dragging it nor by
right-clicking it.

The Dark Horse flies, as in the original client. OpenMU does not give it
`CanFly` yet ([MUnique/OpenMU#982](https://github.com/MUnique/OpenMU/issues/982)),
so until that is fixed the server refuses a Dark Lord who only rides a Dark
Horse into Icarus. Like OpenMU, a broken item gives no power-ups. The client
check only spares the player the fall; the server has to refuse the move as
well.

A tag name that does not exist is an error, so a typo cannot silently
remove an item from a category. New tags need code that uses them; they
are added in `ItemTag` (`ItemTagSet.h`) and `ItemEnumNames.cpp`.

### Descriptions

`description` lists the lines the item's tooltip shows, for example the
Jewel of Bless's:

```json
"description": [
  {"text": {"en": "It is used to increase your item level up to 6", "de": "Wird verwendet, um das Gegenstandslevel auf bis zu 6 zu erhöhen"}}
]
```

Each line is `{"text": ..., "values": {...}, "when": [...], "color": ...,
"colors": [...], "bold": true, "levels": [first, last], "after":
"options"}`:

- **`text`** is written like `name`: a plain English text, or the texts by
  language. It is checked like a name too: the English text is required, a
  language code has only letters, digits and `-`, and a language the game
  has no texts in is a warning. It can also be `"@name"`, a shared text of
  the [tooltip file](#tooltip-layouts) (`"@increaseSpeed"`), which is how a
  text several items show is written once. A text can have
  [placeholders](#description-placeholders).
- **`values`** names the value a placeholder of the text shows on this line:
  a built-in value, a table as `table:` and its name (`"values":
  {"percent": "table:wingDamageIncrease1st"}` with the shared text "Increase
  {percent}% of Damage"), or a [game data value](#description-placeholders)
  such as `skillMana:<skill>`, the mana a skill costs, by its number as `skill`
  writes it (`"values": {"mana": "skillMana:22"}`).
- **An empty text** (`{"text": ""}`) is a blank line.
- **Long lines** wrap at about the width of the original tooltips' widest
  lines, and `\n` in a text breaks the line there (`\n\n` leaves a blank
  line). A line's text is shown up to 511 characters (with its placeholders
  filled, before it wraps), a name line's up to 255; a text written longer
  is a warning, and the tooltip cuts it there.
- **`color`** is one of the tooltip colors: `white` (left out), `blue`,
  `red`, `yellow`, `green`, `darkRed`, `purple`, `darkBlue`, `darkYellow`,
  `greenBlue`, `gray`, `redPurple`, `violet`, `orange`.
- **`levels`** shows the line only at those item levels, both included (`[1,
  8]`; left out: every level): a list of two levels from 0 to 15, the first
  not above the last. Most items that use it today are level variants (the
  Fruits, Contract Summon, Life Stone, Rena, …), which the items design makes
  items of their own later: their lines then move into those items and lose
  their `levels`.
- **`when`** shows the line only when its [conditions](#tooltip-layouts)
  hold, and **`colors`** gives it the color of its first rule that holds, as
  a layout line's (`["!timed"]`, `["durability=2"]`, `[{"when":
  ["class:darkLord"], "color": "white"}]`). **`bold`** draws it bold.
- **`"after": "options"`** draws the line after the item's options
  (excellent, luck, skill), at the end of the tooltip, instead of with the
  description: the transformation rings' effects and "Unable to Equip with a
  Different Transformation Ring", for example.

In the tooltip:

- **Place:** after the item's damage, defense and speed lines, and before
  its durability, requirements and options. A few lines that read the hero
  or other tables (the Armor of Guardsman's Chaos Castle table, the Lost
  Map, the Talisman of Mobility's saved location) are still written by the
  tooltip code, after the description, and a few before it (the reset
  fruits' reset points, the Talisman of Resurrection's saved place, the
  socket seeds and spheres, the Sign of Dimensions).
- **Language:** the UI's language, also when the item names stay English
  ("Translate item names" off).
- **Size:** at most 32 rows. The description has them to itself, so a long
  one never takes the room of the tooltip's other lines. The lines an item
  adds to its [tooltip layout](#presets) (`tooltipLayoutChanges`) are wrapped
  as its description lines are, in 16 rows of their own.
- **Dark Horse and Dark Raven:** they show it only in shops; elsewhere the
  pet window writes their tooltip.

### Name lines

The tooltip's first line is the item's name. Its **standard name** is the
item's `name` in the item names' language (the UI's, or English with the
options' "Translate item names" off), after its set's name for an ancient item
and "Excellent" for an excellent one, with " +level" above +0; its
**standard color** is green-blue for an ancient item, violet for a socket
item, green for an excellent item with options, yellow from +7, blue for an
item with options, else white.

`nameLines` changes them: the first line whose `levels` and `when` hold gives
the name, its `text` with its [placeholders](#description-placeholders) filled
in (left out: the standard name), and the color, its `color` (left out: the
standard color) and then its first `colors` rule that holds. Without such a
line, the standard name and color. The NPC shop's price line has the name's
color.

The repair window writes the same name in the same color. Elsewhere the name
lines give only the text: the mix and quest windows, the server's messages,
the control socket and the ground labels (which keep their own colors) write
the line's text, and where no line holds, the item's `name` with " +level"
above +0 (the ground labels add the set's name and the options themselves).
There may be no item there, only its type and level: a condition on the
item's durability or options then reads 0 (the Horn of Fenrir is plain
"Horn of Fenrir").

```json
"nameLines": [
  {"text": "{name}", "color": "white", "levels": [0, 0], "colors": [{"when": ["level>=7"], "color": "yellow"}, {"when": ["hasOptions"], "color": "blue"}]},
  {"text": "{name} +{level}", "color": "white", "colors": [{"when": ["level>=7"], "color": "yellow"}, {"when": ["hasOptions"], "color": "blue"}]}
]
```

are the wings' and capes': no "Excellent", yellow from +7, else blue with
options. `[{"color": "yellow"}]` keeps the standard name in yellow (the
jewels); `{"text": "{monster} Transformation Ring", "values": {"monster":
"monsterName:2"}, "levels": [0, 0]}` names a +0 Transformation Ring after the
Budge Dragon.

### Ground labels

The name above an item on the ground (while the pointer is over it, or with
Alt for every item) is its name line's text, Zen's with its amount. Its look
comes from a **label style** of `Tooltips/GroundLabels.json`: a text color, a
background (opaque black when left out) and bold.

```json
{
  "formatVersion": 2,
  "styles": {
    "ticket": {"color": "#e58721"},
    "jewel": {"color": "#ffcc19", "bold": true},
    "setItem": {"color": "#00ff00", "background": "#3c3cc8", "bold": true},
    "level0": {"color": "#b2b2b2"},
    "faint": {"color": "#ffffff", "background": "#00000080"}
  },
  "standard": [
    {"when": ["setItem"], "style": "setItem"},
    {"when": ["level=0"], "style": "level0"}
  ]
}
```

- **An item's own styles** are its `groundLabels`: the first rule whose
  `levels` hold gives the style. The Devil Square Ticket has
  `[{"style": "ticket"}]`; the Pink Chocolate Box has
  `[{"style": "giftBoxPink", "levels": [0, 1]}, {"style": "white"}]`. A rule
  without `levels` holds at every level, also above +15 (Zen's amount is its
  level).
- **The standard rules** give the style at the levels where an item has none
  of its own: the first rule whose `when` holds, with the
  [conditions](#tooltip-layouts) of the tooltip lines. They are the level ladder
  of the original client: the set items, the divine archangel weapons, the
  socket items, the excellent items (the `excellent` condition: active
  excellent options, as for the name) and the Horn of Fenrir with a kind,
  from +7, with a skill, luck or option, then by level. A tag is read
  from the item the drop is drawn as: the Weapon of Archangel at +0 to +2 is
  drawn as a divine archangel weapon. Without a rule that holds the label is
  white on black.
- **Only a label of the standard rules** has the set's name in front of the
  name and " +Skill", " +Option" and " +Luck" after it.
- Colors are `"#rrggbb"`, red, green and blue from `00` to `ff`. A
  background may also have its alpha, `"#rrggbbaa"`: `80` draws it half
  transparent, `00` not at all (the text alone); without it, it is opaque, as
  the original client draws every label. A file with such a background is
  `"formatVersion": 2`, which Save Items writes; without one it stays `1`, so
  a client from before the alpha still reads it.
- The first styles are named by role and keep the looks of the original
  client: `ticket`, `seal`, `pet`, `jewel`, `cashShopItem`, `giftBoxRed`, …
  Two of them don't match their kind and are left as they were: the Open Access
  Ticket to Chaos Castle is yellow (`eventItem`) beside the orange tickets, and
  the Summoner Character Card is orange (`cashShopItem`) beside the yellow
  character cards.

In the item editor, the [Colors](#colors) window's Ground labels root changes
the styles, and [Item Tooltip](#item-tooltip) previews an item's label and
changes its own rules. The labels on the ground take a change at once, and
Save Items writes the file.

**Errors** when the item data loads: a style without a color or with a color
that is not `"#rrggbb"` (`"#rrggbbaa"` for a background), a rule or an item naming a style the file doesn't have
(the message suggests the name meant for a typo), and an unknown condition.
**Warnings**: a style neither a rule nor an item names, a standard rule without
conditions that isn't the last (the warning is on that rule: it always holds,
so the rules after it are never used), and an item's rule whose levels the
rules before it all take, such as every rule after one without `levels` (never
used).

### Description placeholders

A description or name text can show values of the item: `{value}` is replaced
by that value for the hovered item, e.g.
`"Increases damage by {table:damageIncreaseWeapons} at +{level}"`. Item texts
have no braces of their own, so every brace belongs to a placeholder. A
placeholder is one of:

- an **item**, `{item:14,113}` (with `+level` and `:case`): its name in the item
  name language, which follows Translate item names while the rest of the text
  stays in the UI language
  ([Texts that name items](translation-system.md#texts-that-name-items)). A
  translation names the same items as the English text, its case may differ;

- a **built-in value**, by its name: `{level}`, the item's + level, or a value of the tooltip's stat
  lines, as the game computes them for the item and the hero:
  `damageMin`, `damageMax` (with the Jewel of Harmony's attack bonus; a skill
  book's wizardry damage), `defense` (with its defense bonus), `magicDefense`,
  `blockRate`, `attackSpeed`, `walkSpeed`, `magicPower`, `durability`,
  `maxDurability`, the resistances `iceResistance`, `poisonResistance`,
  `lightningResistance`, `fireResistance`, `earthResistance`, `windResistance`,
  `waterResistance` (the item's level + 1 for a resistance it has), and for
  `Level`, `Strength`, `Dexterity`, `Vitality`, `Energy` and `Leadership`
  `required…` (what the item asks, after the Jewel of Harmony's and the sockets'
  strength and agility reductions) and `missing…` (what the hero lacks of it, 0
  when nothing), and the buff the item gives (the potions', scrolls', seals'
  and charms' effect, [its values and duration](buff-data.md#values)):
  `addOptionValue1`, `addOptionValue2` and `addOptionDuration`, a text such as
  "1 Hour"; the
  hero's `heroLevel`; and for the [name lines](#name-lines) the item's `name`
  (its `name` in the item names' language), `levelPlusOne` (its level + 1),
  `bundleCount` (how many jewels or stones a bundle holds, as the game counts
  them; 0 for other items) and `excellentFlags` (its excellent options, 0 to 63; the Horn of Fenrir's
  1, 2 and 4 are its Destroy, Protect and Illusion kinds); and for the layout's lines
  `className` (on a line with `forEachClass`, the class at the level the item needs)
  and `expireDate` (when a timed item ends, in local time: "2026-11-30  18:00");
- a **level bonus table** of [`Stats/ItemStats.json`](#item-stats-by-level),
  as `table:` and its name: the table's value at the item's + level
  (`{table:damageIncreaseWeapons}` is 3 at +1 and 66 at +15, the damage a
  weapon gains). A new table is a new placeholder.
  The wings, capes and pets show their damage increase and absorption this
  way: the shared text `"Increase {percent}% of Damage"` with
  `"values": {"percent": "table:wingDamageIncrease1st"}` on the line, over the
  table `wingDamageIncrease1st` (`{"values": 12, "perLevel": 2}`, 12 + 2 per
  level). Such tables are only for descriptions: no stat profile names them.
- a name the line's `values` binds to a built-in value, a table
  (`"table:<name>"`) or a value of other game data, so one shared text serves
  items whose numbers come from different tables; the game data values are
  `skillMana:<skill>` (the mana a skill costs), `skillName:<skill>` (its name),
  by its number as `skill` writes it, and `monsterName:<monster>` (a monster's
  name, by its number in the monster data);
- one of the item's `levelValues`, a text by item level.

The tables are written apart from the built-in values, so a table may have
any name, also one a later version gives a built-in value: `{level}` and
`{table:level}` are not the same. The names of a line's `values` and the item's
`levelValues` are the item's own: one named like a built-in value is the
item's, on its lines.

**Errors** (when the item data loads, in the save checks and in Import from
bmd):

- a `{` without its `}`, an empty `{}`, a `}` without its `{`, or a name that is
  not letters and digits (after `table:` for a table), in any language;
- a translation whose placeholders are not those of the English text (another
  order is fine);
- a name that is neither built in nor a table: `has the unknown placeholder
  {table:damgeIncreaseWeapons}; did you mean {table:damageIncreaseWeapons}?`.
  A table written without `table:` gets the same hint;
- a line's `values` entry that names neither a built-in value nor a table;
- a level value with placeholders, and a line that shows a level value at a
  level the value has none for.

A level value no line shows is a warning.

**Warnings:**

- a table of the stat file that neither a stat nor a description names;
- a wing (an item with a `wingTier`) whose description lines are not those of
  most of the other wings of its tier, `cape` tag and group: the tooltip code
  chose the wings' lines by the tier, so a new wing without them, or one moved
  to another tier that keeps its old tier's tables, is pointed out
  (`its wing lines are not those of the other third-tier wings of group 12:
  it has 1 line naming no table, they have 3 lines naming …`). A wing alone
  there is compared with the wings of its tier and `cape` tag in the other
  groups that have more than one; Cape of Fighter (12) and Cape of Lord (13),
  each alone and written apart by the old code, are not compared with each
  other. Wings of a group that split evenly get one warning that they don't
  agree, without blaming either side. Wings without lines never set the
  lines the others are compared with, so new wings imported without them are
  pointed out, also when they are more than the wings with lines.

The shipped data is checked by the tests, so a wrong placeholder fails the
build's tests.

### Rules

`tradable`, `droppable`, `storable`, `sellable` (to an NPC),
`personalShopSellable` and `repairable` say what a player may do with the
item. They are `true` unless the file says `false`.

Rented items (items with a rental time) can never be stored. For the rest:

| Field | Default | Meaning |
|---|---|---|
| `droppableWhileRented` | `true` | `false`: the item cannot be dropped while it is rented |
| `personalShopSellableWhileRented` | `true` | `false`: the item cannot be sold in a personal shop while it is rented |
| `sellableWhenRentalExpired` | `false` | `true`: the item can be sold to an NPC once its rental time ran out, even when `sellable` is `false` |

An item the client does not know (no definition for its group and number)
allows no action.

A few exceptions depend on the item level, the durability or the player
and are in the code (`GameLogic/Items/TradeRestrictions.cpp`,
`ShopRestrictions.cpp`):

- **Item level:** some items are a different item at each level. Rena +3
  (Sign of Lord) can be traded, stored and sold in a personal shop; Box
  of Luck +13 (Heart of Dark Lord) cannot. Rena +1 and Remedy of Love +1
  to +5 cannot be sold to an NPC. The Wizard's Ring has level exceptions
  too, but its flags already block trading, storing and selling at every
  level, because the server binds it to the character. A later phase makes
  these level variants items of their own, with their own flags.
- **Durability:** a Talisman of Mobility with durability 1 cannot be stored.
- **GM Gift:** only a game master can trade it.

These checks only decide what the client allows. The server has its own
checks; the design document lists how the flags map to OpenMU.

### The trade change warning

The trade window remembers some of the items the partner offers. When the
partner takes one out and puts in a worse copy of the same type, the window
marks it in red and the confirm button asks first (`CTrade::BackUpYourInven`,
`CTrade::AlertYourTradeInven`). Which items it remembers is an item rule in
`GameLogic/Items/TradeChangeWarning.cpp`:

- the pets (13,0) to (13,4), up to the Dark Horse, and the Horn of Fenrir;
- the Jewels of Bless, Soul, Life, Guardian and Chaos, and every packed
  jewel or stone;
- the wings (12,0) to (12,6) and (12,36) to (12,43), the capes (12,49) and
  (12,50), and the Cape of Lord;
- weapons and armor from +5;
- anything with excellent options.

Potions, boxes, tickets and the other items of groups 13 to 15 are not
remembered. The original client compared with `>=` on two lines meant for
one item each (the Jewel of Guardian and the Cape of Lord), so it
remembered every item from (13,30) on and warned about a smaller stack of
potions (#671).

"Worse" is `CompareItem`: it compares the level, then the skill, the
excellent options, the special options, the additional option, and last
the durability.

## Item stats by level

`Stats/ItemStats.json` says what an item's + level, excellent options and
ancient set add to its damage, magic power, defense rate (`blockRate`),
defense and magic defense, and how its requirements grow. It is in a folder of its own because every
`*.json` file in `Data/Items` is read as a group file. An excerpt:

```json
{
  "formatVersion": 1,
  "dropLevelBonus": {"excellent": 25, "ancient": 30},
  "tables": [
    {
      "name": "damageIncreaseWeapons",
      "caption": {"en": "Damage Increase (Weapons)"},
      "values": [0, 3, 6, 9, 12, 15, 18, 21, 24, 27, 31, 36, 42, 49, 57, 66]
    }
  ],
  "default": {
    "damage": {"table": "damageIncreaseWeapons", "excellent": {"times": 25, "add": 5}, "ancient": {"add": 5, "dropLevelDivisor": 40}},
    "magicDefense": {"table": "magicDefenseIncrease", "excellent": "none", "ancient": "none"},
    "requirements": {
      "levelPerItemLevel": 0,
      "excellentLevelAdd": 20,
      "strength": {"add": 20, "levelWeight": 3, "percent": 3},
      "leadership": "base",
      "strengthPerOptionLevel": 0
    }
  },
  "profiles": [
    {
      "name": "sceptre",
      "magicPower": {"perLevelAfterHalving": 0}
    }
  ],
  "profileRules": [
    {"profile": "default", "tags": ["ammunition"]},
    {"profile": "sceptre", "tags": ["sceptre"]}
  ]
}
```

- **Tables** (`tables`) hold what the + level adds: `values` has one value
  for each item level 0 to 15 (or one number for all of them), and
  `perLevel` adds that much for every level. Above +15 the +15 value of
  `values` counts, while `perLevel` keeps growing. The names follow OpenMU's
  level bonus tables (`ItemLevelBonusTable`) where OpenMU has the table:
  OpenMU's first and second tier wings share one, which the client splits
  into `defenseBonus1stWings` and `defenseBonus2ndWings`, and
  `magicPowerIncrease` and `magicDefenseIncrease` are the client's own.
- **The default** (`default`) writes the terms of every stat:
  - `table`: its level bonus table;
  - `excellent`: added to excellent and ancient items, as
    `base * times / drop level + add + drop level / dropLevelDivisor`, where
    the drop level is the item's `level`. Damage takes the minimum damage
    as the base of both damage values;
  - `ancient`: added to ancient items, as
    `value * times / d + add + d / dropLevelDivisor`, where `d` is the drop
    level plus `dropLevelBonus.ancient` and the value is the base plus the
    excellent part (with `afterLevelBonus` also the level bonus);
  - `perLevelAfterHalving`, magic power only: the magic power is halved
    after everything is added, then this is added for every level.

  `"none"` means the stat has no such term. A number left out of a term is 0;
  a left-out `dropLevelDivisor` leaves its part out.
- **Requirements** (`requirements` in the default and the profiles):
  - `levelPerItemLevel`: the level requirement grows by this much per item
    level (an item without a level requirement keeps none);
  - `excellentLevelAdd`: an item with excellent options needs this much more
    level, if it has a level requirement, is not a wing and does not have
    `excellentRaisesLevel: false`;
  - `strength`, `dexterity`, `energy`, `vitality`, `leadership`: each
    `add + base * (drop level + item level * levelWeight) * percent / 100`,
    where the drop level is the item's `level` plus `dropLevelBonus.excellent`
    for an item with excellent options, else plus `dropLevelBonus.ancient`
    for an ancient item; `"base"` keeps the base value, and `"basis":
    "levelRequirement"` takes the item's level requirement (its base value,
    or the one `requirementsByLevel` gives at the item's level) instead of
    the drop level (without the item level) when it has one. A requirement the item
    does not have stays 0;
  - `strengthPerOptionLevel`: the strength requirement grows by this much per
    level the additional option counts at (also when the item has no
    strength requirement): none when no option turns on (no option linked,
    or an option type that picks none), the value list's last level above
    the list, as OpenMU adds it for the option the item has. The wings'
    options, still code, count at their option level, the Horn of
    Dinorant's (flags, not a level) at none.
- **Profiles** (`profiles`) write only what differs from the default. A term
  a profile writes replaces the default's as a whole. An item names its
  profile with `statProfile`; an item without one has the default.
- **Profile rules** (`profileRules`) say which profile an item's data gives
  it, in order: the first rule the item matches names its `profile`
  (`"default"` for the default), and an item no rule matches has the default.
  A rule's conditions are lists of values: `group` (0 to 15), `slot`,
  `wingTier`, `weaponKind`, `tags`, and `requirements` (the keys of an item's
  `requirements`: its base value is above 0; a requirement given by level
  does not count). An item meets a condition when it has one of its values,
  and a rule without conditions matches every item. The writer keeps the
  rules in order, one per line. A new condition needs a new `formatVersion`:
  a reader refuses conditions and values it does not know.
- Every `/` is a whole-number division, from left to right.
- What stays code: the order of the terms; which items count as excellent
  (excellent options on wings are wing options, and ancient items get the
  excellent part too); that a stat the item does not have stays 0; that the
  excellent part needs a drop level above 0; and that defense rate stops at
  255.

The shipped profiles:

| Profile | Differs from the default |
|---|---|
| `weapon` | 5 strength per option level: the other weapons (staffs and the Magic Gladiator's swords included) |
| `armor` | 5 strength per option level: helms, armour, pants, gloves and boots |
| `book` | Energy `20 + base * (drop level + item level) * 3 / 100`; 5 strength per option level: summoner books |
| `helper` | Level requirement +4 per level: the items of groups 13 and 14 with a base level requirement (in the shipped data the rings, pendants, pets and Loch's Feather of group 13); the Horn of Fenrir names `"default"` |
| `scroll` | Level requirement +4 per level; the stat requirements as stored (`"base"`): the skill scrolls and parchments of group 15 |
| `orb` | The stat requirements as stored (`"base"`): the orbs, crystals and the Dark Lord's scrolls of group 12 |
| `sceptre` | No magic power per level after halving; 5 strength per option level: the Dark Lord's sceptres |
| `shield` | Defense +1 per level (`defenseIncreaseShields`), no excellent part, ancient part `(defense + level) * 20 / d + 2` |
| `firstTierWing` | Defense from `defenseBonus1stWings`; level requirement +4 per level |
| `smallWing` | Defense from `defenseBonus1stWings` |
| `secondTierWing` | Defense from `defenseBonus2ndWings` (2 per level up to +9, then 4 to 9 more per level); level requirement +5 per level |
| `secondTierCape` | Defense from `defenseBonus2ndWings`; level requirement +4 per level |
| `thirdTierWing` | Defense from `defenseBonus3rdWings`: 4 per level up to +9, then 5 to 10 more per level |

The shield also adds 5 strength per option level. Items without a profile
or with `"default"` (arrows and bolts, jewels, potions, the Horn of Fenrir,
…) have the default: their level requirement does not grow.

The shipped profile rules, in order, with the items each gives its profile:

| # | Profile | Conditions | Items |
|---|---|---|---|
| 1 | `default` | tags `ammunition` (arrows and bolts) | 2 |
| 2 | `sceptre` | tags `sceptre` | 10 |
| 3 | `book` | tags `summonerBook` | 3 |
| 4 | `shield` | weapon kind `shield` | 22 |
| 5 | `weapon` | every other weapon kind | 113 |
| 6 | `armor` | slot `helm`, `armor`, `pants`, `gloves` or `boots` | 327 |
| 7 | `smallWing` | slot `wings`, wing tier `small` | 6 |
| 8 | `firstTierWing` | slot `wings`, wing tier `first` | 4 |
| 9 | `secondTierCape` | slot `wings`, wing tier `second`, tags `cape` | 2 |
| 10 | `secondTierWing` | slot `wings`, wing tier `second` | 5 |
| 11 | `thirdTierWing` | slot `wings`, wing tier `third` | 7 |
| 12 | `default` | slot `wings` (wings without a tier) | 0 |
| 13 | `orb` | group 12, a base stat requirement | 12 |
| 14 | `scroll` | group 15, any base requirement | 36 |
| 15 | `helper` | groups 13 and 14, a base level requirement | 32 |

The other 330 items match no rule and have the default. Rule 15 reaches the
Horn of Fenrir, which names `"default"`.

**Errors** in the file stop the start like errors in the item files: a file
that cannot be read, invalid JSON, a top level that is not an object, a
missing or unsupported `formatVersion`; a missing `dropLevelBonus` (with
`excellent` and `ancient`), `tables` or `default`, or one that is not an
object (`tables` a list of objects); a stat section or `requirements` that
is not an object; a missing name, or one that is not letters and digits, is
defined twice or is a profile named `default`; a table without `values` or `perLevel`; `values` that are
not one number or 16 numbers; a number that is not a whole number in its
range (`dropLevelBonus` 0 to 1000, `perLevelAfterHalving` and
`strengthPerOptionLevel` 0 to 255, `dropLevelDivisor` 1 to 65535, all other
numbers 0 to 65535); a default without a stat, a term or a requirement term;
a `table` the file does not have; a term that is neither an object nor
`"none"`; an `afterLevelBonus` that is not true or false; a requirement
formula that is neither an object nor `"base"`; a `basis` other than
`"levelRequirement"`; a caption that is neither a text nor texts by
language; `profiles` that are not a list of objects; `profileRules` that are
not a list of objects; a rule without a `profile`, or one naming a profile
the file does not have (other than `"default"`); a condition the format does
not have; and a condition that is not a list of one or more values, or a
value that is not one of its names (for `group`, a whole number from 0 to
15).
**Warnings:** unknown fields, a table that neither a stat nor a
[description placeholder](#description-placeholders) uses (see there for the
wings' tables too), and a caption without English. An item whose `statProfile` the file does not have is an error, and
a profile no item names is a warning.

## Item options

The option groups an item can have are data, as OpenMU's item option
definitions: the files of `Data/Items/Options` hold the definitions, one
file per option group, and each item names the ones it can have in its
`options` list. Which of them an item has comes from the server: its item
data turns them on (luck by the luck flag, the additional option by its
level, the excellent options by the excellent byte, the ancient bonus by
the ancient byte's bonus level). Luck, the additional options, the
excellent options, the wings' options and the ancient bonus are in data so
far; the Horn of Dinorant's options, the Wizard's rings', the harmony,
guardian, socket and pet options and the ancient set options are still code
and move into data one group at a time.

```json
{
  "formatVersion": 1,
  "definitions": [
    {
      "name": "luck",
      "type": "luck",
      "displayName": {"en": "Luck", "de": "Glück"},
      "openMu": {"id": "00000083-0001-0000-0000-000000000000", "name": "Luck"},
      "server": {"addsRandomly": true, "addChance": 0.25, "maximumOptionsPerItem": 1},
      "options": [
        {"attribute": "criticalDamageChance", "percent": {"values": 5}, "text": ["luckJewelOfSoul", "luckCriticalDamage"]}
      ]
    }
  ]
}
```

- `name`: what items link, unique across the files. Which file a
  definition is in is a convention: its type says what it is.
- `type`: which part of the server's item data turns its options on, as
  OpenMU's option types: `luck` is the luck flag, with one option without
  a number; `option` is the additional option's level (the option byte's
  low four bits, 1 to 15; Season 6 sends 1 to 4), its options numbered
  (`"number": 0`) by the option type the server sends in the byte's high
  four bits, their value by that level; `excellent` is the excellent byte,
  its options numbered 1 to 6, each turned on by the byte's bit number - 1;
  `ancientBonus` is the ancient byte's bonus level (its high four bits),
  with one option without a number, its value by that level;
  `ancientOption` is an ancient set's options, numbered from 1 (no
  definition has it yet: the item sets bring them); `wing` is the second and
  third tier wings' and the capes' options in the excellent byte, numbered
  1 to 6 as excellent options (both read the excellent byte, which holds
  wing options on wings and excellent options on every other item: of an
  item that links both, the one its byte holds counts and the loader
  reports the other, as for two definitions of one type; the loader also
  reports wing options on a horn, an error, and on any other item that is
  no wing, a warning). Each option group
  brings its type when it moves into data. An item links at most one
  definition of a type.
- `displayName`: the definition's name by language, English first.
- `openMu` and `server`: OpenMU's labels of the same definition (its GUID
  and its English name, which the exchange with the server will match by)
  and its values only the server reads (whether and how often a dropped
  item gets the options). The game reads neither.
- `options`: each names the attribute it raises (OpenMU's `Stats` name)
  and adds its value as it is (`add`), after the other additions
  (`addFinal`) or in per cent (`percent`). The value is an object:
  `{"values": 5}` is 5 at every level, `{"values": [4, 8, 12, 16]}` one
  value per level from level 1, the last one also above the list.
  `"levelType": "itemLevel"` takes the list by the item's + level from
  level 0 instead (the wings' HP, mana and command). `per`
  adds terms on the hero's attributes, each rounded down on its own:
  `{"values": 0, "per": [{"attribute": "level", "divisor": 20}]}` is the
  hero's level / 20 (`times` multiplies instead). The client reads `level`,
  `totalLevel` (level plus master level) and `masterLevel`, the master
  level only for a hero whose class has one (0 after a character is picked
  until the server sends the new hero's); a term on another attribute
  adds nothing. Such a value is computed again whenever
  the tooltip or the stats ask, so it grows with the hero, and stops at 0
  and 65535, what an option slot holds. `text`
  names its tooltip lines in `Tooltips/OptionTexts.json`, one name or a
  list in their order.

What an option does in the client is code, by its type, attribute and way
of adding: luck's option fills the item's luck slot with its value, which
the price and the mixes count as before and the character window adds up
into the [critical damage rate](#critical-damage-rate). An attribute the
client does not compute still shows its lines and adds nothing.

`Options/Option.json` holds the additional options, as OpenMU's (all with
OpenMU's server values: a 25 % chance, one per item):

| Definition | Attribute | Value by level | Lines | Items |
|---|---|---|---|---|
| `physicalDamageOption` | `physicalBaseDmg` | 4, 8, 12, 16 | Additional Dmg | Groups 0 to 4 but arrows, bolts and magic swords |
| `physicalAndWizardryDamageOption` | `baseDamageBonus` | 4, 8, 12, 16 | Additional Dmg, Additional Wizardry Dmg | Magic swords |
| `wizardryDamageOption` | `wizardryBaseDmg` | 4, 8, 12, 16 | Additional Wizardry Dmg | Group 5 but the summoner's books |
| `curseDamageOption` | `curseBaseDmg` | 4, 8, 12, 16 | Additional Curse Spell | The summoner's books |
| `defenseRateOption` | `defenseRatePvm` | 5, 10, 15, 20 | Additional defense rate | Shields |
| `defenseOption` | `defenseBase` | 4, 8, 12, 16 | Additional defense | Groups 7 to 11 |
| `jewelryHealthRecovery` | `healthRecoveryMultiplier` (per cent) | 1, 2, 3 | Automatic HP recovery | The rings 13/8, 13/9, 13/21 to 13/23 and the pendants 13/12, 13/13, 13/25 to 13/27 |
| `ringOfMagicMana` | `maximumMana` (per cent) | 1, 2, 3 | Max mana increased by | The Ring of Magic (13/24) |
| `pendantOfAbilityAg` | `maximumAbility` (per cent) | 1, 2, 3 | Max AG increased by | The Pendant of Ability (13/28) |

The lists end where Season 6 does; a level above a list counts as its
last value, and a longer list gives a server that sends more its own
values. A magic sword's one option fills one slot and shows two lines. The
other items of group 13 (the Transformation Rings, the quest items, Loch's
Feather and the others) have no additional option, as on OpenMU. The
Horn of Dinorant keeps its option flags in code until it moves into data.

`Options/Wings.json` holds the wings' options, as OpenMU's (`Wings.cs`):
one additional option definition per wing, named after it, and the wing
options of the excellent byte. Each wing's additional option is the option
type the server sends, numbered as OpenMU numbers it; a type the wing has
no option for gives none (the client before gave the first tier wings and
the Cape of Lord their option for any type). Damage, wizardry, curse and
defense are +4 to +16, recovery 1 to 4 %, and damage adds after the others
(`addFinal`, as OpenMU); OpenMU's server values: a 25 % chance, one per
item.

| Definition | Wing | Option types |
|---|---|---|
| `wingsOfElf` | 12/0 | 0 recovery |
| `wingsOfHeaven`, `wingsOfCurse` | 12/1, 12/41 | 0 wizardry |
| `wingsOfSatan` | 12/2 | 0 damage |
| `wingsOfSpirits` | 12/3 | 0 damage, 2 recovery |
| `wingsOfSoul` | 12/4 | 0 recovery, 2 wizardry |
| `wingsOfDragon`, `capeOfFighter` | 12/5, 12/49 | 0 recovery, 2 damage |
| `wingsOfDarkness` | 12/6 | 0 wizardry, 2 damage |
| `wingsOfDespair` | 12/42 | 0 curse, 2 wizardry |
| `capeOfLordOption` | 13/30 | 0 damage |
| `wingOfStorm`, `wingOfIllusion`, `capeOfEmperor`, `capeOfOverrule` | 12/36, 12/38, 12/40, 12/50 | 0 recovery, 2 defense, 3 damage |
| `wingOfEternal` | 12/37 | 0 recovery, 2 defense, 3 wizardry |
| `wingOfRuin` | 12/39 | 0 recovery, 2 wizardry, 3 damage |
| `wingOfDimension` | 12/43 | 0 recovery, 2 curse, 3 wizardry |

The wing options (type `wing`, a 10 % chance, one per item on OpenMU):

| Definition | Wings | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|---|
| `secondTierWing` | 12/3 to 12/6, 12/42 | Max HP +50 to +125 | Max mana +50 to +125 | Ignore defense 3 % | Max AG +50 | Attack speed +5 |
| `capeOfFighterWing` | 12/49 | Max HP | Max mana | Ignore defense 3 % | – | – |
| `capeOfLord` | 13/30 | Max HP | Max mana | Ignore defense 3 % | Command +10 to +85 | – |
| `thirdTierWing` | 12/36 to 12/40, 12/43, 12/50 | Ignore defense 5 % | Reflect damage 5 % | Full life recovery 5 % | Full mana recovery 5 % | – |

HP, mana and command go by the item's + level (`"levelType": "itemLevel"`,
16 values from +0). The second tier wings' AG and attack speed are the
client's: OpenMU's "2nd Wing Options" have the first three only, and Season
6 never applied the two; the client keeps them, so the exchange shows them
as the client's. The Cape of Fighter keeps the first three in a definition
of its own, as before; it and `secondTierWing` both carry OpenMU's "2nd Wing
Options" label. The wing options take their slots before the skill and luck,
as before, and wings with wing options are not excellent (see below).

`Options/Excellent.json` holds the excellent options, as OpenMU's (OpenMU's
server values: a 0.1 % chance, two per item). Each option is the byte's bit
number - 1; the tooltip lists them from number 6 down, as before.

| Number | `excellentDefense` | `excellentPhysicalAttack` / `excellentWizardryAttack` |
|---|---|---|
| 1 | `moneyAmountRate` 30 %: Zen after hunting | `manaAfterMonsterKillMultiplier` 8: Mana after hunting (mana / 8) |
| 2 | `defenseRatePvm` 10 %: Defense success rate | `healthAfterMonsterKillMultiplier` 8: Life after hunting (life / 8) |
| 3 | `damageReflection` 5 % | `attackSpeedAny` +7 |
| 4 | `armorDamageDecrease` 4 % | `physicalBaseDmgIncrease` / `wizardryBaseDmgIncrease` 2 % |
| 5 | `maximumMana` 4 % | `physicalBaseDmg` / `wizardryBaseDmg` + level / 20 |
| 6 | `maximumHealth` 4 % | `excellentDamageChance` 10 % |

The client's stats add the damage and wizardry per cent, the defense rate
per cent and level / 20 with the definitions' values; the server computes
the other options (the attack speed among them), whose lines the tooltip
shows.

The defensive options go to groups 6 to 11 and the rings 13/8, 13/9 and
13/21 to 13/24; the physical attack options to groups 0 to 4 and the
pendants 13/13, 13/26 and 13/28; the wizardry attack options to group 5
(the summoner's books too, whose stats add them to the curse damage, a
known difference from OpenMU) and the pendants 13/12, 13/25 and 13/27.
Arrows and bolts have none, as on Season 6 and OpenMU.

The Zen option is +30 %, Season 6's value; OpenMU has +40 %. "Level / 20"
divides level plus master level (`totalLevel`), rounded down, as the
Season 6 servers and OpenMU do; the client before divided the hero's level
only, so a level 400 hero with 200 master levels now gets +30, not +20.

"Excellent" (the name's prefix and green colour, the excellent +15
durability, the tooltip state `excellent`, the ground label's excellent
style, the excellent stat bonus and level requirement) means an active excellent option: the item links an
excellent definition with an option its byte turns on. Wings with wing
options use the byte for those, and the Horn of Fenrir for its kind
(Destroy, Protect, Illusion), so they are not excellent by it; the Horn of
Fenrir with a kind keeps the ground label's excellent style, as in the
original client (a rule of the [ground labels](#ground-labels) only it
meets: the other horns' byte is never set). The mixes, the MU
Helper's excellent pick-up, the excellent glow, the durability per cent and
the drop level's excellent bonus still read the byte. The durability per
cent (what wear takes off the stats) reads it only for weapons, shields
and armour, whose byte holds excellent options; wings pass no excellent
flags to it.

`Options/Ancient.json` holds the ancient bonus, as OpenMU's "Ancient Bonus
of Total Strength" and the others: an item of an ancient set raises a stat
by its bonus level, +5 at level 1 and +10 at level 2.

| Name | Attribute | Value | `attackType` |
|---|---|---|---|
| `ancientBonusStrength` | `totalStrength` | `[5, 10]` | 1 |
| `ancientBonusAgility` | `totalAgility` | `[5, 10]` | 2 |
| `ancientBonusEnergy` | `totalEnergy` | `[5, 10]` | 3 |
| `ancientBonusVitality` | `totalVitality` | `[5, 10]` | 4 |

No item links them: until the item sets link a bonus to each item of a
set, the item's `attackType` picks the definition by these names (the last
column), as the code before them picked the stat. The attribute decides the
stat the bonus adds to (strength, agility, energy, vitality; another one
adds nothing), and the value list its value; a bonus level above the list
takes its last entry (servers send 1 and 2; the ancient byte holds up to
15). The elemental rings and pendants keep their second line,
"Increase Attribute Damage", in code until the item sets.

`Tooltips/OptionTexts.json` holds the lines' texts:

```json
{
  "formatVersion": 1,
  "texts": {
    "luckCriticalDamage": {
      "en": "Luck (critical damage rate +{value}%)",
      "de": "Glück (kritische Schadensrate +{value}%)"
    }
  }
}
```

`{value}` is the option's value at the item's level (luck's is 5), and
`{divisor}` the divisor of its first term that has one: the excellent
"+level/{divisor}" shows the 20 of its `{"attribute": "level", "divisor":
20}`, and "+Mana/{value}" the 8 of the mana option. The lines are in the
UI's language, English where a text has no translation.

### Critical damage rate

The character window shows the critical damage rate under the strength's
lines: the chance that a hit is critical, which deals the maximum damage. The
server rolls it (OpenMU's `CriticalDamageChance`), and the client adds it up
the same way to show it:

| Part | Adds |
|---|---|
| Luck | The luck option's value (`Options/Luck.json`: 5 %) for each worn item with luck, while the item is not broken and the hero meets its requirements |
| Set options | The active ancient set options "Increase critical damage rate" (the full Warrior set: 5 %) |
| Socket options | The seed spheres' option "Critical damage rate" (Lightning: 8 % to 12 % by sphere level), while the item is not broken |
| Own buff | While it is on: the Wizard's Expansion of Wizardry Mastery or the Dark Lord's Critical Damage Increase with its third power-up. It adds the value of that master skill, as the server sends it with the master skill tree |
| Scroll of Battle | While its buff is on: 20 % (OpenMU's buff items) |

No stat changes the rate; stats only change how much a critical hit adds
(the Dark Lord's Critical Damage Increase). The line shows what the worn
items add, in the window's colour for items once it is above 0, and what the
buff adds in brackets, in the colour for buffs: `Critical damage rate: 33%
(+9%)`. With the pointer over it, the window lists each part above 0 and the
total; the Scroll of Battle counts with the buffs.

The client can't tell who cast a buff. A buff counts as the hero's own when
the hero has its skill (for the rate, its master skill), and then with the
hero's own values; a buff from a party member who has other values is shown
with the hero's, and a buff the hero can't cast isn't counted, since its
value comes from the caster's master skill.

Luck and the other options count while the hero meets the item's
requirements, as everywhere in the client. OpenMU counts every worn item that
is not broken, so the two differ while the hero wears an item whose
requirements a lost stat bonus (a set's, a buff's) no longer meets.

The original client had a sum of the luck slots' values, but nothing called
it, nothing showed it, and luck's value in the slot was 0.

The damage line above it has a hint too, with what a hit deals before the
target's defense: a normal hit (the line's range), a critical hit (the
maximum plus the critical damage bonus) and an excellent hit (the maximum
× 1.2, plus the excellent damage bonus and the critical damage bonus). When
something adds to the critical damage bonus, the hint lists each part above 0
and their total:

| Part | Adds to every critical hit |
|---|---|
| Set options | The active ancient set options "Increase critical damage" (the Cloud set: 50) |
| Harmony options | A weapon's or staff's harmony option "Increase critical damage", while the item's level reaches the option's level |
| Socket options | The seed spheres' option "Critical damage" (Lightning: 30 to 50 by sphere level in the client's data; OpenMU has 15 to 40, a known difference), while the item is not broken |
| Own buff | While it is on: the Dark Lord's Increase Critical Damage, 1 per 30 energy and 1 per 25 command, plus its first power-up's value. The damage line takes the colour for buffs meanwhile |

The excellent damage bonus comes from ancient set options and seed spheres.

A broken socket item adds none of its seed spheres, as on the server: not
these parts, and not its other socket options and socket set bonus either
(damage, defense, attack speed, skill damage, the stat bonuses). A stat bonus
lost that way can also leave another worn item's requirements unmet, and then
that item's options stop counting too.

As with the rate, the buff counts when the hero has the skill, with the
hero's energy and command; a buff from a party member is counted only that
way, since its value comes from that member's energy and command.

### Command

A Dark Lord's command row in the character window has a hint too: with the
pointer over the row, it lists what the command adds. The attack rate follows
the server's formula (OpenMU's `ClassDarkLord`), the pets their
[pet stats](#pet-stats), and the guild size the original client's rule, which
its guild window shows. With the shipped data:

| Part | Adds | Rule |
|---|---|---|
| Attack rate (PvM) | 1 per 10 command | server |
| Dark Raven damage | 1 per 8 command to the minimum, 1 per 4 to the maximum | pet stats (the server's) |
| Dark Raven attack speed | 1 per 50 command | pet stats (the server's) |
| Dark Horse damage | 1 per 10 command to the minimum; the maximum is 150 % of the whole minimum | pet stats (the client's) |
| Dark Horse attack speed | 1 per 50 command | pet stats (the client's) |
| Guild members as guild master | 1 per 10 command on top of 1 per 10 levels, at most 80 together | client |

The command counts with what items and buffs add to it, as on the server. A
part that adds nothing has no line, and without any part the row has no hint.
A pet's line shows each stat with the command less the stat without it, with
the pet's level and the hero's strength, so a share of the whole minimum (the
Dark Horse's maximum) comes out as the pet window shows it. The guild line
shows only the members the command adds, so near the cap of 80
it adds less, and at the cap nothing. The guild window shows the whole limit:
1 per 10 levels for every class, plus the Dark Lord's command, including
bonuses from items and buffs, at 1 member per 10 command.

The client's rules are not the server's. OpenMU does not check the guild size,
so a server can allow more members. It has no Dark Horse damage or attack
speed either: the command reaches the horse through the Earthshake skill, whose
damage bonus counts 1 per 5 command.

The hint names the pets by their item names (`{item:13,5}`, `{item:13,4}`),
so it follows the language, "Translate item names" and the item editor's
names. It shows the command's part only, so the pet window can show more: it
also adds the right-hand weapon's pet damage percentage (a scepter's) to the
Dark Raven's damage. The hint leaves out what the command adds elsewhere:
Increase Critical Damage's 1 per 25 command shows in the damage line's hint
while the buff is on, and the server's own parts (AG, SD, the Fenrir's damage)
are not counted by the client.

The breakdown is a hint rather than lines under the command row, as the other
attributes have: the row is the window's last, with no room under it.

### Pet stats

The Dark Raven's and the Dark Horse's damage, attack speed and attack
success rate, which the pet window shows, are formulas in their items' `petStats`. The game reads the
Dark Raven's (13,5) for the raven and the Dark Horse's (13,4) for the horse:

```json
"petStats": {
  "minimumDamage": {"perPetLevel": 5, "strengthDivisor": 10, "commandDivisor": 10},
  "maximumDamage": {"minimumPercent": 150},
  "attackSpeed": {"add": 20, "perPetLevel": 4, "petLevelDivisor": 5, "commandDivisor": 50}
}
```

Each of `minimumDamage`, `maximumDamage`, `attackSpeed` and `attackSuccess` is

`add` + pet level × `perPetLevel` / `petLevelDivisor` + strength /
`strengthDivisor` + command / `commandDivisor` + minimum damage ×
`minimumPercent` / 100,

with each division rounded down. A divisor of 0 leaves its term out, and a
left-out term is 0 (`petLevelDivisor`: 1). Strength and command count with
what items and buffs add to them. The minimum damage comes first, so the
other formulas can take a share of it. Each stat is limited to 0–65,535, the range the
pet window supports. The shipped
Dark Raven has OpenMU's `ClassDarkLord` formulas (180 + 15 per level +
command / 8 to 200 + 15 per level + command / 4, attack speed 20 + level × 4
/ 5 + command / 50); the shipped Dark Horse has the original client's (strength
/ 10 + command / 10 + 5 per level, its maximum 150 % of that, and the raven's
attack speed). The shipped attack success rate is 1,000 plus 16 per pet
level for both pets. A missing attack success formula evaluates to zero.
Command contributions to custom attack success formulas appear in the hint.
OpenMU defines the raven formulas on the character class, so
the item exchange omits `petStats`.

Loading and the item checks report a value that is not a whole number, an
unknown name, a negative divisor or share, a per level term with a level
divisor of 0, a share of the minimum damage in the minimum damage, and pet
stats on an item without the `darkLordPet` tag. A tagged item with missing or
empty pet stats also produces a warning. The Item Basics window edits
them under **Pet stats**, for items with that tag or with pet stats.

### Option rules

`Options/OptionRules.json` says which definitions an item's data gives it.
The game does not read it: the editor writes the items' lists from it (Item
Options' **Rules** tab edits it).

```json
{
  "formatVersion": 1,
  "rules": [
    {"options": [], "tags": ["ammunition"]},
    {"options": ["luck", "physicalAndWizardryDamageOption", "excellentPhysicalAttack"], "tags": ["magicSword"]},
    {"options": ["luck", "physicalDamageOption", "excellentPhysicalAttack"], "group": [0, 1, 2, 3, 4]},
    {"options": ["luck", "curseDamageOption", "excellentWizardryAttack"], "group": [5], "tags": ["summonerBook"]},
    {"options": ["luck", "wizardryDamageOption", "excellentWizardryAttack"], "group": [5]},
    {"options": ["luck", "defenseRateOption", "excellentDefense"], "group": [6]},
    {"options": ["luck", "defenseOption", "excellentDefense"], "group": [7, 8, 9, 10, 11]},
    {"options": ["luck"], "group": [12], "numbers": [0, 1, 2, 3, 4, 5, 6, 41, 42, 49]},
    {"options": ["luck"], "slot": ["wings"], "wingTier": ["third"]},
    {"options": ["luck"], "group": [13], "numbers": [30]},
    {"options": ["jewelryHealthRecovery", "excellentDefense"], "group": [13], "numbers": [8, 9, 21, 22, 23]},
    {"options": ["ringOfMagicMana", "excellentDefense"], "group": [13], "numbers": [24]},
    {"options": ["jewelryHealthRecovery", "excellentWizardryAttack"], "group": [13], "numbers": [12, 25, 27]},
    {"options": ["jewelryHealthRecovery", "excellentPhysicalAttack"], "group": [13], "numbers": [13, 26]},
    {"options": ["pendantOfAbilityAg", "excellentPhysicalAttack"], "group": [13], "numbers": [28]}
  ]
}
```

The first rule an item matches gives its list, and an item no rule matches
gets none. A rule has the conditions of the [profile rules](#item-stats-by-level)
(`group`, `slot`, `wingTier`, `weaponKind`, `tags`, `requirements`) and two
more: `numbers`, item numbers (with `group`), and a tag with `!` before it
(`"!ammunition"`), which an item meets when it does not have the tag. The
shipped rules give luck to the items the client gave it before: groups 0
to 11 but arrows and bolts, the wings 12/0 to 12/6, 12/41 and 12/42, the
Cape of Fighter (12/49), the Cape of Lord (13/30) and the third tier
wings; and the additional and excellent options above. Since the first
rule counts, a rule lists all of its items' definitions. A test checks
that every shipped item's list is the one its rules give.

**Problems** (see [Loading and errors](#loading-and-errors)). Fatal: a
file that cannot be read or is no JSON, a missing or newer
`formatVersion`, a definition without `name`, `type`, `displayName` (with
English) or `options`, a type the game does not know, a name used twice,
an option without `attribute` or with none or more than one of `add`,
`addFinal` and `percent`, a value that is no object of whole numbers from
0 to 65535 or that has `perLevel`, a term (`per`) without `attribute` or
without exactly one of `times` and `divisor` (whole numbers from 1), a
number used twice in a definition, an additional option's number above 15,
an excellent or wing option's number outside 1 to 6, a `levelType`
other than `itemLevel`, an ancient set option's
number below 1, a luck or ancient bonus definition with more than one
option or a numbered one, OpenMU
labels or server values of the wrong kind, and a rule naming a
definition that does not exist or a condition it does not have. Errors:
an item linking a definition that does not exist (the link is left out)
or two of one type (the one left out is named), wings or a horn
mount linking excellent options (the excellent byte of wings holds their
wing options, the Horn of Fenrir's its kind; no horn is excellent), a
horn mount linking wing options, an option naming a text
the texts do not have, and a text without English or with a placeholder
other than `{value}` and `{divisor}` (the lines that name it are left
out). Warnings:
unknown fields, an attribute the client does not compute, a term on a hero
attribute the client does not read, a `levelType` on one value (it is
left out), a list longer than its levels (more than 15 values, or 16 by the item's level: the rest is never used), an item that is no wing linking wing options (its excellent
byte holds excellent options), a text with `{divisor}` on an option
without a term that has a divisor (the line shows 0 there) or with several
(it shows the first one's), a definition no
item and no rule links (but the four ancient bonus definitions the item's
`attackType` picks), an item linking an ancient
bonus or set options (the link does nothing), an ancient bonus name
`attackType` picks that no `ancientBonus` definition has (those items show
and add no bonus), a text no option names and a text in a language the
game has no texts in.

---

## Ancient set options

What an ancient set gives is not in the item files: `Data/Local/ItemSetType.bmd`
says which items belong to which set, and
`Data/Local/<Eng|Por|Spn>/ItemSetOption_<Eng|Por|Spn>.bmd` holds each set's
name and options. A set has standard options (the first counts from two of its
items worn, each further one from one more item), up to two ext options (from
two items) and up to five full options (with the complete set). An option is a
number and a value:

| Number | Option |
|---|---|
| 0 to 23 | Strength, agility, energy, stamina, command; min and max damage; wizardry damage; damage; attack success rate; defense; max life, mana and AG; AG recovery; critical damage rate and critical damage; excellent damage rate and excellent damage; skill damage; double damage rate; ignore the enemy's defense; defense with a shield; damage with a two-handed weapon |
| 24 to 28 | Not supported. In the original client these were class bonuses that grew with a stat; no set uses them, in the shipped data or in OpenMU. A set that has one gets nothing for it and shows no line |
| 29 to 35 | Damage of one element's skills (the skill's mastery type): 29 ice, 30 poison, 31 lightning, 32 fire, 33 earth, 34 wind, 35 water |

The element options (29 to 35) count only for a class the set names in its
class requirement: 1 for the class as it is, 2 only once it has its second
class (Soul Master, Blade Knight, Muse Elf, Bloody Summoner), as in the
original client. A set that names no class gives them to nobody. The client
adds them to the skill damage it shows; OpenMU has no such option, so the
server's damage does not include them.

Typing a set's name after `/` in the chat shows the set's options with their
values: standard options blue, ext options green, full options yellow.
Capitals and the apostrophe (`'` or the typographic `’` some names use) don't
matter, and the trailing `s` is optional: `/Warrior`, `/warrior`, `/Warriors`
and `/Warrior's` all show the set "Warrior's". When a text fits two sets, the
set whose name it is (apart from capitals and the apostrophe's form) wins, then
the set with the lower number; an item named like the text (`/<item name>`)
opens before any set. No two shipped sets, and no set and item, fit the same
text. The original client needed the exact name.

---

## Loading and errors

At startup all `*.json` files in `Data/Items`, `Stats/ItemStats.json` and the
[option files](#item-options) are read and checked. Problems have three levels, the same in every data area
and editor tool: **fatal** ones make the data unusable, **errors** name
something that is missing (the game runs without it), **warnings** are worth
knowing.

**Fatal problems** stop the start with a message that names the file, the
item and the field (**Copy text** copies it). All problems are also written to
`MuError.log`. Fatal problems are:

- invalid JSON, a missing or unsupported `formatVersion`, an invalid `group`
- an item without `number` or `name`, a number outside 0–511
- a value that does not fit its field (e.g. `width: 256`) or has the wrong
  type
- an item defined more than once
- an item without an English name
- a name containing `||`
- a name that is not a text, e.g. `"pt": 5`
- a language code that is empty or has other characters than letters,
  digits and `-` (e.g. `"p=t"`)
- a `slot`, `wingTier`, `weaponKind` or tag name that does not exist
- a `statProfile` that is not a name of letters and digits, or that the
  item stat file does not have
- an `options` field that is not a list of names
- a `requirementsByLevel` entry that is not a requirement or not one number
  or 16 numbers from 0 to 65535

**Warnings** are logged, and the game starts anyway:

- unknown fields (they are ignored)
- names longer than 49 characters (the game shows them cut)
- a `wingTier` on an item whose slot is not `wings`
- a `weaponKind` on an item that is not in the slot of its kind: bows,
  shields and books need `offHand`, the other kinds `mainHand`
- no `weaponKind` on an item whose group and slot give one, as in item files
  saved before the kind existed for that group: the game then treats the
  item as no weapon of that kind
- a `potionPriority` on an item without a `healingPotion`, `manaPotion`,
  `complexPotion` or `shieldPotion` tag (nothing reads it there)
- an `excellentBonus` on an item without damage or magic power, or whose
  stat profile has no excellent term for its damage or magic power (the
  bonus takes the term's place, so it does not count there)
- `excellentRaisesLevel: false` on an item without a level requirement
- an `attackType` above 4: it picks no [ancient bonus](#item-options)
  (1 strength, 2 agility, 3 energy, 4 vitality), so the item has none
- a `requirementsByLevel` entry next to a base value of the same requirement
- a name in a language the game has no UI texts for (it is never shown)
- no `statProfile` on an item the profile rules give one, as in item files
  saved before the field: the item has the default until an edit or a bmd
  import gives it the profile (`"default"` keeps the default without a
  warning)
- a `slot` written as a number, as files saved before tags existed have
  it; the number is read, and saving writes the name

An automated test loads the shipped item data, so a pull request with
broken item data fails its checks.

## Item models

Which 3D model an item shows is set in `src/bin/Data/Items/Models/`, one
file per item group with the same file names as the item files, and
`SharedModels.json` with the models that several items use (see
[Shared models](#shared-models)) and `PartModels.json` with the models
that are drawn with items but are no items (see [Part models](#part-models)). They are separate from the item files
because they only matter to the client; the item files hold what client
and server share.

```json
{
  "formatVersion": 1,
  "group": 13,
  "models": [
    {
      "number": 4,
      "file": "Data/Item/DarkHorseHorn.bmd",
      "textureFolders": ["Item", "Skill"],
      "inventory": {
        "rotation": [-90, -90, 0],
        "scale": 0.0015
      }
    }
  ]
}
```

| Field | Meaning |
|---|---|
| `number` | The item number (0–511) in the file's group. |
| `file` | The `.bmd` model, relative to the game folder, with `/` between folders. |
| `model` | The name of a shared model, instead of `file`, `textureFolders`, `noneBlendMeshes` and `meshNames`; see [Shared models](#shared-models). |
| `textureFolders` | Folders below `Data/` with the model's textures. Each texture is taken from the **first** folder that has it. Without folders the model has no textures. |
| `noneBlendMeshes` | Mesh numbers (from 0) that are drawn without blending. Optional. |
| `meshNames` | A name for each part (mesh) by its number, as `{"0": "Shaft", "1": "Crystal"}`, which the editor shows: 1 to 32 characters without a space at either end. Only shown, so a name that can't be one, or a key that is no mesh number from 0 to 49, is a warning that leaves it out. Optional. |
| `inventory` | How the item is drawn in the inventory, see below. Optional. |
| `ground` | How the item lies on the ground, see below. Optional. |
| `glow` | How the item glows, see below. Optional. |
| `renderStyle` | The look of the model when it is more than a plain textured model, see below. Optional. |
| `renderStyleValues` | The values the item sets for the fields of its render style that each item sets, by their names: `{"color": [0.9, 0.1, 0.2]}`; see [Render styles and effects](#render-styles-and-effects). Optional. |
| `effect` | What the model does before it is drawn (sprites and particles on its bones, a pulsing glow mesh, ...), see below. Optional. |
| `effectValues` | The values the item sets for the fields of its effect that each item sets, like `renderStyleValues`. Optional. |
| `cloth` | `true` for capes that are worn as cloth: when one is put on or taken off, the character's cloth is deleted, so the next cape builds its own. Optional. The flag does not make a cape cloth; which capes are drawn as cloth, and how, is still decided in code. |
| `material` | `{ "specular": 0.5, "roughness": 0.4, "metallic": 1 }`: `specular` is the strength of the highlight under Enhanced lighting, 0 (none) to 1; see [enhanced-look.md](enhanced-look.md). `roughness` and `metallic` (0 to 1, glTF's metallic-roughness values) are for a surface shading that uses them (a frame extension's `AdjustSurfaceMaterial`); the built-in shading ignores them. Each is optional. |

`inventory` and `ground` hold these values; a missing value has the
default, which is the look of items without values of their own:

| Value | Meaning | Default |
|---|---|---|
| `inventory.anchor` | Where the model sits in its slot, as a share of the slot width and height from the top left corner. | `[0.5, 0.6]` |
| `inventory.offset` | Moves the model from there: `[x, y]`, or `[x, y, z]` to also move it in depth. | `[0, 0]` |
| `inventory.rotation` | Degrees around x, y and z. | `[270, -10, 0]` |
| `inventory.scale` | Size of the model. | `0.0025` |
| `inventory.bodyHeight`, `ground.bodyHeight` | For armor, which is drawn on the character skeleton: how far down it sits (e.g. `-160` for helms). | `0` |
| `ground.rotation` | Degrees around x, y and z. | `[0, 0, -45]` |
| `ground.scale` | Size of the model on the ground. Without it the item keeps the size all dropped items have. | none |

In the inventory every item turns while the mouse is on it, and gamble
items (tag `gambleItem`) turn slowly all the time.

The Rage Fighter armors (8,59), (8,60), (8,61) and (8,73) are drawn in the
inventory with models of their own (`MODEL_ARMORINVEN_*`), with the
`inventory` values of their entry.

`glow` holds how the item glows. Which glow an item gets for its level,
excellent options or ancient set is decided by the game; these values
only set its colors, its meshes and the level it glows like. Colors are
names from the glow color list, see below.

```json
"glow": { "color": "ice", "meshes": [2], "shineColor": "orange", "excellentMesh": 2 }
```

| Value | Meaning | Default |
|---|---|---|
| `level` | The level the item glows like instead of its own: one level, e.g. `8` for jewels and `0` for wings, or a list of 16, one for each item level from 0 to 15 (arrows, Devil's Square items). Levels above 15 do not glow. | its level |
| `color` | Color of the glow of items +7 and up. | `orange` |
| `meshes` / `hiddenMesh` | The glow is only on these meshes (`[0, 1]`), or on all meshes but this one (`1`). | all meshes |
| `glowAgainInWhite` | The glow of items +7 and up draws this mesh again after the others, in white light, and what is drawn after it glows on that mesh (the Deadly Staff: `1`). | none |
| `shineColor` | The extra shine of items +11 and up tints the light of the item with this color. | `white` |
| `shineWhite` | `true`: the shine is plain white instead. | `false` |
| `shineMeshes` / `shineHiddenMesh` | Like `meshes` / `hiddenMesh`, for the shine and for the glow of ancient items. | all meshes |
| `shineBelowPlus3` | The shine of items +0 to +2, a name from the shine list (see below): `"seal"`. | none: drawn plainly |
| `ancientColor` | Color of the glow of ancient items. | `azure` |
| `excellent` | `false`: excellent items do not glow (wings and capes). | `true` |
| `excellentMesh` | The excellent glow is only on this mesh. | all meshes |
| `excellentMeshWithoutSkin` | The same, when the item is drawn without the character, in the inventory and on the ground. | `excellentMesh` |

The glow colors are named in `src/bin/Data/Effects/GlowColors.json`, as
red, green and blue from 0 to 1:

```json
{ "formatVersion": 1, "colors": { "orange": [1, 0.5, 0], "gold": [1, 0.7, 0.2] } }
```

A name has only letters and digits. A new color is added to the list and
can then be used by any item; a name that is not in the list stops the
start with a message, and so does a list without the defaults (`orange`,
`white`, `azure`). The item editor adds colors, changes their values and
removes the ones no item uses (the [Colors window's Glow root](#glow-colors)), and Save Items
writes the file in this form, one color a line.

The glow of monsters, and of the event models that level variants are
drawn with, is still set in code; changing the list does not change them.

The shines below +3 are named in `src/bin/Data/Effects/Shines.json`. At +0
to +2 an item whose glow names one is drawn in its light times `light` (left
out: in the light the model has), then each pass draws glowing on the shine
meshes, in the shine color times its `brightness` and `opacity`: `kind`
`texture` with the meshes' own texture, `reflection` with a reflection that
moves as its `motion` says (the [motions of a look's layer](#render-styles-and-effects),
`slowDrift` when left out). `opacity` and `brightness` are 1 when left out.

```json
{ "formatVersion": 1, "shines": [
  { "name": "seal", "light": 0.9, "passes": [
    {"kind": "reflection", "motion": "fastSweep", "opacity": 1.5, "brightness": 1.5},
    {"kind": "reflection", "motion": "swirl"} ] } ] }
```

The shipped list has `harmony` (the Jewel of Harmony, the Moonstone Pendant
and the Illusion Sorcerer Covenant), `seal` (the Seals and Master Seals) and
`cursedCastleWater`. A name a glow uses that is not in the list stops the
start with a message.

`renderStyle` names the look of models that are more than a plain textured
model: chrome layers, glowing or animated meshes, a texture of their own
for the inventory, ...

```json
{ "number": 15, "file": "Data/Player/ArmorMale16.bmd", "textureFolders": ["Player"], "renderStyle": "stormCrow" }
```

A render style is a named look in `Data/Effects/RenderStyles.json` (see
[Render styles and effects](#render-styles-and-effects)), or one
still in code, listed at the end of
`src/source/Render/Items/ItemRenderStyles.cpp`; the looks move from the code
into the file step by step, and the game looks a name up in the file first.
Items with the same look share a style (the Storm Crow set, the archangel
staff and crossbow, …), and a few plain looks have names of their own:
`textured` (drawn with its texture only, whatever the drawing asks for),
`texturedAllMeshes`, `chromeMesh0` and `chromeMesh1` (a chrome shine on
one mesh), `onlyMesh0WithoutSkin`, `onlyMesh1WithoutSkin` and
`onlyMesh2WithoutSkin` (in the inventory and on the ground only the armor
mesh, without the character skin). An item without `renderStyle` is drawn
plainly; a new look is made in the [Style Editor](#style-editor).

Most styles fit any item. A look picks a mesh, a texture or a color for
each of its items with the values each item sets (see
[Render styles and effects](#render-styles-and-effects)):
`violentWindToEternalWingHelm`, `…Armor` and `…Pants` (items 39 to 44) the
inventory mesh or texture of each set, `divineAndSuccubusSkin` and
`luckyItem` theirs, `socketSeed` and `socketSeedSphere` the color of the
seed, `characterCard` the glow texture of the card, and `sylphWindBow` the
glow texture, scroll and light of each weapon. An item that sets no values
draws the look's defaults.

Some styles only apply to some drawings, and the model is drawn plainly
otherwise: `runeBlade`, `greatScepter`, `grandSoulShield`, the
`violentWindToEternalWing…` styles and the Magic Gladiator sets' `stormCrow`,
`thunderHawk` and `hurricane` not for doppelgangers, `monsterBattleBow`
only in the hands of the Metal Balrog and the Orc Archer of Doom,
`helperNpcPlate` only on the helper NPCs (Luke and Leo the Helper, Helper
Ellen; in the code the flag of a PC room look, which no player gets).

How an item shines below +3 is no part of its style: its glow names the
shine (`shineBelowPlus3`, see the glow values above).

`effect` names what the model does before it is drawn:

```json
{ "number": 37, "file": "Data/Item/wing09.bmd", "textureFolders": ["Item"], "effect": "wingOfEternal" }
```

An effect is a named look in `Data/Effects/Effects.json` (see
[Render styles and effects](#render-styles-and-effects)). An effect runs
every frame before the model is drawn and can:

- place sprites, particles and lightning on bones of the model, so they
  follow its animation (the Devil's Key and Invitation, Rena, the wings of
  the third tier, the Wings of Darkness);
- change values of the drawing: a pulsing glow mesh (`wingsOfDragon`,
  `wingsOfSoul`, `redSpirit`, `staffOfKundun`, `divineSet`), a mesh hidden
  by level (`hiddenMeshByLevel` of the Siege Potion and the Contract,
  `hideMesh1`), the level potions glow like (`potion`: +7 at every level
  above 0).

The glow values of 39 weapons, shields, wings and orbs are effects as
well: `pulsingGlow` (a glow mesh, or `"all"`, whose strength waves),
`flickeringGlow`, `glowingMesh`, `shimmeringGlow` and `shimmeringPulse`
(a glow that jumps over the texture), `scrollingDown` (the Bill of Balrog)
and `hideMesh2` / `hideMesh1` (the Rune Blade, the Elemental Mace and Shield,
the Dragon Spear). They apply on every drawing, on the ground too, and a
held item's shadow leaves out the mesh its effect hides.

An effect never draws the model: the looks that draw their model
themselves are render styles that draw alone (the Dark Lord's scrolls,
`fruits`, `spirit`, `firecracker`, `gmGift`, `meshesPerLevel`), and
`billOfBalrog` draws an extra pass before the model.

Items with the same effect share it. The socket seeds and spheres and
zen have no effect; they glow like level 0 (`"glow": {"level": 0}`), whatever
their level.

The effects of the event models that level variants are drawn with stay in
code; they get model entries later.

- All item models are loaded at startup, on the loading screen.
- An item without a model entry is not drawn, unless code draws it at some
  levels with other models: the Wizard's Ring (event models at +0 and +1
  to +3) and the Weapon of Archangel (the archangel weapons, small, at +0
  to +2). Some items are drawn with the model of another item or with an
  effect model; that choice (`Render::Items::Display::FindInventoryModel`
  for the inventory), and the look of those effect models, is still made
  in code. So is the look of items that changes with their level (level
  variants, e.g. the Box of Luck); they become items of their own later.
- Models that are not item models (effects, monsters, the character
  bodies) are not in these files.
- Write paths with the upper and lower case of the files, so the game
  also finds them on Linux and macOS.

Model files are checked like the item files: invalid JSON, a missing
`number`, a missing `file` (without `model`), a file that is not a
`.bmd`, a path that leaves the game folder (starting with `/`, a drive
letter or `..`), `\` in a path, display or glow values of the wrong kind
(e.g. a rotation with two numbers, a scale of 0 or a color value above
1), an item with two models, `model` together with `file`,
`textureFolders`, `noneBlendMeshes` or `meshNames`, a `model` that is not in
`SharedModels.json`, or a shared model defined twice stop the start with
a message; unknown fields and a shared model that no item uses are
warnings. The automated tests also check that every number with a model
has an entry in the item files, that every model file and texture folder
exists, that every texture of a model is in one of its
texture folders, that every texture is a `.jpg` or `.tga` texture, and
that every model file that several items use is a shared model.

When a model file or a texture cannot be loaded, one message after
loading lists the problems (up to 10; all of them are in `MuError.log`).
**Continue** keeps loading, the items are then drawn without the missing
parts; **Quit** closes the game; **Copy text** copies the message, e.g.
for a bug report. Each line says what to fix:

```
Storm Hard Glove (0,33): texture Item762_Armor.jpg (Item762_Armor.OZJ) of mesh 1 of
Data/Item/Sword34.bmd not found or not readable in Data/Item/ (Data/Items/Models/Group00_Sword.json)
```

The problems are:

| Problem | Kind |
|---|---|
| The `.bmd` file could not be opened (it is missing or not a valid model). | error |
| A texture is in none of the texture folders, or could not be read. | error |
| A texture is not a `.jpg` or `.tga` texture; the game cannot load other types. | error |
| A texture is in none of the texture folders, but another model loaded it before; that one is used. The warning names the folder to add to `textureFolders`. | warning |
| `noneBlendMeshes` has a mesh number the model does not have. | warning |
| A `glow` value names a mesh the model does not have; that glow is not drawn (a hidden mesh: the glow is on all meshes). | warning |
| `renderStyle` names a style that does not exist; the model is drawn plainly. | warning |
| `effect` names an effect that does not exist; the model is drawn without it. | warning |

A model file can be in the formats of the Season 6 client (BMD versions
10 and 12) or in the encrypted format of later seasons' models (version
14); files of other versions cannot be opened. The version is the fourth
byte of the file, after `BMD`.

The model names textures as `.jpg`/`.tga`; the game reads the encrypted
copies with the same name, `.OZJ`/`.OZT`. Meshes whose texture name starts
with `hid` are not drawn, so their texture is not loaded.

On Linux the game itself hands out the copied text, so it may only be
pastable while the game runs. The text is in `MuError.log` as well.

### Render styles and effects

The render styles that are data are in `Data/Effects/RenderStyles.json`: a
format version, the kind, the folders the [Style Editor](#style-editor) sorts
them in, and the looks sorted by name.

```json
{
  "formatVersion": 1,
  "kind": "renderStyle",
  "lookFolders": [{"name": "Scepters", "looks": ["masterScepter"]}],
  "looks": [
    {
      "name": "masterScepter",
      "layers": [
        {"kind": "texture", "opacity": "drawing"},
        {"kind": "texture", "meshes": [0], "opacity": "drawing", "glowMesh": 0, "glowStrength": {"shape": "wave", "from": -0.2, "to": 1, "seconds": 6.283185}, "light": [0.1, 0.3, 1]},
        {"kind": "texture", "meshes": [1], "texture": "Effect/Chrome01.jpg", "opacity": "drawing", "glowMesh": 1, "glowStrength": 1, "scrollV": {"shape": "scroll", "perSecond": 0.3}, "light": [0.6, 0.8, 1]}
      ],
      "itemValuesAfter": {"glowMesh": 1, "glowStrength": 1}
    }
  ]
}
```

A look draws its layers in their order; each layer draws some of the model's
meshes in one way. A field left out takes the item's value, the one the
drawing hands the look.

| Field | Values |
|---|---|
| `kind` | `texture`: the mesh's own texture, or the layer's; `reflection`: a reflection that moves over the mesh (chrome); `flatColor`: the mesh in the light alone, without a texture; `glowOnly`: the mesh's texture added as glow alone, as the monsters' glow passes draw (a mesh whose texture has an alpha channel, or the glow mesh, is not drawn) |
| `motion` | How a reflection moves: `slowDrift` (left out), `fastSweep`, `followsLight`, `swirl`, `strongSwirl`, `stripes`, `verySlowDrift`, `oilSheen`, `stillShine` |
| `where` | Where a reflection goes: `over` the texture (left out), or `underHoles`: on a mesh whose texture has holes, drawn before the texture, solid and on both faces, so it fills the holes (the Magic Gladiator sets); over a texture without holes, a glowing mesh and a see-through item it goes over with its blend. A look with such a layer draws mesh by mesh, every layer of a mesh before the next mesh, and the layer leaves the light as it found it |
| `blend` | `normal` (left out), `glow` (added to what is below), `darken` (darkens what is below, the Pumpkin of Luck's reflection), `asDrawing` (the drawing's own: a doppelganger draws see-through) |
| `meshes` | Left out: every mesh, with the model's texture scripts, without the item's hidden mesh; `"allEvenHidden"`: every mesh, the hidden one too; `[0, 2]`: those meshes; `{"allBut": [2]}`: every mesh but those; `"none"`: no mesh, a layer that draws nothing, the default of a layer the values of some items turn on |
| `texture` | A texture file under `Data` (`Effect/Chrome01.jpg`) instead of the mesh's own: a `.jpg` or a `.tga`, which the game reads from its `.OZJ` or `.OZT` file |
| `light` | The light the layer is drawn in: `[red, green, blue]`, or `{"tint": [red, green, blue]}`, the item's light times those; each a number or a shape. `{"brightness": 0.8}` is the item's light scaled so its brightest channel is 0.8 (a grey for a black light). `{"timesOpacity": [red, green, blue]}` is the color times the drawing's opacity, as the monsters' glow passes dim as they fade. `{"fromRed": [red, green, blue]}` is the color times the red of the item's light, as Raymond's sword and the Blood Assassins were lit from the red channel alone. It stays for the layers after it, and `{"tint": [1, 1, 1]}` is the item's light again. Left out: the light the layer before left |
| `lightMap` | `true`: a reflection that lights the mesh as a light map, as the Drakan's second chrome. Left out: false |
| `onTop` | `true`: the layer is drawn without the depth test, over the model's other meshes and over walls, as the PK Field's Zombie Fighter and Gladiator glows. Left out: false |
| `opacity` | A number, a shape, or `"drawing"`: the drawing's opacity |
| `glowMesh` | The mesh drawn glowing: a mesh number, `"none"` or `"all"` |
| `glowStrength`, `scrollU`, `scrollV` | A number or a shape |
| `scrollingMesh` | The mesh whose texture scrolls while the layer draws, without the light of the scene; otherwise the model's own stays |
| `onlyWhen` | When the layer draws; every condition it sets must hold, otherwise the layer is skipped. `"place"`: `"worn"` (worn or held, with the character's skin), `"inventoryAndGround"` (the skin hidden), `"inventory"` (the inventory's drawing, in white light) or `"ground"`; `"level": [from, to]`: the level the item glows like, both included; `"hiddenMesh"`: the item's hidden mesh in this drawing, a mesh number or `"none"`; `"buff": "infinityArrow"`: the character has the buff; `"withoutBuff": "infinityArrow"`: the character doesn't; `"tintingDebuff"` is any debuff that tints a monster's body (poison, freeze, Blow of Destruction). `"animation": "die"`: the drawn monster plays that animation (stop1, stop2, walk, attack1, attack2, shock, die, appear, attack3, attack4, run, attack5); `"notAnimation": "die"`: it doesn't, as a glow left out while it dies. `"opacityAbove": 0.8`: the drawing is more opaque than that; `"opacityAtMost": 0.8`: it has faded to that or less, as the Blade Hunter, drawn glowing once it fades while it dies. `"cycleHalf": {"seconds": 6.28, "half": "first"}`: the clock is in that half of a cycle of so many seconds, the first while the cycle's sine is at or above zero and the second while it is below, as the Lava Giants' pulse. Left out: the layer always draws |

`notFor` lists the drawings a look is not for, which then draw the item
plainly, as an item without a look: `"doppelganger"`, and
`"outsideMonsterHands"` (every drawing but in a monster's hands; the layers
that draw as the drawing asks then draw without that mark).

`"drawsAlone": true` draws the look right after the item's effect, in
the object's own light, and nothing of the drawing code after it: no level
light from +3, no level glow from +7, no excellent glow, no buff tint. The
Dark Lord's scrolls, `spirit`, `fruits`, `firecracker`, `gmGift` and
`meshesPerLevel` draw alone, as their effects in code did.

```json
{"name": "ammunition", "layers": [
  {"kind": "texture", "blend": "asDrawing", "meshes": "allEvenHidden", "onlyWhen": {"buff": "infinityArrow"}, "opacity": "drawing", "light": [1, 0.8, 0.2]},
  {"kind": "texture", "blend": "asDrawing", "meshes": "allEvenHidden", "onlyWhen": {"withoutBuff": "infinityArrow"}, "opacity": "drawing"}]}
```

A field of a layer or of `itemValuesAfter` can be one **each item sets**:
`{"eachItem": "color", "default": [1, 1, 1]}`. An item that uses the look
sets the value in its model entry,
`"renderStyleValues": {"color": [0.9, 0.1, 0.2]}`, and draws the look with
it. An item that sets none draws with
the default, and without a default with the field left out; an item's
`null` leaves the field out too (the item's own value, the mesh's own
texture, the light before). So one look serves items that differ in a mesh,
a texture or a color: the six socket seeds share `socketSeed`, each with its
color.

A value that changes over time names a **shape**. A layer's value can be the
item's value times the shape (`"timesItem": true`), as the Phoenix Soul items
pulse their own opacity and glow strength, and `"atMost": 1.3` cuts its
value off at a top, as the code's `min(sin(...) * 0.8f + 1.3f, 1.3f)`. Its numbers give the
code's values exactly, so a look moved from code keeps them:
`{"shape": "wave", "from": -0.2, "to": 1, "seconds": 6.283185}` is the
code's `sin(WorldTime * 0.001f) * 0.6f + 0.4f`. A layer's opacity, glow
strength or scroll can also be the item's value times a fixed number,
`{"itemTimes": 1.5}`, as the Cursed Castle Water glows at 1.5 and 0.25 of
the item's.

| Shape | Fields | Value |
|---|---|---|
| `wave` | `from`, `to`, `seconds` | A sine between `from` and `to`, starting halfway and going up; `seconds` a cycle |
| `bounce` | `from`, `to`, `seconds` | From `from` up to `to` and back (the absolute sine); `seconds` a bounce |
| `scroll` | `perSecond` | `perSecond` more every second, without end |
| `ramp` | `from`, `to`, `seconds` | From `from` towards `to` in `seconds`, then from `from` again |
| `frames` | `count`, `step`, `secondsEach` | `count` steps of `step` from 0, `secondsEach` each, then again from 0 (a texture's frames) |
| `random` | `from`, `to`, `step` | A value from `from` to `to` in steps of `step`, a new one each frame |
| `zigzag` | `from`, `to`, `seconds` | From `from` straight to `to` in `seconds`, then straight back in as long; with `to` equal to `from` it stays there |
| `turn` | `from`, `to` | From the item's turning angle: `from` at no turn, `to` at a quarter turn, `from` at half a turn and over the other half (the gamble items) |

`itemValuesAfter` holds what the look leaves for what is drawn after it in
the same drawing, the +7 glow and the excellent glow: `opacity`,
`glowStrength`, `scrollU` and `scrollV` (numbers or shapes), `glowMesh`,
`hiddenMesh` and `scrollingMesh` (a mesh number or `"none"`), and `light`, the
model's light after the look, written like a layer's (`[0.7, 0.7, 0.7]`, or
`{"tint": [1, 1, 1]}` for the light the drawing handed the look). Without a
`light` the model keeps the light of the last layer. The scrolling mesh stays
on the model for its later drawings too.

The checks run at start, in **Data Checks** (area Render styles, on the
looks as the Style Editor has them before Save Items) and in the Style
Editor under the picked look. **Fatal**, the game stops at start with
a message: a file that can't be read, a wrong format version or kind, a name
that isn't letters and digits or is in the file twice, an unknown kind,
motion, blend, shape, drawing a look is not for, place or buff, a shape's
missing or wrong number (`seconds` 0 or less, `count` outside 1 to 1000, a
`random` whose `to` is below `from`), a mesh number above 49, a level
outside 0 to 15 or one whose `from` is above its `to`, `where` on a texture
layer, a name of a value each item sets that isn't letters and digits, an
item's value that can't be its field's (about that item), and an item
effect's part (`valuesBefore`).
**Error**, the game skips that layer: a texture that is no `.jpg` or `.tga`,
or whose file is missing. **Warning**: unknown fields, a look without
layers, a look no item uses, a mesh number an item's model doesn't have
(about that item), an `onlyWhen` without a condition, a value an item sets
that its look doesn't have (about that item), `timesItem` on a number that
can't be the item's (a light, an item value, an object light, a drawing
opacity; left out), and a folder naming a look the file doesn't have.

The effects that are data are in `Data/Effects/Effects.json`,
built like the render style file with the kind `"effect"`. An item
effect has none of a render style's parts (layers, `notFor`,
`itemValuesAfter`; they are fatal there, and its parts in a render style);
it does what comes before the drawing:

```json
{"name": "hiddenMeshByLevel", "valuesBefore": [
  {"onlyWhen": {"level": [0, 0]}, "hiddenMesh": 1},
  {"onlyWhen": {"level": [1, 1]}, "hiddenMesh": 0}]},
{"name": "potion", "valuesBefore": [{"onlyWhen": {"level": [1, 15]}, "glowsLikeLevel": 7}]}
```

`valuesBefore` is a list of item values the effect sets before the
drawing, each with an `onlyWhen` like a layer's (its level is the level the
item glows like). The entries apply in their order, so one can read the
level an entry before it set. An entry sets the item values of
`itemValuesAfter` but the light (which the drawing sets after the item
effect), and two more: `drawingOpacity`, the opacity the drawing hands the
look (a layer's `"drawing"`; the Devil's Eye draws at 2), and
`glowsLikeLevel`, the level the item glows like from then on (0 to 15).
`objectLight`, `[red, green, blue]` of numbers or shapes, is the light the
update puts on the item's object, which the ground item's next draw adds to
its light (the Devil's Eye's pulse). A field of an entry can be one each
item sets, which the model entry sets in `effectValues`.
`animationSpeed` plays the item object's animation in the update at that
speed, as the Cursed Castle Water's ground item moves; without it the update
plays none.

`onBones` lists the **things** an effect creates on the item's bones in
every update, from the item's pose in that update: sprites, particles,
lightning and effects of the effect catalogue, each by its name there (the
**Effect Browser** lists them) with a `subType` number.

```json
{"name": "wingOfStorm", "onBones": [
  {"sprite": "cloud64", "subType": 1, "bones": [9, 20, 19], "scale": 0.5, "rotation": {"shape": "scroll", "perSecond": 10}},
  {"together": {"bones": [11, 21, 29], "chance": {"oneIn": 2, "per": "once"}},
   "things": [{"effect": "fenrirThunder", "subType": 1, "color": [0.6, 0.6, 0.9], "chance": {"oneIn": 20, "draw": "plain"}}]}]},
{"name": "wingsOfDarkness", "onBones": [
  {"together": {"between": [[30, 22], [29, 21]], "chance": {"oneIn": 1}},
   "things": [{"joint": "jointThunder", "subType": 14, "scale": 20},
              {"joint": "jointSpirit", "subType": 4, "reversed": true, "scale": 25}]}]}
```

An entry is one thing, named by its kind (`"sprite"`, `"particle"`,
`"joint"` for lightning, `"effect"`), with its places and values; or a group,
`"together"` with the places and the chance its `"things"` share, so they
come together (the Wings of Darkness' two lightnings strike at once).

| Field | Values |
|---|---|
| `bones` | The bone numbers of the item's model the thing is created at, each once a frame; 0 to 199 |
| `between` | Lightning only: pairs of bones, `[from, to]`, 0 to 199, the lightning goes from the first to the second |
| `at` | `"origin"`: once at the item object's own place (Rena's spark) |
| `subType` | The SubType the type is created with, 0 to 1000 (left out: 0) |
| `scale` | A number or a shape (left out: 1) |
| `color` | `[red, green, blue]`, each a number or a shape: a sprite's color, the light of a particle, lightning or effect |
| `rotation` | A sprite's rotation in degrees, a number or a shape |
| `reversed` | Lightning from the second bone of each pair to the first |
| `chance` | `{"oneIn": N}`, N from 1 to 10000: once in N frames at the game's reference frame rate, the same at any frame rate; `"draw": "plain"`: a plain random draw each update, as the monster sounds draw theirs; `"per": "once"`: one roll for the entry instead of one for each bone or pair. A thing inside a group can roll its own chance after the group's (the Wing of Storm's thunder), once each time the group's holds, so it has no `"per"` |

An entry names exactly one of `bones`, `between` and `at`. The checks:
**fatal** a thing of an unknown kind, lightning at bones or a thing that
isn't lightning between bones, places named twice or not at all, a bone,
SubType or `oneIn` out of its range, a chance without `oneIn`, `"per"` on
the chance of a thing inside a group or of an entry at the item's place; **error** a type the effect catalogue
doesn't have (it is not created, and the game logs it when it loads its
data); **warning** a bone an item's model doesn't have (about that item:
nothing is created at it, nor lightning of a pair with it). The things are created as the game moves them, so they look as in
the game; the Devil's Key's and Invitation's sparks sit on their bones as
the item is scaled, as every other thing on bones.

### Shared models

Items that show the same model file (the skill parchments, the socket
seeds, the jewels and their bundles, …) name a shared model with `model`
instead of a file of their own. The shared models are in
`SharedModels.json`, sorted by name:

```json
{
  "formatVersion": 1,
  "models": [
    { "name": "skillParchment", "file": "Data/Item/rollofpaper.bmd", "textureFolders": ["Item"] }
  ]
}
```

```json
{ "number": 19, "model": "skillParchment", "inventory": { "offset": [0.03, 0.03] } }
```

A shared model has a `name` of letters and digits and the `file`,
`textureFolders`, `noneBlendMeshes` and `meshNames` of a model entry. Its file is
opened once, by the first of its items, and its textures are loaded once;
the other items use that data. Everything else (`inventory`, `ground`,
`glow`, `renderStyle`, `effect`, `cloth`) stays each item's own.
Changing a shared model changes all its items; the model tool lists them
first (see [Item Model](#item-model)).

### Part models

A few models are drawn with items but are no items: the nine decorations
every worn armor piece gets at +15 (`grade15Head`, `grade15BodyLeft`, …),
the wing on the held Phoenix Soul Star (`phoenixSoulStarWing`) and the
inventory model of the Phoenix Soul Armor (`phoenixSoulArmorInventory`).
Their entries are in `PartModels.json`, sorted by name, written like a
shared model with a `renderStyle` of their own:

```json
{
  "formatVersion": 1,
  "partModels": [
    { "name": "phoenixSoulStarWing", "file": "Data/Item/sword36wing.bmd", "textureFolders": ["Item"],
      "renderStyle": "phoenixSoulStar" }
  ]
}
```

The game opens each part model from its entry and draws it with the render
style the entry names, or plainly without one. The shipped ones use
`grade15Decoration` (the nine decorations), `phoenixSoulStar` (the wing
draws like the star it is attached to) and `phoenixSoulArmorInventory`. When and where a part model
is drawn (which armor piece gets which decoration at which bone, the wing's
place on the glove, which armor uses an inventory model) stays in the game
code, which knows them by their names; a new entry of another name is not
drawn.

**Data Checks** (area Items, file `PartModels.json`) warns about an entry
whose name is no part model slot (a typo like `grade15Hed`; it is not
drawn), a `renderStyle` no look has (the model is drawn plainly), a model
file that is not in the client folder, and a slot without an entry (the game
draws nothing there).

---

## Changing names and translations

How to change item names, translate items and add a language is described
in [translation-system.md → Item names](translation-system.md#item-names).

## Editing items (MuEditor)

The item tools (editor builds, F12, **Windows → Items**) edit the items of
the running game. They share one selected item: selecting it in one tool
shows it in the others.

- **Item Browser**: the items with a search (a name in any language,
  `group,number` or the item type) and filters: group, tag, a rule flag
  that is off, items without a model, numbers that have a model but no
  item, items without a name in a language. *All items* lists everything
  that is at a number: the entries without a name (Sphere 4 and 5) are
  among the items, as *Entry without a name*, and so is a model entry
  without an item entry (only in files the checks report), as *No item at
  this number*; a filter of the items (tag, rule flag, missing model or
  name) leaves them out. An
  item whose name another item has too shows in grey what tells them
  apart, in the list and above
  each tool: the tags it has that not all its namesakes have (the lucky
  sets: `luckyItem`), or `#1`, `#2` by number where no tag does (the Seals of
  Wealth, the tiers of the seed spheres); the one namesake without such a tag
  (the plain item of a lucky set) shows nothing. Names are compared in the
  UI language. It has **Save Items**,
  **Import from bmd**, **Export as bmd**, **Export as S6E3** and
  **Export as CSV**, and:
  - **Add item**: a group, a free number (one with neither an entry in the
    item files nor a model entry), the English name, and either the
    selected item's values or a size and slot of its own (no slot to start
    with, for an item that cannot be worn; an item that can be worn starts
    usable by every class).
    Its model is linked in **Item Model**.
  - **Duplicate item**: a copy with its model. A model file of its own
    becomes a shared model that both items use, so it is opened once.
  - **Move item**: to a free number, with its model (the model data and the
    model the game has opened), so the item keeps its looks.
  - **Remove item**: the item and its model entry.

  Both list what uses the item by its number and stays there: the game data,
  the code and the texts that name it (`{item:14,13}`), which then name
  whatever takes the number.

  An entry without a name moves and is removed as an item is; there is
  nothing to duplicate.

  Below a number that is not free, the add, duplicate and move dialogs say
  what takes it: the item on it, an entry without a name (Sphere 4 and 5:
  their models, but no item yet) or a model entry without an item entry,
  with what the code calls the number, how the Item Browser lists it and
  what uses the number.

  Moving and removing first list what goes with the item (its tags, its
  model entry and the shared model it names) and what uses it by its
  number and stays there: the source lines that name it (read from the
  sources the editor was built from; without them that part is not known)
  and an ancient set, add option, buff or pet of the game data, and the
  monsters that wear it, with their places ("Monster 163 Chaos Castle Elf
  wears it: weapons[0], weapons[1] (random look 1)"; see
  [monster-data.md](monster-data.md)).

  Monsters name an item by its number in their equipment, so the move
  asks: **Move and update them** makes them name the new number too, in
  the same undo step as the move; **Move only** leaves them at the old
  number, where they wear nothing, and Data Checks lists them as errors
  until another item is picked for them. Removing an item says the same of
  its wearers. Save Items writes the references a move changed into
  `Data/Monsters/Monsters.json` as it was last saved, with the item files
  (all or none); the monster tools' other unsaved changes stay theirs.
- **Item Basics**: the English name, size, slot and wing tier (*None* for
  none), two-handed, weapon kind (*By the group* takes the kind the item's
  group gives, which then follows its group, slot and classes), skill, drop
  level, potion priority, the stats, the prices,
  the stat profile (*By the rules* takes what the
  [profile rules](#item-stats-by-level) give; beside the list, the rule that
  gives the item its profile, or that it is picked for the item; **Item
  Formulas** opens the profile there), the resistances, the Dark Lord pets'
  [pet stats](#pet-stats) and the item's [option links](#item-options): each
  definition it links with its type and
  English name (a click opens it in Item Options, **x** takes the link out),
  a list to link another (without the links that would do nothing: a
  second definition of a type it links, the ancient types, excellent
  options on wings and horns), and, when the list is not the one the
  [option rules](#option-rules) give, what they give and **Use the rules**.
  A list that differs from the rules stays so until it is changed. Below the stats, what the game
  makes of them at each + level (damage, magic power, defense, magic
  defense, block rate), also as excellent or ancient, while a value is still
  being typed, and under that the formula of each with the item's numbers
  and where each part comes from: `[default]`, the profile's name, or `[item:
  excellentBonus]` for a field of the item. Size and slot stay as they are
  while your character wears the item or a window shows it (the inventory,
  the vault, a trade, a shop): an item grid frees the cells by the size an
  item has when it is taken out. Such an item is not moved or removed
  either, an undo step that would change it is refused, and Import from bmd
  keeps its size and slot. An entry without a name is edited here too; its
  English name makes it an item.
- **Item Requirements**: the stat profile, as in Item Basics, then the level
  and stat requirements. A stat requirement whose profile gives it a formula
  shows its value at +0 (what a normal item needs without an option level,
  as the game's `/<item name>` window shows it) and its weight, the base
  value the [item stat file](#item-stats-by-level)'s formula takes and the
  item file stores, with the weights that give the same +0 value beside it
  ("Weights 39 to 44 give 27"): the formula rounds down, so several weights
  can give one +0 value and differ at higher levels and for excellent items.
  Typing a +0 value takes the weight that gives it; when several do, or none
  does, a list shows them with what each gives at +15 and for excellent
  items (or the nearest values some weight gives), and *Pick a weight* opens
  it for the value the item has, to fine tune the weight. The weight can be
  typed too. The level, and a requirement whose formula keeps the base value
  (`"base"`), take the value itself. Beside each, its formula with the item's
  numbers and where each part comes from, as in Item Basics. Each also by
  item level (16 values that replace the formula; they start at what the
  base value gives a normal item at each level, and turning them off finds
  the base value back; excellent and ancient items get no higher stat
  requirement from them, while excellent options still raise a level given
  by level and the option level still adds the strength its stat profile
  gives per level the additional option counts at; a stat requirement whose formula takes the level
  requirement, follows a level given by level). Below them, what the game asks at each + level
  (the `/<item name>` window shows the normal item), also as excellent,
  ancient or with an option level, while a value is still being typed. Then
  the class steps (0: the
  class cannot use the item) and whether excellent options raise the level
  requirement.
- **Item Rules**: the rule flags as a table of items; select several rows
  (Ctrl or Shift click) to allow or forbid a flag for all of them.
- **Item Categories**: a tag and its items; add the selected item or remove
  items from it. New tags need code.
- **Item Model**: see [Item Model](#item-model).
- **Glow Colors**: the glow color list, the Glow root of the
  [Colors](#colors) window.
- **Ground Label Styles**: the looks of the item names on the ground, the
  Ground labels root of the [Colors](#colors) window.
- **Item Tooltip**: how the item is shown, see [Item Tooltip](#item-tooltip).
- **Item Formulas**: the item stat file, see [Item Formulas](#item-formulas).
- **Item Sync**: Export and Import of the items and item formulas with an
  OpenMU server, see [Item Sync](#item-sync).
- **Item Translations**: the names in all languages, see
  [translation-system.md → In the item editor](translation-system.md#in-the-item-editor).

In the browser, Item Rules, Item Categories and Item Translations, the
arrow keys move the selection (see
[dev-editor.md](dev-editor.md)). In the lists of the items that use a model
or a look they only move the cursor: selecting one there shows that item's
form instead, with its own list.

How changes work:

- **Every change goes into the item database right away**, and the game
  uses it at once. Items in the inventory keep the values computed when
  they were made until they are made again (e.g. after logging in again).
- A text or number field is stored when you leave it after a change, a
  checkbox or list right away. Each is one step of **Undo** and **Redo**
  (in the editor's bar, see [dev-editor.md](dev-editor.md); also Ctrl+Z
  and Ctrl+Y while an item tool has the focus and no field is
  being typed in): the last 256 steps, for the whole session and across
  saves. A step is not undone when the item changed in a way the history
  did not record. Import from bmd clears the history. The browser's title
  has a `*` while there are changes that are not saved.
- The weapon kind, the stat profile and the option list follow the item's
  data while they are what it gives: the weapon kind its group, slot and
  classes, the stat profile the profile rules of the item stat file, the
  option list the [option rules](#option-rules); a value you pick stays.
- **Save Items** runs the checks and writes `Data/Items` next to the game,
  with the model files of the groups whose models changed,
  `SharedModels.json` when a shared model changed,
  `Data/Effects/GlowColors.json` when a glow color changed,
  `Data/Effects/RenderStyles.json` when a look of the
  [Style Editor](#style-editor) changed and
  `Stats/ItemStats.json` when the item formulas changed; the other model
  files are not touched. It lists each UI language that misses item names, with
  how many. With fatal problems nothing is written, and they are listed in
  the editor console and in **Data Checks** (see
  [dev-editor.md → Data Checks](dev-editor.md#data-checks)): a click on a
  problem of an item selects it and opens the tool of its field; one of the
  item stat file (a profile or a table nothing uses) opens Item Formulas at
  it. Warnings (a model file that is
  missing, a file several items name themselves instead of through a
  shared model, a render style or effect that does not exist, a
  [part model](#part-models) problem) do not stop it. If a file cannot be written (read-only folder, full disk), no
  file is replaced, the popup says so and the console names the file. A
  file open in another program can still fail when it is replaced, after
  others were. Only files whose content changed are rewritten.

The game runs from the build folder, which has a copy of `src/bin/Data`.
To keep your changes, copy the changed files from
`<build folder>/Data/Items` to `src/bin/Data/Items` (and
`<build folder>/Data/Effects/GlowColors.json` to `src/bin/Data/Effects`) and
commit them. A new
`.bmd` file or texture has to be copied to `src/bin/Data` too (textures as
`.OZJ` or `.OZT`).

### Item Model

The model tool edits the selected item's model entry, also the one of a
number that has a model but no item:

- A preview of the model as the game has it opened, at an item level,
  excellent or ancient, standing as the inventory turns it or lying as on
  the ground (over a ground plane as high below it as the game drops it) (drag to turn, drag with the middle mouse button to move,
  wheel to zoom, double click to put it back; **Turn**, off at first, turns it). A click on a part of the
  item finds its mesh in the mesh list and keeps it shown. The preview
  stays at the top of the window while the fields below it scroll.
- The model file, picked from the `.bmd` files below `Data/Item` and
  `Data/Player`. An item without a model gets an entry, with the file's
  folder as its texture folder; a model whose only texture folder is its
  old file's folder takes the new file's. A shared model that opens the same file is
  offered instead; other items that name the file themselves are counted
  (a shared model would open it once).
- The shared model: pick one; for the one the item uses, its items and its
  name, file, texture folders and none-blend meshes. A change is applied
  only after a warning that lists every item it reaches. **Make a copy for
  this item** gives the item a file entry of its own instead (a variant).
  A shared model that items use cannot be removed; the ones no item uses
  are listed with a button that removes them.
- For a file of its own, the texture folders and none-blend meshes.
- **Meshes**: a row for each mesh of the opened model, with its number, its
  **Name** (typed in, stored in `meshNames` when the field is left, in the
  shared model for an item that names one; the Style Editor lists the parts
  by it), its texture's name, its marks (*hidden*: a texture name starting with `hid`
  or the `_H` script, never drawn; *glows*: `_R`; *scrolls*: `_S`; *no
  chrome*: `_N` or a none-blend mesh, which the chrome-type passes and the
  level glow skip; *holes*: its texture has pixels the alpha test drops,
  alpha 0.25 or less) and the fields that name it (none-blend meshes, glow
  and shine meshes, excellent mesh). The mouse on a row shows the texture's
  file and size and the mesh's vertices and triangles. Pointing at a row,
  or at a number in one of those mesh fields, draws that mesh in the preview
  as it is and the others see-through; a click on a row keeps it so until
  it is clicked again. At a level the preview draws with another model (the
  Box of Luck's levels, for example), the list says so and the preview
  shows none of its meshes. Which parts the render style draws, and with which
  effects, shows in the [Style Editor](#style-editor), and so does what the item
  effect sets before the drawing.
- The inventory display as sliders, each with a number field to type the
  value (a drag is one undo step) beside the item in an inventory grid of
  its size, drawn as
  the game's inventory draws it at the preview's item level (it turns while
  the mouse is on it); the ground display, cloth, specular and the glow
  (levels, colors with their swatches, meshes, **Glow again in white on mesh**,
  **Shine below +3** from the [shine list](#item-models), excellent). The **+** beside
  each glow color adds a new color to the list, starting as a copy of the
  field's color, and picks it, as one undo step. While a slider is
  dragged, the grid and the game's inventory show the value at once; it is
  stored when the slider is let go.
- For an item drawn by code with other models at some levels, the list of
  those models by level (the Box of Luck, the Wizard's Ring, ...); the
  preview and the inventory grid show them at the chosen level, also for
  an item without a model entry.
- **Style and effect**: the render style and the effect, picked from
  their lists with how many models use each and "(code)" for one still in
  code, and the items that use the picked one (a click selects one). **Open
  in Style Editor** shows the render style or the effect in the
  [Style Editor](#style-editor). When the look lets each item set values
  (`renderStyleValues`, `effectValues`), **Values for this item** lists
  them, a field each, written as the model file writes them (`[0.9, 0.1, 0.2]`,
  `2`; `null` leaves the look's field out); an empty field is the look's
  default, and **Reset** takes the item's value away. Text that is no value
  is not taken.
- **Part models**, a section at the top: the [part models](#part-models) by
  name. A picked one takes the item's place until an item is picked again:
  its preview, its model file and texture folders, its meshes, and its render
  style with **Open in Style Editor**. A part model has no inventory, ground,
  glow or effect. Its changes are undo steps, a changed file or folder
  is opened again at once, and Save Items writes `PartModels.json`.

A changed file, texture folder, mesh list or material is opened again
before the next frame, so the game draws it at once. Models that the game
changes in code after loading (the cloth of some pants, the second models
of the Rage Fighter gloves, the inventory models of the Rage Fighter
armors) may need a restart to show a new file.

### Colors

The named colors as a tree, a root per use: **Glow**, **Ground labels** and
the server list's colors ([server-list.md](server-list.md)); the tooltip color
groups get a root of their own. **Windows > Colors** opens the window on what
was picked last, and **Items > Glow Colors** and **Items > Ground Label
Styles** on their root. It docks with the item tools. The changes of the item
roots are steps of the item undo history, Save Items writes them.

Under a root you sort its colors into **folders**, also folders in folders,
at most eight levels deep: **New folder** adds one under the picked root or
folder (a name of 1 to 32 characters no other folder there has), **Rename** and
**Remove** change the picked folder (its folders and colors move up into the
folder above it), and **Move up** and **Move down** order folders and colors.
Drag a color or a folder onto a folder or onto its root to move it there; a
color stays in its root. **New color** adds one to the picked folder. Each file
keeps its folders next to its colors as `"colorFolders"`, a list of folders
each with a `name`, its `folders` and its `colors`; the game reads and
checks them (a problem shows in its data report too) but doesn't use them.

#### Glow Colors

The Glow root lists the glow colors, each with how many models use it (also
as the default they leave out). **New glow color** adds one: a name of
letters and digits no other color has, and its red, green and blue. A
picked color's value is changed with the color field and **Apply to the
glow color**; when items use it, the change lists them first, as for a
shared model. A color no item uses is removed (**Remove**, or **Remove
them** for all of them); the defaults (`orange`, `white`, `azure`) stay,
since items without colors of their own glow with them. Every change is a
step of the undo history; renaming a color is left out.

#### Ground labels

The Ground labels root lists the [label styles](#ground-labels), each with how
many items name it in their own rules. A picked style's text color,
background (with its alpha, over a checkerboard) and bold are changed in its fields, under which the selected
item's name is shown in that look, and **Apply to the style** takes them;
when items name the style, the change lists them first. The labels on the
ground take it at once. **New label style** adds one: a name of letters and
digits no other style has, starting with the look of the picked style. A
style no item names is removed (**Remove**, or **Remove them** for all of
them); the styles of the standard rules stay. Renaming a style is left out.
The editor has no bold font, so it draws a bold label twice, a pixel apart.

### Style Editor

**Windows > Style Editor** shows the looks of items as a tree, built like the
[Colors](#colors) window and docked with the item tools, one of them: the roots **Render
styles** and **Effects**, each look with how many models use it, and
"(code)" for a look that is still drawing code, which you see with its items
but can't change. Folders sort the looks of each file as in the Colors
window (**New folder**, **Rename**, **Remove**, **Move up**, **Move down**,
drag and drop); the files keep them as `"lookFolders"`. A look in code stays
under its root, and the looks there are sorted by name.

**New look** adds a look to the picked folder: a render style that draws the
item plainly (one texture layer), or an effect that sets nothing yet.
**Copy** copies the picked look under a new name, and **Rename** and
**Remove** change a look no item uses. A name has letters and digits only,
and no other look of its root has it, in the file or in code; a render style
and an effect may share one.

The picked look shows:

- **Apply** and **Revert**: the fields change a copy of the look, which stays
  with the look while another one is picked (the tree marks a look with
  changes not applied with `*`); Revert takes it back, Apply asks what the
  change is for:
  - **For all its items**: the look itself changes, so every item that uses
    it does; the items are listed, and Ctrl+Z undoes it.
  - **Only** the item picked in the item tools: the change becomes a copy of
    the look under a name you give (`archangelStaffGold`), in the same
    folder, and only that item's model names it (`renderStyle`); the other
    items keep the look.
  - **A new item** from the picked item: as **Duplicate item**, a copy of it
    with its model at a free number and with a name, wearing the copy of the
    look. The game shows it once the server knows the new item
    ([Item Sync](#item-sync)).

  The look and the item change as one undo step. Apply is off while the look
  has a fatal problem.
- A **preview** of the item picked in the item tools, in three views side by
  side: **Original item**, the item as the game draws it with its own look
  (**As in the game**) or with no look at all (**Without a look**, picked in
  the dropdown above it); **Chosen look**, the picked look as the game draws
  it now, for reference; and **As edited**, the look as the fields have it,
  before Apply. The last two draw the picked item with the picked look,
  whatever look the item names, and all three keep the item's effect.
  They share the Item Model window's controls and one camera (a drag in any
  turns all),
  with **Stop time** and a time slider, an eye per effect or layer that
  leaves it out of the edited view, and **Draw as a doppelganger**. A look
  still in code shows one view. The preview stays where it is while what is
  below it scrolls.
- The **problems** of the look as the fields have it, with the file's checks.
- **Parts and their effects**: a row for the look's **base** (the item's own
  texture), one for **every part** and one for each part of the picked item
  (its mesh, by the name the [mesh list](#item-model) gives it, else its
  number and texture), each with the effects on it. Pointing at a part draws
  it in the previews as it is and the others see-through; a click on a part,
  in the list or in a preview, picks it. **Add effect** puts an effect of the
  gallery on the picked part: **Glow**, **Pulse** (a glow whose strength
  waves), **Shine** (a reflection moving over it), **Overlay texture**,
  **Flowing texture**, **Color** and **Frames and flicker**. A flowing
  texture and frames go on one part, not on every part, and make it glow: the
  game moves a texture only on a layer's glowing mesh (or on its scrolling
  mesh), as the looks moved from code do. A click on an
  effect shows its settings only (a pulse's range and seconds with its curve,
  a shine's motion, an overlay's texture); **All fields** shows every field of
  its layer, and **Remove the effect** removes it. An effect is one layer of
  the look and aims at mesh numbers, so it fits every item that uses the
  look; a layer that does several things (an overlay that glows and flows)
  shows as its main effect, with the others among its settings.
- Above the parts, the render style's own options: **Not for doppelgangers**,
  **Only in a monster's hands** and **Draws alone** (see
  [Render styles and effects](#render-styles-and-effects)).
- **Show the layers** shows the look as its layers instead, for what the
  effects don't cover: the layers in drawing order, one line each written
  from its fields, and **Item values after drawing** as the last line;
  **Add**, **Copy**, **Move up**, **Move down** and **Remove** change the
  list. Below it are the fields of the picked line: kind, motion, blend,
  meshes, texture, light, opacity, glow mesh and strength, scroll and the
  scrolling mesh, then **Only when** (the place, the levels, the item's
  hidden mesh, a buff the character has or doesn't have) and **Each item
  sets**: a checkbox for each field an item may set itself, with the name of
  its value (the field's value stays the default). A value is the item's, the
  drawing's (opacity), a number or a shape; a shape of a layer's value can be
  **Times the item value**. A shape's curve is drawn below its fields: ten seconds of the
  preview's clock, its values from 0 to 1 or as far as the shape goes, with
  the numbers at its edges and a mark at the preview's time (or the time
  slider's while Stop time is on), so a change of From, To or Seconds shows
  in it.
- The **fields**, of an effect and of a layer: a number is a drag field
  (dragged sideways it changes, a double click types an exact number), and
  pointing at a field or its name shows what it does; the choices of a
  dropdown say what each does. The meshes are the picked item's parts by
  name, a checkbox each (one stays ticked), with meshes the look names beyond
  the model listed after them; a single mesh (the glow mesh, the scrolling
  mesh) is picked from the same parts. Without a picked item they are mesh
  numbers. A light's color has a swatch that opens a color picker;
  **Each channel apart** gives red, green and blue a field each, so one can
  change over time.
- The items that use the look; a click selects one.

A picked **effect** shows, instead of parts and layers, its lines: its
entries **Before drawing** in their order, each with its Only when, the item
values it sets (no light), the drawing's opacity, the level the item glows
like and Each item sets; the **Object light**; the **Animation speed**; and
its entries **On bones**. **Add** beside Before drawing and beside On bones
adds an entry to that list, and **Copy**, **Move up**, **Move down** and
**Remove** change the picked one. An entry on bones has:

- where its things go: **At bones**, **Between bones** (lightning, from the
  first bone of a pair to the second) or **At the item's place**, with its
  bones as number fields (**+ Bone**, **+ Pair**, `x` takes one out);
- its **Chance**: **Once in** so many frames, drawn **At the game's frame
  rate** or **Plain**, and **Once for all** bones or pairs;
- **Together**, a group whose things share the entry's places and chance,
  each thing with **Its own chance**;
- each thing's **Kind**, its **Type** from the effect catalogue (a list with
  a filter), **SubType**, **Scale**, **Color**, a sprite's **Rotation** and
  lightning's **From the second bone to the first**.

The views of the preview show the things on bones **live**: each view runs
its own effect (the item's, the chosen look, the edited one) in the game's
own effect lists, so they move and fade as in the game, and the views can be
compared. They are created at your character's place, which the world
doesn't draw them at, and each view draws only its own. **Stop time** stops
them too: lightning and particles hold still, sprites and lights follow the
time slider. A view creates nothing while the game's effect lists are
nearly full, so the game's own effects come first. The Item Model window's
preview shows them too.

**Show bones**, beside Stop time, draws the item's skeleton over each view:
each bone a dot joined by a line to the bone it hangs on, with its number and
name when the mouse points at it. The picked entry's bones are orange with
their numbers, its pairs joined from start to end, and a bone the mouse
points at in the entry's fields is ringed. **Pick in the preview**, above the
entry's fields, makes a click on a bone's dot add the bone or take it out;
between bones, click the start of the lightning, then its end, which adds the
pair or, when the entry has it, takes it out. Armor has no bones of its own
there: it is drawn on the character's skeleton, and the game creates nothing
on bones for it.

Its preview runs the edited effect on the picked item; Apply, Revert and the
problems work as for a render style.

Each change of the looks or their folders is a step of the item undo history
and reaches the game at once. **Save Items** writes
`Data/Effects/RenderStyles.json` and `Effects.json` with the items, each
when it changed. A file read with a fatal
problem is never written; the editor then shows the looks the game has.

### Item Tooltip

How the selected item is shown, for now its name in the tooltip and on the
ground, and its [tooltip layout](#presets). The preview takes a level, skill,
luck, the additional option's level (0 to 15, the option byte's four bits;
off while the item links no `option` definition) and, for a definition whose
options are numbered by it (wings), its type (0 to the highest number of
its options), one checkbox per excellent option of the item's excellent
definition, or per wing option of its wing definition (named "Wing option
bit N"; without either: the bits the item's name lines name as the whole
byte, as the Horn of Fenrir's `excellentFlags=1`, `=2` and `=4` kinds, each
named by its line),
and a set (one of the
item's sets) with its ancient bonus level (0 to 2), and shows such an item's
name in two rows:

- **In the tooltip**: the name row its tooltip writes, bold, in the colors the
  game's tooltip has in the active UI theme (its line's color and highlight
  bar as RmlUi computes them from the theme's style sheets, on the tooltip's
  box), with what gives it: one of its
  [name lines](#name-lines) ("Name line 2"), or the standard name and color.
- **On the ground**: the [ground label](#ground-labels) the game draws for such
  a drop, with the rule that gives it: one of the item's own, or the standard
  rules.

The two differ: the tooltip says "Excellent" and leaves out the options, the
label leaves out "Excellent" and adds " +Skill", " +Option" and " +Luck".

Under them, in **Ground label**, are the item's own label rules, the first
whose levels hold giving the style: a style, **All levels** or the levels from
and to, and buttons to move a rule up or down and to remove it. **Add rule**
adds a rule for the previewed level with the style the label has there (the
item's own rule's, else the one the standard rules give), before the item's
rule that holds at that level (a rule after it would not be used there). Every
change is a step of the undo history, and Save Items writes it to the item
file.

**Tooltip layout** picks the layout the item's tooltip uses from the layouts
of `Tooltips/Tooltip.json`: `default` or a preset such as `noClassLines`
(`tooltipLayout`). A layout the item's own changes don't fit (a line they
hide or add after that it doesn't have) is greyed out, with the reason when
the pointer is on it: the item could not be saved with it. The item's own
changes (`tooltipLayoutChanges`) are shown under it: the line ids it hides,
and each line it adds under the line it follows, numbered from 1 as Item
Checks counts them from 0 (`add[0].lines[1]` is the second line under the
first), in the UI's language with its levels; they are changed in the item
file. Item Checks opens Item Tooltip for a problem of either.

### Item Formulas

The [item stat file](#item-stats-by-level): its drop level bonus, the
default, the profiles, the level bonus tables and the profile rules, each in
the list with how
many items use it (a table: how many stats and item descriptions name it;
unused ones are grey).
The picked entry is changed on a copy and **Apply to the formulas** takes
it: the file is checked first (written and read back, as Save Items does),
and when the change reaches items (other values, or another profile when a
profile is renamed) they are listed before it is applied, as for a shared
model. Every change is one step of the undo history, and Save Items writes
`Stats/ItemStats.json`. While the picked entry has changes that are not
applied, **New stat profile**, **New level bonus table**, **Copy**,
**Rename** and **Remove them** wait until they are applied or reverted.

- **Drop level bonus**: what excellent and ancient items add to their drop
  level for their requirements and the ancient part of their stats.
- **Default**: every term of every stat and the requirement formulas.
- **A profile**: each term it writes, and the ones it inherits from the
  default (grey, with **Override** to write the term in the profile; **Reset
  to default** takes a written term out again). **New stat profile**,
  **Copy** and **Rename** take a name of letters and digits no other profile
  has (not `default`); a rename renames the profile in the profile rules and
  in every item that names it. **Remove** works while no item and no rule
  uses the profile, **Remove them** for all such profiles.
- **A table**: the bonus at each item level 0 to 15, what it adds for every
  level (also above +15), its English caption and the items whose
  descriptions name it. New, copied, renamed (in every stat and every item
  description that names it, in every language) and removed tables work like
  profiles; a table is removed while no stat and no item description names
  it.
- **Profile rules**: the rules in order, each with its profile, its
  conditions and how many items it gives their profile (the selected item's
  rule is marked). **New rule** adds a copy of the picked rule below it (or a
  rule for the default at the end), **Move up** and **Move down** change the
  order, **Remove the rule** takes it out; the picked rule's conditions are
  lists to tick values in (none ticked: any). Applying lists the items that
  follow the rules and take another profile with the change; a profile picked
  for an item stays. A rule changed by hand in the file takes no item along:
  the items keep the profile they name, and those it no longer gives count as
  picked.

The server keeps its own formulas until they are synced (see
[Item Sync](#item-sync)), so what it checks and computes can differ from
what changed formulas give. Items your character already has keep their
values until they are made again.

### Item Options

The [option definitions](#item-options) of `Options/*.json` with their
options, the [option rules](#option-rules) and the option texts, in three
tabs. The files are changed on a copy (a definition, rule or text with
changes not applied is marked with `*`) and **Apply to the options** takes
all of it: the files are checked first (each written and read back, as Save
Items does; a fatal problem refuses the change, the others are listed under
the buttons), and when the change reaches items they are listed before it is
applied: the items that link a definition whose options or texts changed,
and the items that follow the rules and take another list with the change.
Every change is one step of the undo history, and Save Items writes the
definition files, `Options/OptionRules.json` and `Tooltips/OptionTexts.json`.
While the copy has changes that are not applied, **New**, **Copy**,
**Rename**, **Remove** and **Fill levels of … marked** wait until they are
applied or reverted. An undo or redo of the option files while the copy has
such changes stops **Apply to the options** (it would write the undone change
back) until **Revert**.

- **Definitions**: the definitions with a search, a type filter, how many
  items link each (unused ones are grey) and the highest level its value
  lists give a value of their own (`-` for constants). The picked definition
  shows its type, file, OpenMU's labels (read-only), its display name in
  every language, its server values (only the server reads them), and its
  options: number (not for `luck` and `ancientBonus`), attribute (the ones
  the client computes for the type, or another, which is warned about), how
  it adds its value, the value (a constant, or one value per level with
  **+**, **-** and **Fill levels** from a start level, a value there and a
  step to a last level; **By the item's level** takes the list by the
  item's + level 0 to 15), its terms (`level` / 20 and the like) and the names
  of its texts with their English text. **New** adds a definition of a type
  with one option to fill in, **Copy** a copy without OpenMU's labels; both
  are applied with the other changes. **Rename** renames the definition in
  the rules and every item that links it; the four ancient bonus definitions
  keep their names, since the items' `attackType` picks them by name (and
  counts as a use). **Remove** works while no item and no rule uses it.
- **Highest level per list**: the checkbox before a definition marks it, and
  **Fill levels of … marked** makes each of their value lists by the option
  level end at one level (a list by the item's level stays): a shorter list goes on by its own step (the difference of its last
  two values), a longer one is cut. So all damage and defense lists go from
  +16 to +28 at once (`[4, 8, 12, 16]` to `[4, … 28]`), while the jewelry
  lists (`[1, 2, 3]`) are marked or not on their own. A level above a list's
  end shows its last value in the game, so the levels a server sends decide
  nothing else.
- **Rules**: the rules in order, each with its definitions, its conditions
  and how many items take their list from it (the selected item's rule is
  marked). **New rule**, **Move up**, **Move down** and **Remove the rule**
  as in Item Formulas; the picked rule's definitions (**x** takes one out,
  the list adds one) and its conditions, with the item numbers (`0, 1,
  41-49`) and the tags an item must not have, which only the option rules
  have.
- **Texts**: the texts in the names grid (names by language, missing
  translations counted); **New text** adds one, its English text `{value}`
  until it is written.

The server keeps its own option definitions until they are synced, so what
it adds to an item can differ from what changed definitions show.

### Item Sync

Item Sync exchanges the items and the item formulas with an OpenMU server
through a file, the *item exchange file*. The server stays authoritative:
the client never writes to it. (OpenMU's import page is a later step of
phase 7; see the
[design](superpowers/specs/2026-09-25-data-driven-items-design.md).)

- **Import…** opens a file and lists how it differs from the client's
  items and formulas: what the import would add to the client, change in
  it or remove from it. **Apply the checked changes** first says what it
  changes ("3 items added, 5 changed, 1 removed; 2 formula entries
  change"; what is not checked or not listed stays as it is), then takes
  the checked rows into the client as one step of the undo history; Save
  Items writes the files, as for any edit.
- **Export…** writes the client's items and formulas into the file it
  picks, without a diff: OpenMU's import page shows what the file changes
  on the server, and Import shows what one changes in the client. A new
  file is written right away ("Exported 911 items and all formulas to
  …"). A file that is there is replaced after a confirmation that says what
  changes in it ("3 items added, 5 changed, 1 removed; 2 formula entries
  change"), or that it cannot be read as an exchange file; a file that has
  the client's data already is left as it is. The written file says
  `"source": "MuMain"`.
- **Update from server** downloads the server's file from its admin panel
  and goes on as Import (the summary says "Update from …"). Enter the admin
  panel's address next to the button (e.g. `https://admin.example.org`; it
  is kept in `MuEditor/MuEditor.ini`, `[OpenMU] AdminPanelUrl`). The address
  must be https; plain http only works for this computer (`localhost`,
  `127.0.0.1`, `[::1]`). The editor asks for
  `<address>/api/items/exchange` with the API key in the **API key** field:
  create a key on the admin panel's API keys page (the Viewer role is
  enough). **Remember** keeps it for that address in the system's key store
  (the Windows Credential Manager, the macOS Keychain, or the Linux keyring
  when MuEditor was built with libsecret), so the field has it again at the
  next start; unchecking it removes it there. Without a remembered key, the
  environment variable `MU_OPENMU_API_KEY` fills the field. The key is never
  written to a file or a log. The download runs in
  the background and can be cancelled; the window says why one failed (no
  address, no key, the server cannot be reached, 401 unknown key, 403 the
  key lacks the Viewer role or the admin panel has no user yet, 404 an
  OpenMU without the file, 429 too many requests). After Apply, the window
  compares the downloaded file again without downloading it again.
- **Compare two files** (folded under the path field) compares two exchange
  files, e.g. a client export with a server export, without the client's
  data: pick file A and file B (**Swap** swaps them), then **Compare the
  files**. The lists say what changes from file A to file B (Added,
  Changed, Removed under "From A to B", the values under "File A" and
  "File B"; an item only file A has lists file A's values), in every
  language, also one only one file has. An item a file has twice is a
  locked row that names that file. Nothing can be applied or marked (the
  marks are about the client and the server). An import or a comparison of two files
  replaces the other in the window.
- An import lists only what differs. The lists say how much of what was
  compared differs ("Items that differ (3 of 911)"), and when nothing does,
  how many are the same ("Items: all 911 are the same in the client and the
  file"). When the file has exactly the client's data, the window says so
  in green ("The file matches the client: nothing differs."), e.g. for a
  file you just exported; change an item or the file, or pick another
  file, to see differences again. "The same" means that there is nothing to
  take: a name in a language the file lacks, or one the client's UI does
  not show, is not compared (no language is removed).
- After applying, the window compares again: what was applied no longer
  differs and leaves the list. Apply changes the editor's items only: until
  they are saved, the window says so (and its title has a `*`) next to its
  own **Save Items**. A green line above says what was applied;
  what was not checked stays listed and unchecked. An import is refused
  when an item it would add, resize, give another slot or remove is worn or
  in an item window by then (compare again).
- The path of an import can also be typed into **Exchange file**;
  **Compare again** compares with it. **Apply the checked changes** is off
  while nothing is checked, while the path field holds another file than
  the one compared, and while the client's items or formulas changed since
  the comparison (the window says which; compare again).

**The file** has the layout of the item files: items sorted by group and
number, fields with their default value left out, LF line endings.

```json
{
  "formatVersion": 1,
  "source": "OpenMU",
  "server": "…",
  "gameVersion": "season6",
  "formulas": {
    "dropLevelBonus": {"excellent": 25, "ancient": 30},
    "tables": […],
    "default": {…},
    "profiles": […]
  },
  "items": [
    {"group": 0, "number": 0, "name": {"en": "Kris", …}, "width": 1, "height": 2, …, "statProfile": "weapon"}
  ]
}
```

- `source` is `MuMain` or `OpenMU`; `server`, only in a file from OpenMU,
  names the server's installation.
- Only `season6` data is exchanged; a file of another `gameVersion` is
  refused, as is a `formatVersion` the client does not know.
- `fields` (format version 2) lists the item fields the file carries, by
  their keys (`"fields": ["width", "height"]`). OpenMU's export adds its
  fields one at a time, so it names the ones it has. Only these fields are
  compared and taken; the client keeps its values of the others, and a file
  that does not list `name` has items without one. A file without `fields`
  carries every field; the client's own export writes it so, as version 1.
  An editor that only reads version 1 refuses a file with the list, instead
  of reading the fields it lacks as their defaults.
- `formulas` is the [item stat file](#item-stats-by-level) without its
  `formatVersion` and its profile rules, which stay with the client.
- `items` has the fields both sides have, with the keys and meanings of the
  item files: the group and number, the names, size, slot, skill, drop
  level, durability and magic durability, damage, attack and walk speed,
  magic power, defense, block rate, resistances, the requirements (also by
  level), the class requirements, the prices, the [rule flags](#rules)
  without the rental ones, the tags `ammunition`, `secondClassQuestItem`
  and `thirdClassQuestItem`, and `statProfile` (always written: the profile
  the item uses, `default` for the default), `excellentBonus` and
  `excellentRaisesLevel`.
- What only the client has is not in it: the model and display data, the
  description, the other tags, the wing tier, weapon kind, two-handed flag,
  potion priority, attack type, magic defense and the rental flags. A file
  with such a field is read with a warning and the field is left out; an
  import keeps the client's.

**The diff of an import**:

- The **Items** list says for each item what the import does to it in the
  client (Added, Changed). The items only the client has are listed apart,
  folded: "Only in the client (219), not on the server" (or "not in the
  file"). The file leaves them as they are, and the summary says so; each
  one is removed only when it is checked (Removed), by its own box or
  Check all. The box of an
  added or removed item
  checks the whole item, the box of a changed one all its fields. A click
  on a row, or the arrow keys, show its fields (and select the item in the
  item tools): each field (`width`, `requirements.strength`, `name.de`,
  `tags.ammunition`, …) with its value now and the file's (*From the
  server* after Update from server), and a box of its own.
- The **Formulas** list has the drop level bonus, each table, each term of
  the default and of each profile (`default.damage.table`,
  `profiles.scroll.requirements.energy`, …) and a profile only one side
  has. A file without formulas compares none and leaves the client's as
  they are.
- Checked at first: what the file changes, and what is marked wrong in the
  client. Unchecked: removals (also of
  a formula entry only the client has), what is marked wrong in the server (grey) and
  fields with a note: the size and slot of an
  item your character wears or an item window shows (they stay; such an
  item is not removed either, nor added when the client has no data for it
  yet), and a drop level above 255, which OpenMU keeps in a byte.
- **Check all** and **Check none** take every row, also the items only
  the client has; the confirmation of the import says how many items it
  removes, and Undo brings them back with their models. **A field in all items** checks or
  unchecks one field in every changed item.
- **Copy as Markdown** on a list's header copies the list (also a folded
  one) as a Markdown table in English: each item's group, number and name,
  for the items that differ also the change and the number of fields, and
  the side marked wrong (*Client* or *Server*: the whole item's mark, or the
  one all its fields have; empty otherwise; not for a comparison of two
  files, which has no marks). Paste
  it into an issue, e.g. one asking OpenMU for the items it lacks or to fix
  the items marked wrong in the server.
- **Names**: only the client's UI languages are taken from the file; a
  language the file lacks stays as it is, and no language is removed.
- **Stat profile**: a file's profile that the item's profile rules give
  leaves the item following its rules; another one becomes a pick (see
  Item Basics).
- An item only a file with a `fields` list has is a locked row: the file
  lacks some of its fields, so it is not added.
- **The client's entries without a name** count where the file has an item
  at their number: the row changes the entry with the fields the file
  carries (Changed), and it stays an entry without a name until the file
  gives it a name. Where the file has no item either, neither side has
  one: there is no row. The export leaves them out.
- **Added items** get the client-only fields at their defaults; the
  two-handed flag follows the rule of the shipped items (groups 0 to 5, a
  hand slot, two cells wide or more) and the weapon kind follows the group,
  as for Add item. The row says when the item has no model entry yet (link
  one in Item Model; the browser's "without a model" filter lists it) and
  when its profile rules give another profile than the file (a wing tier
  or a tag such as `cape` may be missing).
- **Removed items** go with their model entry, as Remove item does; the row
  lists what goes with the item and what uses it at its number.
- An item a file has more than once (OpenMU does not keep the group and
  number unique) is a locked row: the import leaves it as it is.
- Before the import is applied, the data as it would be gets the checks of
  a save. With fatal problems nothing changes; they are listed and the rows
  of their items are unchecked.

**Wrong in client** and **Wrong in server** say which side of a
difference is wrong. Every list of an import has the two buttons: the item lists for an
item as a whole (on a changed item: every field without a mark of its own,
also one that differs only later), the fields of a changed item for one
field, and the Formulas list for an entry. Marking a changed item as a
whole takes out its fields' own marks (a new or removed item's mark stays,
and the other way round); a field's own mark counts for that field
instead of the item's, which stays for the others. A field shows its
item's mark faint; it is changed on the item's row. While some fields have
their own mark of the other side, the item's row shows its mark faint too;
a click on a side there marks every field with it. At most one of
them is selected; clicking the selected one again clears it, and the row
starts as without a mark. *Wrong in client* only marks the difference: it
leaves its box as it is, so whether Apply takes the server's value stays
your choice; *Wrong in server* unchecks it and shows it
grey, so the client keeps its value (checking it by hand applies it after
all, and it is no longer grey; clearing the mark or switching to *Wrong in
client* gives the box its default back, as a new comparison starts it). A locked field or item, and a drop level OpenMU cannot
keep, start unchecked either way (the drop level's box still takes it). The marks count in every comparison, also after a
new download. Apply takes out the marks of what it applied, either side's
(on a changed item marked as a whole, once all its fields were applied):
the client has the server's value then. An applied removal takes every
mark of the item, so a number used again later starts without one. They are kept in `Data/Items/Sync/KnownDifferences.json`
next to the game, read when the Item Sync window opens and written on
every click (not while it has an entry that cannot be read: fix or remove
the file, then close the window and open it again); copy it to
`src/bin/Data/Items/Sync` with the item files to share it. `""` stands for
a new or removed item as a whole, `"*"` for a changed one (every field
without a mark of its own). They are kept apart: a mark of an item only
one side has says nothing about its values once both sides have it.

```json
{
  "formatVersion": 2,
  "items": [
    {"group": 13, "number": 4, "wrongInServer": [""]},
    {"group": 13, "number": 39, "wrongInClient": ["repairable"], "wrongInServer": ["*"]},
    {"group": 13, "number": 50, "wrongInClient": ["height"], "wrongInServer": ["width"]}
  ],
  "formulas": {
    "wrongInClient": [],
    "wrongInServer": [
      "default.requirements.leadership"
    ]
  }
}
```

A file of format version 1, from before the two buttons, lists the
differences that were ticked **Known** (`"fields"`, and `"formulas"` as a
list); they read as wrong in the server, as the client kept its value.
The next click writes version 2.

### Import from bmd / Export as bmd

The repository does not ship `Item_<lang>.bmd` files; the JSON files are the
only item data. The import is there to bring in your own old item files.

- **Import from bmd** replaces all items with
  `Data/Local/<Eng|Por|Spn>/Item_<lang>.bmd` next to the game; copy your
  files there first. English provides the values and is required,
  Portuguese and Spanish add their names. A name equal to the English one
  stays only where the item has a name of its own in that language now (it
  is the same there); otherwise it is taken for a missing translation,
  which a bmd file has as the English name, and stays missing. Items the
  English file does not have keep
  the English name they have now, and every item keeps its tags, wing tier,
  weapon kind, stat fields (`statProfile`, `excellentBonus`,
  `excellentRaisesLevel`, `requirementsByLevel`) and rule flags (the bmd
  format has none). A weapon kind that its group gives follows the imported
  slot (in group 0 also the class requirements), so a new weapon gets one
  too; a stat profile that the profile rules give follows the same way, and
  so does an option list the option rules give. The values
  come from the files: the original ones have no defense for the Cape of
  Lord (the client set its 15 in code until phase 3c), so it then has none.
  The imported items are at their bmd numbers, so the models of items you
  moved since the start go back to their old numbers too. The entries
  without a name stay where the import brings no item (the bmd format has
  none); a moved one goes back to its old number with its model. A model
  entry stays even where the bmd files have no item (an item added or
  named since the start): its number gets an entry without a name, so
  every number with a model still has an entry.
  Save afterwards to keep the result. The console lists what the import had to fix (see below) and any
  problem the imported data still has; Save refuses it until those are
  fixed.
- **Export as bmd** writes `Item_<lang>.bmd` for English, Portuguese and
  Spanish with the names of each language; a backup of each old file is kept.
  A missing Portuguese or Spanish name is written as the English one.
  Files that already have the data stay as they are. Values that the bmd
  format does not have (tags, wing tier, weapon kind, stat fields, rule
  flags) are left out. The format holds damage and magic power in one byte:
  while an item has more than 255, nothing is written, and the console names
  every such item with its field and value ("Item (0,51) DamageMin is 300; a
  .bmd item file holds up to 255"). **Export as S6E3** refuses them the same
  way.

### How the bmd import repairs the legacy files

The original item files have 30 bytes for a name. Longer names ran on into
the next fields (two-handed flag, level, slot, …), so those fields hold
parts of the name instead of values. The game used these broken values;
for example, *Open Access Ticket to Chaos Castle* was two-handed, had
level 25964 and went into the weapon slot.

The import:

1. reads each name up to its end, so the full name is kept
   (*Open Access Ticket to Chaos Castle* instead of
   *Open Access Ticket to Chaos Ca*);
2. takes every field a name ran into from the next language whose name did
   not reach that field (English, then Portuguese, then Spanish);
3. uses the field's default when no language has an undamaged value.

Names that are not valid UTF-8 are read as Windows-1252, the encoding of
the Portuguese and Spanish files; the original client showed their
accented letters as `�`. The byte pair `A1 AF` (a right quote on Korean
systems) becomes an apostrophe (*Gaion's Order*).
