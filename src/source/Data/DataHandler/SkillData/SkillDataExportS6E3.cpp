#include "stdafx.h"

#ifdef _EDITOR

#include "SkillDataExportS6E3.h"
#include "Data/DataHandler/DataFileIO.h"
#include "Data/GameData/SkillData/SkillDatabase.h"
#include "Data/GameData/SkillData/SkillStructs.h"
#include "Core/Globals/_struct.h"
#include "Core/Globals/_define.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Core/Content/ContentStore.h"
#include <memory>

// External references

bool SkillDataExportS6E3::SaveLegacy(wchar_t* fileName)
{
    const Content::RefreshAfterWrite refreshAfterWrite;
    const int Size = sizeof(SKILL_ATTRIBUTE_FILE_LEGACY);

    FILE* fp = _wfopen(fileName, L"wb");
    if (fp == NULL)
    {
        return false;
    }

    auto Buffer = std::make_unique<BYTE[]>(Size * MAX_SKILLS);
    const std::span<SKILL_ATTRIBUTE> skills = g_SkillDatabase.GetRows();
    BYTE* pSeek = Buffer.get();

    // Convert SKILL_ATTRIBUTE to SKILL_ATTRIBUTE_FILE_LEGACY format
    for (int i = 0; i < MAX_SKILLS; i++)
    {
        SKILL_ATTRIBUTE_FILE_LEGACY dest;
        memset(&dest, 0, Size);

        if (i < static_cast<int>(skills.size()))
        {
            CopySkillAttributeToDestination(dest, skills[i]);
        }

        memcpy(pSeek, &dest, Size);
        pSeek += Size;
    }

    // Configure I/O
    DataFileIO::IOConfig config;
    config.itemSize = Size;
    config.itemCount = MAX_SKILLS;
    config.checksumKey = 0x5A18;
    config.encryptRecord = [](BYTE* data, int size) { BuxConvert(data, size); };

    // Encrypt buffer
    DataFileIO::EncryptBuffer(Buffer.get(), config);

    // Write buffer and checksum
    bool success = DataFileIO::WriteBuffer(fp, Buffer.get(), config);

    fclose(fp);

    return success;
}

#endif // _EDITOR
