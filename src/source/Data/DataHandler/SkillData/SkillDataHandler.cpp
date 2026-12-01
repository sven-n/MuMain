#include "stdafx.h"
#include "SkillDataHandler.h"

#include "SkillDataLoader.h"
#include "SkillDataSaver.h"
#include "SkillDataExportS6E3.h"
#include "Data/GameData/SkillData/SkillStructs.h"
#include "Core/Globals/_struct.h"
#include "Core/Globals/_define.h"
#include "Engine/Object/ZzzInfomation.h"

#ifdef _EDITOR
#include "SkillDataExportAsCSV.h"
#endif

CSkillDataHandler::CSkillDataHandler()
{
}

CSkillDataHandler& CSkillDataHandler::GetInstance()
{
    static CSkillDataHandler instance;
    return instance;
}

bool CSkillDataHandler::Load(wchar_t* fileName)
{
    return SkillDataLoader::Load(fileName);
}

#ifdef _EDITOR
bool CSkillDataHandler::Save(wchar_t* fileName, std::string* outChangeLog)
{
    return SkillDataSaver::Save(fileName, outChangeLog);
}

bool CSkillDataHandler::ExportAsS6E3(wchar_t* fileName)
{
    return SkillDataExportS6E3::SaveLegacy(fileName);
}

bool CSkillDataHandler::ExportToCsv(wchar_t* fileName)
{
    return SkillDataExportAsCSV::ExportToCsv(fileName);
}
#endif
