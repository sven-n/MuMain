#!/usr/bin/env python3
"""Convert the master skill tree's bmd files to JSON.

Reads Data/Local/MasterSkillTreeData.bmd (the tree's nodes) and the
Data/Local/<Lang>/MasterSkillTooltip_<lang>.bmd files (their tooltip texts)
and writes Data/Skills/MasterSkillTree.json and
Data/Skills/MasterSkillTooltips.json, the files the client reads.

The conversion is 1:1, with these exceptions:
- "%0.2" without its conversion letter, as some texts have it, becomes "%0.2f",
  the value the text describes; the client printed garbage there before.
- A percent sign before a space ("20% every") becomes "%%", a percent sign; the
  client read it as a conversion and printed garbage there before.
- A text describing a second value the client never passes describes only the
  first one (REWORDED).
- A text that fills its field has no terminator: the client showed it
  joined with the next field's text, and so does the JSON.
- An empty translation and one equal to the English text are left out (the English one is
  shown then anyway), and so is one the client could not format safely (fits),
  which the client would leave out when loading. The client showed the English
  texts only.
- Bit 128 of a tooltip's class mask names no class and is dropped.

Usage: python tools/convert_master_skill_tree.py --data <a Data folder with the bmd files>
"""

import argparse
import json
import re
import struct
import sys
from pathlib import Path

XOR_KEY = bytes([0xFC, 0xCF, 0xAB])
RECORD_COUNT = 512
NODE_FORMAT = "<HHBBBBiiif"
NODE_SIZE = 24
TOOLTIP_FIELDS = "64s256s32s64s64s64s64s"
TOOLTIP_SIZE = 616
TOOLTIP_HEADER = "<iH"
TOOLTIP_TEXT_OFFSET = 6
FORMAT_VERSION = 1

# The tree's class bits, by the class names the item and skill data use.
CLASS_BITS = [
    (1, "darkKnight"),
    (2, "darkWizard"),
    (4, "fairyElf"),
    (8, "summoner"),
    (16, "magicGladiator"),
    (32, "darkLord"),
    (64, "rageFighter"),
]
UNUSED_CLASS_BIT = 128

# The texts in the order of the bmd record. The client formats the level line into a tooltip row of 100
# characters, the others into a buffer of 512 (cutting what doesn't fit), passing the rank, level and max level to the
# level line, the skill's value to the effect and the points to the points line. TEXT_FORMATS keeps the texts inside
# them, as Data::Skills::IsSafeTooltipText checks it: the most characters, the most conversions and their letter.
TEXT_KEYS = [
    "levelLine",
    "effect",
    "pointsLine",
    "brandRequirement",
    "rankRequirement",
    "firstSkillRequirement",
    "secondSkillRequirement",
]
TEXT_FORMATS = [(63, 3, "d"), (255, 1, "f"), (255, 1, "d")] + [(255, 0, "d")] * 4
# A conversion as the texts write it, after "%%", a percent sign: %d, or %f with an optional 0 flag and one digit
# precision, as in %0.2f.
CONVERSIONS = {"d": re.compile(r"%%|%d"), "f": re.compile(r"%%|%0?(?:\.[0-9])?f")}
LANGUAGES = [("en", "Eng/MasterSkillTooltip_eng.bmd"), ("es", "Spn/MasterSkillTooltip_spn.bmd"),
             ("pt", "Por/MasterSkillTooltip_por.bmd")]



def decrypt(data):
    return bytes(value ^ XOR_KEY[i % len(XOR_KEY)] for i, value in enumerate(data))


def class_names(mask, record):
    names = [name for bit, name in CLASS_BITS if mask & bit]
    rest = mask & ~sum(bit for bit, _ in CLASS_BITS) & ~UNUSED_CLASS_BIT
    if rest:
        sys.exit(f"{record}: unknown class bits {rest:#x}")
    return names


def shortest_float(value):
    """The shortest text that reads back as the same float, as the client writes it (Data::Json::WriteFloat)."""
    if value == int(value) and abs(value) < (1 << 24):
        return int(value)
    for digits in range(1, 10):
        text = "%.*g" % (digits, value)
        if struct.unpack("<f", struct.pack("<f", float(text)))[0] == value:
            return float(text)
    return value


def read_nodes(path):
    data = path.read_bytes()
    nodes = []
    for i in range(RECORD_COUNT):
        (index, mask, column, points, max_level, arrow, first, second, skill,
         value) = struct.unpack(NODE_FORMAT, decrypt(data[i * NODE_SIZE:(i + 1) * NODE_SIZE]))
        if index == 0:
            break
        node = {"classes": class_names(mask, f"node {i}"), "index": index}
        if column:
            node["column"] = column
        node["skill"] = skill
        if points:
            node["requiredPoints"] = points
        if max_level:
            node["maxLevel"] = max_level
        if arrow:
            node["arrow"] = arrow
        if first or second:
            node["requiredSkills"] = [first, second] if second else [first]
        if value:
            node["defaultValue"] = shortest_float(value)
        nodes.append(node)
    return nodes


def decode_text(raw):
    text = raw.split(b"\0", 1)[0]
    try:
        return text.decode("utf-8")
    except UnicodeDecodeError:
        return text.decode("cp1252")


def read_tooltip_texts(path):
    data = path.read_bytes()
    records = []
    for i in range(RECORD_COUNT):
        record = decrypt(data[i * TOOLTIP_SIZE:(i + 1) * TOOLTIP_SIZE])
        skill, mask = struct.unpack(TOOLTIP_HEADER, record[:TOOLTIP_TEXT_OFFSET])
        if skill == 0:
            break
        # A text that fills its field has no terminator; the client read on into the next field and showed both.
        starts = [TOOLTIP_TEXT_OFFSET]
        for field in TOOLTIP_FIELDS.split("s")[:-1]:
            starts.append(starts[-1] + int(field))
        texts = [record[start:] for start in starts[:-1]]
        records.append((skill, mask, [repaired(decode_text(text), f"{path.name} {skill}") for text in texts]))
    return records


def fits(text, text_format):
    """Whether the client can format the text safely: short enough, and only the conversions of the values the
    client passes to it (Data::Skills::IsSafeTooltipText). That a node without a value gets an effect without a
    conversion is left to the client's load check (Data::Skills::CheckValuelessEffects)."""
    length, most_conversions, conversion = text_format
    if len(text.encode("utf-16-le")) // 2 > length:
        return False
    pattern = CONVERSIONS[conversion]
    if "%" in pattern.sub("", text):
        return False
    return sum(token != "%%" for token in pattern.findall(text)) <= most_conversions


MISSING_CONVERSION = re.compile(r"%0\.2(?![0-9A-Za-z])")
STRAY_PERCENT = re.compile(r"%%|%(?= )")
REWORDED = {
    "Innovation skill's defense reduction increases by %0.2f and duration increases by %0.2f.":
        "Innovation skill's defense reduction increases by %0.2f.",
}


def repaired(text, record):
    fixed = MISSING_CONVERSION.sub("%0.2f", text)
    fixed = STRAY_PERCENT.sub("%%", fixed)
    fixed = REWORDED.get(fixed, fixed)
    if fixed != text:
        print(f"{record}: {text!r} -> {fixed!r}", file=sys.stderr)
    return fixed


def read_tooltips(local):
    by_language = {language: read_tooltip_texts(local / file) for language, file in LANGUAGES}
    english = by_language["en"]
    tooltips = []
    for position, (skill, mask, texts) in enumerate(english):
        tooltip = {"skill": skill, "classes": class_names(mask, f"tooltip {skill}")}
        for key_index, key in enumerate(TEXT_KEYS):
            text_format = TEXT_FORMATS[key_index]
            text = {"en": texts[key_index]}
            if not fits(texts[key_index], text_format):
                sys.exit(f"en {key} of {skill} does not fit its values: {texts[key_index]!r}")
            for language, records in by_language.items():
                if language == "en":
                    continue
                if position >= len(records):
                    sys.exit(f"{language}: has no tooltip {position} (skill {skill})")
                other_skill, _, other_texts = records[position]
                if other_skill != skill:
                    sys.exit(f"{language}: tooltip {position} is skill {other_skill}, not {skill}")
                translation = other_texts[key_index]
                if not translation or translation == texts[key_index]:
                    continue
                if not fits(translation, text_format):
                    print(f"skipped {language} {key} of {skill}: {translation!r}", file=sys.stderr)
                    continue
                text[language] = translation
            if any(text.values()):
                tooltip[key] = text
        tooltips.append(tooltip)
    return tooltips


def write_json(path, key, entries):
    root = {"formatVersion": FORMAT_VERSION, key: entries}
    path.write_text(json.dumps(root, indent=2, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--data", type=Path, required=True, help="the Data folder; the JSON files go to its Skills")
    args = parser.parse_args()
    local = args.data / "Local"
    write_json(args.data / "Skills/MasterSkillTree.json", "nodes", read_nodes(local / "MasterSkillTreeData.bmd"))
    write_json(args.data / "Skills/MasterSkillTooltips.json", "tooltips", read_tooltips(local))


if __name__ == "__main__":
    main()
