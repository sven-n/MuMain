#pragma once

#include "Core/Platform/WinCompat.h"

// Forward declarations for constants
#ifndef MAX_CLASS
#define MAX_CLASS 7
#endif

#ifndef MAX_DUTY_CLASS
#define MAX_DUTY_CLASS 3
#endif

#ifndef MAX_SKILL_NAME
#define MAX_SKILL_NAME 50
#endif

// Include X-macro field definitions
#include "SkillFieldDefs.h"

// The atlas of an icon the skill data names (Skills.json "icon").
enum class SkillIconAtlas : BYTE
{
    None,
    Skill1,
    Skill2,
    Skill3,
    Command,
    Master,
};

// Runtime structure with wide-character name
// Used in-memory during gameplay/editor
typedef struct
{
    wchar_t Name[MAX_SKILL_NAME];
    SKILL_ATTRIBUTE_FIELDS
    // None: the HUD's rule picks the icon.
    SkillIconAtlas IconAtlas;
    BYTE IconColumn;
    BYTE IconRow;
} SKILL_ATTRIBUTE;
