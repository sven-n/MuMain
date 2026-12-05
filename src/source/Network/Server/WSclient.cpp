#include "stdafx.h"
#include "Core/Platform/Quit.h"
#include "Core/Utilities/Random.h"
#include "GameLogic/Buffs/PartyBuffs.h"
#include "App/Control/ControlTaps.h"
#include "Audio/SoundPlaces.h"
#include "Core/Utilities/Log/MuLogger.h"
#include "UI/Chat/Chat.h"
#include "UI/Chat/ChatMessages.h"
#include "UI/Chat/IncomingFilters.h"
#include "UI/Combat/SiegeUpdates.h"
#include "UI/Events/DoppelgangerUpdates.h"
#include "UI/Events/EmpireGuardianUpdates.h"
#include "UI/Events/CryWolfUpdates.h"
#include "UI/Events/LuckyCoinUpdates.h"
#include "UI/Events/KanturuUpdates.h"
#include "UI/Events/CursedTempleUpdates.h"
#include "UI/NPCs/NpcDialogueUpdates.h"
#include "UI/Quests/QuestUpdates.h"
#include "UI/Options/OptionUpdates.h"
#include "UI/MuHelper/MuHelperUpdates.h"
#include "UI/Windows/LoginSceneUpdates.h"
#include "UI/Core/WindowAccess.h"
#include "UI/Core/NpcWindowHandlers.h"
#include "UI/Social/SocialUpdates.h"
#include <memory>
#include <cmath>
#include <vector>
#include "Guild/GuildCache.h"
#include "Guild/GuildTypes.h"
#include "Render/Models/ZzzBMD.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzCharacter.h"
#include "GameLogic/Monsters/MonsterPacks.h"
#include "Engine/Object/ZzzInterface.h"
#include "UI/Chat/Whisper.h"
#include "Core/Input/ImeInput.h"
#include "UI/HUD/Notices.h"
#include "Engine/Object/ZzzInventory.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Engine/Pathing/ZzzPath.h"
#include "Engine/AI/ZzzAI.h"
#include "Engine/Object/Movement/FlightFeel.h"
#include "Render/Textures/ZzzTexture.h"
#include "Render/Effects/StatDownDebuffLights.h"
#include "GameLogic/Buffs/BuffServerValues.h"
#include "Render/Effects/ZzzEffect.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Engine/Object/ZzzOpenData.h"
#include "Scenes/SceneCore.h"
#include "Network/Reconnect/LoginSceneReconnect.h"
#include "Network/Reconnect/ReconnectManager.h"
#include "Network/IncomingPacketQueue.h"
#include "Network/EndpointForLog.h"
#include "I18N/All.h"

#include "Audio/DSPlaySound.h"

#include "GameLogic/Events/MatchEvent.h"
#include "GameLogic/Monsters/MonsterAttackPlay.h"
#include "GameLogic/Monsters/MonsterFacing.h"
#include "Data/GameData/MonsterData/MonsterDatabase.h"
#include "Data/GameData/MonsterData/MonsterSetup.h"
#include "GameLogic/Monsters/MonsterSetupApply.h"
#include "World/GameMaps/MonsterSpawnWorld.h"
#include "Engine/AI/GOBoid.h"
#include "GameLogic/Quests/CSQuest.h"
#include "GameLogic/Items/PersonalShopTitleImp.h"
#include "GameLogic/NPCs/npcBreeder.h"
#include "GameLogic/Pets/GIPetManager.h"
#include "GameLogic/Pets/w_PetProcess.h"
#include "Network/Server/CSMapServer.h"
#include "Network/Server/IllusionTempleResult.h"
#include "Network/Server/MasterSkillList.h"
#include "Network/Server/TransformViewportEntry.h"
#include "GameLogic/NPCs/npcGateSwitch.h"
#include "GameLogic/Items/CComGem.h"
#include "GameLogic/Items/InventoryUtils.h"
#include "GameLogic/Items/PendingItemUses.h"
#include "UI/Inventory/InventoryContents.h"
#include "GameLogic/Commands/ChatCommandCatalog.h"
#include "GameLogic/Warps/ServerWarpList.h"
#include "Network/MoveCommandData.h"
#include "GameLogic/Events/Cinematic/CDirection.h"
#include "Character/CSParts.h"
#include "Engine/Physics/PhysicsManager.h"
#include "GameLogic/Events/Event.h"
#include "GameLogic/Items/MixMgr.h"
#include "World/MapInfra/MapManager.h"
#include "World/MapInfra/MapLoad.h"
#include "GameLogic/Events/SenatusInfo.h"
#include "GameLogic/Events/SiegeRegistration.h"
#include "UI/Dialogs/ConfirmRequest.h"
#include "UI/Inventory/TradeUpdates.h"
#include "UI/Inventory/StorageUpdates.h"
#include "UI/Inventory/MixUpdates.h"
#include "UI/Inventory/ShopUpdates.h"
#include "Guild/GuildUpdates.h"
#include "UI/HUD/HudUpdates.h"
#include "UI/Core/WindowCommon.h" // ShowTrainerMenuDialog/ShowSeedMasterMenuDialog/etc.
#include "GameLogic/Events/w_CursedTemple.h"
#include "GameLogic/Skills/SummonSystem.h"
#include "GameLogic/Skills/SkillManager.h"
#include "GameLogic/Skills/MasterSkillLevels.h"
#include "Data/GameData/SkillData/SkillDatabase.h"

#include "Character/CharacterManager.h"

#ifdef KJH_ADD_INGAMESHOP_UI_SYSTEM
#include "GameShop/InGameShopSystem.h"
#endif // KJH_ADD_INGAMESHOP_UI_SYSTEM

// Several unqualified mu::ui::window:: uses below (e.g. CSystem::GetInstance()) used to compile
// only because the now-deleted GameShop/MsgBoxIGSCommon.h -- #included above until this batch --
// carried its own file-scope `using namespace mu::ui::window;` that leaked into the rest of this
// translation unit. Made explicit here instead of re-relying on an accidental transitive leak.
using namespace mu::ui::window;

#include "World/MapInfra/w_MapHeaders.h"

#include "World/MapInfra/PortalMgr.h"
#include "GameLogic/Combat/DuelMgr.h"

#include "GameLogic/Social/GambleSystem.h"
#include "GameLogic/Quests/DialogStructure.h"
#include "GameLogic/Quests/QuestMng.h"
#include "Scenes/SceneCommon.h"
#ifdef PBG_ADD_SECRETBUFF
#include "FatigueTimeSystem.h"
#endif // PBG_ADD_SECRETBUFF
#include <codecvt>
#include <limits>

#include "GameLogic/Social/MonkSystem.h"

#include "Dotnet/Connection.h"

#include "MUHelper/MuHelper.h"
#include "Network/Server/ServerListManager.h"
#include "Network/Server/ServerMessageTexts.h"
#include "Network/Server/GuildRelationshipRequest.h"
#include "Network/Server/GuildRelationshipCodes.h"
#include "Network/Server/GuildRelationshipResult.h"
#include "Guild/GuildRelationshipResultText.h"
#include "Network/Server/RemoveAllianceGuildResult.h"
#include "GameLogic/Items/ItemCategories.h"
#include "Data/GameData/ItemData/ItemModelSlots.h"
#include "GameLogic/Skills/SkillHotkeyConfiguration.h"
#include "Network/RoundTripMeter.h"

#define MAX_DEBUG_MAX 10

extern BYTE m_AltarState[];
extern int g_iChatInputType;

extern BOOL g_bUseWindowMode;

#ifdef _PVP_ADD_MOVE_SCROLL
extern CMurdererMove g_MurdererMove;
#endif // _PVP_ADD_MOVE_SCROLL

extern short g_shCameraLevel;

extern BYTE DebugText[MAX_DEBUG_MAX][256];
extern int DebugTextLength[MAX_DEBUG_MAX];
extern char DebugTextCount;
extern int TotalPacketSize;
extern int g_iKeyPadEnable;

extern BOOL g_bWhileMovingZone;
extern DWORD g_dwLatestZoneMoving;

extern bool g_PetEnableDuel;

MASTER_LEVEL_VALUE Master_Level_Data;

// BYTE Version[SIZE_PROTOCOLVERSION] = {'1'+1, '0'+2, '4'+3, '0'+4, '5'+5};
// BYTE Serial[SIZE_PROTOCOLSERIAL+1] = {"TbYehR2hFUPBKgZj"};

BYTE Version[SIZE_PROTOCOLVERSION] = {'2', '0', '4', '0', '4'};
BYTE Serial[SIZE_PROTOCOLSERIAL + 1] = {"k1Pk2jcET48mxL3b"};
Connection* SocketClient = nullptr;
bool EnableSocket = false;

BOOL g_bGameServerConnected = FALSE;

MATCH_RESULT g_wtMatchResult;
PMSG_MATCH_TIMEVIEW g_wtMatchTimeLeft;
int g_iGoalEffect = 0;

CROWN_SWITCH_INFO* Switch_Info = nullptr;

int HeroKey;
int CurrentProtocolState;

int DirTable[16] = {-1, -1, 0, -1, 1, -1, 1, 0, 1, 1, 0, 1, -1, 1, -1, 0};

wchar_t Password[MAX_USERNAME_SIZE + 1];
wchar_t QuestionID[MAX_USERNAME_SIZE + 1];
wchar_t Question[31];

#define FIRST_CROWN_SWITCH_NUMBER 322

void AddDebugText(const unsigned char* Buffer, int Size)
{
    if (DebugTextCount > MAX_DEBUG_MAX - 1)
    {
        DebugTextCount = MAX_DEBUG_MAX - 1;
        for (int i = 1; i < MAX_DEBUG_MAX; i++)
        {
            memcpy(DebugText[i - 1], DebugText[i], DebugTextLength[i]);
            DebugTextLength[i - 1] = DebugTextLength[i];
        }
    }
    if (Size <= 256)
    {
        memcpy(DebugText[DebugTextCount], Buffer, Size);
        DebugTextLength[DebugTextCount] = Size;
        DebugTextCount++;
    }
}

// Forward declaration
static void HandleIncomingPacket(int32_t Handle, const BYTE* ReceiveBuffer, int32_t Size);

static constexpr int64_t kInt64Max = std::numeric_limits<int64_t>::max();
static constexpr int64_t kInt64Min = std::numeric_limits<int64_t>::min();

static uint64_t GetNormalLowerBound(const WORD level)
{
    if (level <= 1)
    {
        return 0;
    }

    const uint64_t priorLevel = static_cast<uint64_t>(level - 1);
    uint64_t priorExperience = (9ull + priorLevel) * priorLevel * priorLevel * 10ull;

    if (priorLevel > 255ull)
    {
        const uint64_t levelOverN = priorLevel - 255ull;
        priorExperience += (9ull + levelOverN) * levelOverN * levelOverN * 1000ull;
    }

    return priorExperience;
}

static int64_t GetMasterLowerBound(const short masterLevel)
{
    const auto saturatingAdd = [](const int64_t left, const int64_t right)
    {
        if (right > 0 && left > kInt64Max - right)
        {
            return kInt64Max;
        }

        if (right < 0 && left < kInt64Min - right)
        {
            return kInt64Min;
        }

        return left + right;
    };
    const auto saturatingSub = [&](const int64_t left, const int64_t right)
    {
        if (right == kInt64Min)
        {
            return kInt64Max;
        }

        return saturatingAdd(left, -right);
    };
    const auto saturatingMul = [](const int64_t left, const int64_t right)
    {
        if (left == 0 || right == 0)
        {
            return static_cast<int64_t>(0);
        }

        const auto magnitude = [](const int64_t value)
        {
            if (value >= 0)
            {
                return static_cast<uint64_t>(value);
            }

            if (value == kInt64Min)
            {
                return uint64_t{1} << 63;
            }

            return static_cast<uint64_t>(-value);
        };

        const bool isNegativeResult = (left < 0) != (right < 0);
        const uint64_t resultLimit = isNegativeResult ? (uint64_t{1} << 63) : static_cast<uint64_t>(kInt64Max);
        const uint64_t leftMagnitude = magnitude(left);
        const uint64_t rightMagnitude = magnitude(right);

        if (leftMagnitude > resultLimit / rightMagnitude)
        {
            return isNegativeResult ? kInt64Min : kInt64Max;
        }

        return left * right;
    };
    const auto saturatingDiv = [](const int64_t numerator, const int64_t denominator)
    {
        if (denominator == 0)
        {
            return numerator >= 0 ? kInt64Max : kInt64Min;
        }

        if (numerator == kInt64Min && denominator == -1)
        {
            return kInt64Max;
        }

        return numerator / denominator;
    };

    const int64_t totalLevel = saturatingAdd(static_cast<int64_t>(masterLevel), static_cast<int64_t>(400));
    const int64_t overLevel = saturatingSub(totalLevel, static_cast<int64_t>(255));

    const int64_t leftTerm = saturatingMul(
        saturatingMul(saturatingMul(saturatingAdd(static_cast<int64_t>(9), totalLevel), totalLevel), totalLevel),
        static_cast<int64_t>(10));
    const int64_t rightTerm = saturatingMul(
        saturatingMul(saturatingMul(saturatingAdd(static_cast<int64_t>(9), overLevel), overLevel), overLevel),
        static_cast<int64_t>(1000));
    const int64_t dataMaster = saturatingAdd(leftTerm, rightTerm);
    const int64_t numerator = saturatingSub(dataMaster, static_cast<int64_t>(3892250000ll));

    return saturatingDiv(numerator, static_cast<int64_t>(2));
}

static uint64_t ClampToInterval(const uint64_t value, const uint64_t lower, uint64_t upper)
{
    if (upper < lower)
    {
        upper = lower;
    }

    if (value < lower)
    {
        return lower;
    }

    if (value > upper)
    {
        return upper;
    }

    return value;
}

static int64_t ClampToInterval(const int64_t value, const int64_t lower, int64_t upper)
{
    if (upper < lower)
    {
        upper = lower;
    }

    if (value < lower)
    {
        return lower;
    }

    if (value > upper)
    {
        return upper;
    }

    return value;
}

static uint64_t SaturatingAddToUpper(const uint64_t current, const uint64_t add, uint64_t upper)
{
    if (upper < current)
    {
        upper = current;
    }

    const uint64_t remaining = upper - current;
    if (add >= remaining)
    {
        return upper;
    }

    return current + add;
}

static int64_t SaturatingAddToUpper(const int64_t current, const int64_t add, int64_t upper)
{
    if (upper < current)
    {
        upper = current;
    }

    const int64_t remaining = upper - current;
    if (add >= remaining)
    {
        return upper;
    }

    return current + add;
}

bool IsGameServerPort(unsigned short Port)
{
    // todo: generally, it's a bad idea to assume a specific port number (range).
    return Port > 0xADFF || Port < 0xAD00;
}

namespace
{
// Where SocketClient connects to: for the message when it can't, and for the auto-reconnect once a game server
// greets it.
struct ConnectAttempt
{
    std::wstring host;
    unsigned short port = 0;
    bool serverPick = false; // a game server the connect server sent the client to
};
ConnectAttempt s_connectAttempt;

void ReportConnectFailure(const ConnectAttempt& attempt)
{
    wchar_t connectError[256];
    mu_swprintf_s(connectError, L"Cannot connect to %ls:%d. Server may be offline.", attempt.host.c_str(),
                  attempt.port);
    // The dialog names the address; the log, which players post, follows Network::DescribeEndpointForLog.
    g_ErrorReport.Write(L"NET: Cannot connect to %hs. Server may be offline.\r\n",
                        Network::DescribeEndpointForLog(mu_wchar_to_utf8(attempt.host.c_str()), attempt.port).c_str());
    g_ErrorReport.WriteCurrentTime();

    // While auto-reconnecting we probe the server repeatedly; the reconnect
    // dialog already shows the status, so don't stack "server lost" popups.
    // On the login screen LoginSceneReconnect says it with its Reconnect / Exit message.
    if (!ReconnectManager::Instance().IsActive() && SceneFlag != LOG_IN_SCENE)
    {
        static bool connectErrorDisplayed = false;
        if (!connectErrorDisplayed)
        {
            connectErrorDisplayed = true;
            Core::Platform::ShowError("Connection Error", mu_wchar_to_utf8(connectError));
        }
    }
}
} // namespace

BOOL CreateSocket(const wchar_t* IpAddr, unsigned short Port)
{
    g_ConsoleDebug->Write(MCD_NORMAL, L"[Connect to Server] ip address = %ls, port = %d", IpAddr, Port);

    s_connectAttempt = ConnectAttempt{IpAddr, Port};
    SocketClient = new Connection(MU_C16(IpAddr), Port, IsGameServerPort(Port), &HandleIncomingPacket);
    // Only a connect that couldn't even start fails here; one the server refuses closes later (FinishFailedConnect).
    if (SocketClient->FailedToOpen())
    {
        ReportConnectFailure(s_connectAttempt);
        delete SocketClient;
        SocketClient = nullptr;
        return FALSE;
    }

    return TRUE;
}

std::unique_ptr<Connection> OpenConnectionForLater(const wchar_t* IpAddr, unsigned short Port)
{
    return std::make_unique<Connection>(MU_C16(IpAddr), Port, IsGameServerPort(Port), &HandleIncomingPacket,
                                        /*startReceiving=*/false);
}

bool FinishFailedConnect()
{
    ReportConnectFailure(s_connectAttempt);
    DeleteSocket();
    if (s_connectAttempt.serverPick && SceneFlag == LOG_IN_SCENE)
    {
        // The connect server still lists a game server that is down.
        LoginSceneReconnect::Instance().OnServerUnreachable(LoginServer::Game);
        return true;
    }

    return false;
}

void DeleteSocket()
{
    // Deleting an open connection closes it, and takes it out of the connection map first,
    // so the client library's threads reach it no more.
    delete SocketClient;
    SocketClient = nullptr;
}

int LogIn = 0;
wchar_t LogInID[MAX_USERNAME_SIZE + 1] = {
    0,
};

BOOL ConnectForLogin(const wchar_t* IpAddr, unsigned short Port, std::unique_ptr<Connection> opened)
{
    DeleteSocket();
    LogIn = 0;
    CurrentProtocolState = REQUEST_JOIN_SERVER;

    // Game server packets (CheckHack's ping, the logout on quit) go out only while a
    // game server is connected; the connect server doesn't know them.
    g_bGameServerConnected = FALSE;
    if (opened)
    {
        s_connectAttempt = ConnectAttempt{IpAddr, Port};
        SocketClient = opened.release();
        SocketClient->StartReceiving();
    }
    else if (!CreateSocket(IpAddr, Port))
    {
        return FALSE;
    }

    g_bGameServerConnected = IsGameServerPort(Port) ? TRUE : FALSE;
    return TRUE;
}

bool First = false;
int FirstTime = 0;

bool LogOut = false;

wchar_t ChatWhisperID[MAX_USERNAME_SIZE + 1];

int MoveCount = 0;

int CurrentSkill = 0;

int BuyCost = 0;

int EnableUse = 0; // todo: get rid of this, it may cause the stuck client bug, so that players can't use items anymore.

int SendGetItem =
    -1; // todo: get rid of this, it may cause the stuck client bug, so that players can't pick up anything anymore.
int SendDropItem =
    -1; // todo: get rid of this, it may cause the stuck client bug, so that players can't drop anything anymore.

int FindGuildName(wchar_t* Name)
{
    for (int i = 0; i < MARK_EDIT; i++)
    {
        MARK_t* p = &GuildMark[i];
        if (wcscmp(p->GuildName, Name) == 0)
        {
            return i;
        }
    }
    return -1;
}

void GuildTeam(CHARACTER* c)
{
    OBJECT* o = &c->Object;
    if (o->Live)
    {
        c->GuildTeam = 0;

        if (Hero->GuildMarkIndex != -1 && c->GuildMarkIndex == Hero->GuildMarkIndex)
            c->GuildTeam = 1;

        if (EnableGuildWar)
        {
            if (GuildWarIndex == -1 && GuildWarName[0])
            {
                GuildWarIndex = FindGuildName(GuildWarName);
            }
            if (GuildWarIndex >= 0 && c->GuildMarkIndex == GuildWarIndex)
            {
                c->GuildTeam = 2;
            }
        }
    }
}

void InitGuildWar()
{
    EnableGuildWar = false;
    GuildWarIndex = -1;
    GuildWarName[0] = 0;
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        GuildTeam(c);
    }
}

BOOL Util_CheckOption(std::wstring lpszCommandLine, wchar_t cOption, std::wstring& lpszString);

void ReceiveServerList(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
    int Offset = sizeof(PHEADER_DEFAULT_SUBCODE_WORD);

    BYTE Value2 = *(ReceiveBuffer + Offset++);

    g_ServerListManager->Release();

    g_ServerListManager->SetTotalServer(MAKEWORD(Value2, Data->Value));

    for (int i = 0; i < g_ServerListManager->GetTotalServer(); i++)
    {
        auto Data2 = (LPPRECEIVE_SERVER_LIST)(ReceiveBuffer + Offset);

        g_ServerListManager->InsertServerGroup(Data2->Index, Data2->Percent);

        g_ConsoleDebug->Write(MCD_RECEIVE, L"0xF4 [ReceiveServerList(%d %d %d)]", i, Data2->Index, Data2->Percent);

        Offset += sizeof(PRECEIVE_SERVER_LIST);
    }

    UI::LoginScene::ServerListReceived();
    LoginSceneReconnect::Instance().OnGreeting(LoginServer::Connect);

    g_ErrorReport.Write(L"Success Receive Server List.\r\n");

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0xF4 [ReceiveServerList]");
}
void ReceiveServerConnect(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_SERVER_ADDRESS)ReceiveBuffer;
    wchar_t IP[16];
    CMultiLanguage::ConvertFromUtf8(IP, Data->IP);

    g_ErrorReport.Write(L"[ReceiveServerConnect]");
    DeleteSocket();

    if (!CreateSocket(IP, Data->Port))
    {
        // The connect server still lists a game server that is down.
        LoginSceneReconnect::Instance().OnServerUnreachable(LoginServer::Game);
        return;
    }
    s_connectAttempt.serverPick = true;

    g_bGameServerConnected = TRUE;

    wchar_t Text[100];
    mu_swprintf(Text, I18N::Game::YouAreConnectedToTheServer, IP, Data->Port);
    UI::Chat::PostSystem(Text, mu::ui::window::TYPE_SYSTEM_MESSAGE);
}

void ReceiveServerConnectBusy(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_SERVER_BUSY)ReceiveBuffer;
    LoginSceneReconnect::Instance().RequestServerList(); // counts toward the connection's list requests
}

void ReceiveJoinServer(const BYTE* ReceiveBuffer)
{
    auto Data2 = (LPPRECEIVE_JOIN_SERVER)ReceiveBuffer;
    mu::log::Get("network")->info("NET: Login response result=0x{:02X}", Data2->Result);

    // A game server answered, so auto-reconnect can come back to it. Only game servers: a reconnect re-runs the
    // login/character/join sequence, which the connect server can't answer. Cached on its greeting,
    // not when connecting, so a server that couldn't be reached never replaces the last good one.
    if (IsGameServerPort(s_connectAttempt.port))
    {
        ReconnectManager::Instance().CacheServer(s_connectAttempt.host.c_str(), s_connectAttempt.port);
    }

    // A login may follow: the server let the client in, and the client is new enough.
    bool readyForLogin = false;

    if (LogIn != 0)
    {
        HeroKey = ((int)(Data2->NumberH) << 8) + Data2->NumberL;
        g_csMapServer.SendChangeMapServer();
    }
    else
    {
        switch (Data2->Result)
        {
        case 0x01:
            // Auto-reconnect logs in on its own and keeps its dialog on top, so
            // don't surface the manual login window underneath it.
            if (!ReconnectManager::Instance().IsActive())
            {
                UI::LoginScene::ShowLoginWindow();
            }
            HeroKey = ((int)(Data2->NumberH) << 8) + Data2->NumberL;
            CurrentProtocolState = RECEIVE_JOIN_SERVER_SUCCESS;
            break;

        default:
            g_ErrorReport.Write(L"Connecting error. ");
            g_ErrorReport.WriteCurrentTime();
            UI::LoginScene::ShowMessage(MESSAGE_SERVER_LOST);
            break;
        }

        u_int64 received = 0;
        u_int64 actual = 0;
        for (int i = 0; i < SIZE_PROTOCOLVERSION; ++i)
        {
            received |= Data2->Version[i];
            received <<= 8;
            actual |= Version[i];
            actual <<= 8;
        }

        if (actual < received)
        {
            UI::LoginScene::HideLoginWindow();
            UI::LoginScene::ShowMessage(MESSAGE_VERSION);
            g_ErrorReport.Write(L"Version dismatch - Join server.\r\n");
        }

        readyForLogin = Data2->Result == 0x01 && actual >= received;
    }

    g_GuildCache.Reset();

    // Last, once the join is handled: a login the login screen's reconnect waits to
    // send goes out only to a server that let the client in, and not while the
    // client shows that it needs a new version.
    if (LogIn == 0)
    {
        LoginSceneReconnect::Instance().OnGreeting(LoginServer::Game, readyForLogin);
    }

    // #if defined _DEBUG || defined FOR_WORK
    //     if (Data2->Result == 0x01)
    //     {
    //         wchar_t lpszTemp[256];
    //         if (Util_CheckOption(GetCommandLineW(), L'i', lpszTemp))
    //         {
    //             g_ErrorReport.Write(L"> Try to Login \"%ls\"\r\n", m_ID);
    //             SendRequestLogIn(m_ID, lpszTemp);
    //         }
    //     }
    // #endif
}

void ReceiveConfirmPassword(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_CONFIRM_PASSWORD)ReceiveBuffer;
    switch (Data->Result)
    {
    case 0:
        CurrentProtocolState = RECEIVE_CONFIRM_PASSWORD_FAIL_ID;
        break;
    case 1:
        BuxConvert((BYTE*)Data->Question, sizeof(Data->Question));
        CMultiLanguage::ConvertFromUtf8(Question, Data->Question, sizeof Data->Question);
        CurrentProtocolState = RECEIVE_CONFIRM_PASSWORD_SUCCESS;
        break;
    }
}

void ReceiveConfirmPassword2(const std::span<const BYTE> ReceiveBuffer)
{
    auto Data = safe_cast<PRECEIVE_CONFIRM_PASSWORD2>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    switch (Data->Result)
    {
    case 1:
        BuxConvert((BYTE*)Data->Password, sizeof(Data->Password));
        CMultiLanguage::ConvertFromUtf8(Password, Data->Password, sizeof Data->Password);
        CurrentProtocolState = RECEIVE_CONFIRM_PASSWORD2_SUCCESS;
        break;
    case 0:
        CurrentProtocolState = RECEIVE_CONFIRM_PASSWORD2_FAIL_ID;
        break;
    case 2:
        CurrentProtocolState = RECEIVE_CONFIRM_PASSWORD2_FAIL_ANSWER;
        break;
    case 3:
        CurrentProtocolState = RECEIVE_CONFIRM_PASSWORD2_FAIL_RESIDENT;
        break;
    }
}

void ReceiveChangePassword(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
    switch (Data->Value)
    {
    case 1:
        CurrentProtocolState = RECEIVE_CHANGE_PASSWORD_SUCCESS;
        break;
    case 0:
        CurrentProtocolState = RECEIVE_CHANGE_PASSWORD_FAIL_ID;
        break;
    case 2:
        CurrentProtocolState = RECEIVE_CHANGE_PASSWORD_FAIL_RESIDENT;
        break;
    case 3:
        CurrentProtocolState = RECEIVE_CHANGE_PASSWORD_FAIL_PASSWORD;
        break;
    }
}

void ReceiveCharacterListExtended(const BYTE* ReceiveBuffer)
{
    InitGuildWar();

    // The server sends the allowed price types again when a character enters the game.
    GameLogic::PersonalShop::SetAllowedPriceTypes({});

    ClearCharacters();
    SelectedCharacter = -1;
    SelectedHero = -1;

    auto Data = (LPPHEADER_DEFAULT_CHARACTER_LIST)ReceiveBuffer;

    int Offset = sizeof(PHEADER_DEFAULT_CHARACTER_LIST);

#ifdef _DEBUG
    g_ConsoleDebug->Write(MCD_RECEIVE, L"[ReceiveList Count %d Max class %d]", Data->CharacterCount, Data->MaxClass);
#else
    g_ErrorReport.Write(L"[ReceiveList Count %d Max class %d]", Data->CharacterCount, Data->MaxClass);
#endif

    CharacterAttribute->IsVaultExtended = Data->IsVaultExtended;
    for (int i = 0; i < Data->CharacterCount; i++)
    {
        auto Data2 = (LPPRECEIVE_CHARACTER_LIST_EXTENDED)(ReceiveBuffer + Offset);

        auto iClass = gCharacterManager.ChangeServerClassTypeToClientClassType(Data2->Class);
        float fPos[2], fAngle = 0.0f;

        switch (Data2->Index)
        {
        case 0:
            fPos[0] = 8008.0f;
            fPos[1] = 18885.0f;
            fAngle = 115.0f;
            break;
        case 1:
            fPos[0] = 7986.0f;
            fPos[1] = 19145.0f;
            fAngle = 90.0f;
            break;
        case 2:
            fPos[0] = 8046.0f;
            fPos[1] = 19400.0f;
            fAngle = 75.0f;
            break;
        case 3:
            fPos[0] = 8133.0f;
            fPos[1] = 19645.0f;
            fAngle = 60.0f;
            break;
        case 4:
            fPos[0] = 8282.0f;
            fPos[1] = 19845.0f;
            fAngle = 35.0f;
            break;
        default:
            return;
        }

        CHARACTER* c = CreateHero(Data2->Index, iClass, 0, fPos[0], fPos[1], fAngle);

        c->Level = Data2->Level;
        c->CtlCode = Data2->CtlCode;

        memset(c->ID, 0, sizeof(c->ID));

        CMultiLanguage::ConvertFromUtf8(c->ID, Data2->ID, MAX_USERNAME_SIZE);

        ReadEquipmentExtended(Data2->Index, Data2->Flags, Data2->Equipment);

        c->GuildStatus = Data2->byGuildStatus;
        Offset += sizeof(PRECEIVE_CHARACTER_LIST_EXTENDED);
    }

    CurrentProtocolState = RECEIVE_CHARACTERS_LIST;
}

CHARACTER_ENABLE g_CharCardEnable;

void ReceiveCharacterCard_New(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_CHARACTERCARD)ReceiveBuffer;
    g_CharCardEnable.bCharacterEnable[0] = false;
    g_CharCardEnable.bCharacterEnable[1] = false;
    g_CharCardEnable.bCharacterEnable[2] = false;

    if ((Data->CharacterCard & CLASS_DARK_CARD) == CLASS_DARK_CARD)
        g_CharCardEnable.bCharacterEnable[0] = true;

    if ((Data->CharacterCard & CLASS_DARK_LORD_CARD) == CLASS_DARK_LORD_CARD)
        g_CharCardEnable.bCharacterEnable[1] = true;

    if ((Data->CharacterCard & CLASS_SUMMONER_CARD) == CLASS_SUMMONER_CARD)
        g_CharCardEnable.bCharacterEnable[2] = true;

    g_ConsoleDebug->Write(MCD_NORMAL, L"[BOTH MESSAGE] CharacterCard Recv %d = %d %d %d", Data->CharacterCard,
                          g_CharCardEnable.bCharacterEnable[0], g_CharCardEnable.bCharacterEnable[1],
                          g_CharCardEnable.bCharacterEnable[2]);
}

void ReceiveCreateCharacter(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_CREATE_CHARACTER)ReceiveBuffer;
    mu::log::Get("network")->info("[CreateCharacter] response result={} index={} classRaw={} level={}", Data->Result,
                                  Data->Index, static_cast<int>(Data->Class), Data->Level);
    if (Data->Result == 1)
    {
        float fPos[2] = {0.0f, 0.0f}, fAngle = 0.0f;

        switch (Data->Index)
        {
        case 0:
            fPos[0] = 8008.0f;
            fPos[1] = 18885.0f;
            fAngle = 115.0f;
            break;
        case 1:
            fPos[0] = 7986.0f;
            fPos[1] = 19145.0f;
            fAngle = 90.0f;
            break;
        case 2:
            fPos[0] = 8046.0f;
            fPos[1] = 19400.0f;
            fAngle = 75.0f;
            break;
        case 3:
            fPos[0] = 8133.0f;
            fPos[1] = 19645.0f;
            fAngle = 60.0f;
            break;
        case 4:
            fPos[0] = 8282.0f;
            fPos[1] = 19845.0f;
            fAngle = 35.0f;
            break;
        }

        INT iCharacterKey;
        iCharacterKey = Data->Index;
        DeleteCharacter(iCharacterKey);

        CreateHero(Data->Index, CharacterView.Class, CharacterView.Skin, fPos[0], fPos[1], fAngle);
        CharactersClient[Data->Index].Level = Data->Level;
        auto serverClass = (SERVER_CLASS_TYPE)(Data->Class >> 3);
        auto iClass = gCharacterManager.ChangeServerClassTypeToClientClassType(serverClass);
        mu::log::Get("network")->info("[CreateCharacter] success serverClass={} clientClass={}",
                                      static_cast<int>(serverClass), static_cast<int>(iClass));

        CharactersClient[Data->Index].Class = iClass;
        CharactersClient[Data->Index].SkinIndex = gCharacterManager.GetSkinModelIndex(iClass);
        CMultiLanguage::ConvertFromUtf8(CharactersClient[Data->Index].ID, Data->ID, MAX_USERNAME_SIZE);
        CharactersClient[Data->Index].ID[MAX_USERNAME_SIZE] = L'\0';
        CurrentProtocolState = RECEIVE_CREATE_CHARACTER_SUCCESS;
        UI::LoginScene::CharacterCreated();
    }
    else if (Data->Result == 0)
        UI::LoginScene::ShowMessage(RECEIVE_CREATE_CHARACTER_FAIL);
    else if (Data->Result == 2)
        UI::LoginScene::ShowMessage(RECEIVE_CREATE_CHARACTER_FAIL2);

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x01 [ReceiveCreateCharacter]");
}

void ReceiveDeleteCharacter(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
    switch (Data->Value)
    {
    case 1:
        INT iKey;
        iKey = CharactersClient[SelectedHero].Key;
        DeleteCharacter(iKey);
        UI::LoginScene::ShowMessage(MESSAGE_DELETE_CHARACTER_SUCCESS);
        break;
    case 0:
        UI::LoginScene::ShowMessage(MESSAGE_DELETE_CHARACTER_GUILDWARNING);
        break;
    case 3:
        UI::LoginScene::ShowMessage(MESSAGE_DELETE_CHARACTER_ITEM_BLOCK);
        break;
    case 2:
    default:
        UI::LoginScene::ShowMessage(MESSAGE_STORAGE_RESIDENTWRONG);
        break;
    }
}

int SummonLife = 0;

extern void StopMusic();

void InitGame()
{
    EnableUse = 0;
    GameLogic::Items::HeroPendingItemUses().Clear();
    SendGetItem = -1;
    SummonLife = 0;
    SoccerTime = 0;
    SoccerObserver = false;

    g_wtMatchResult.Clear();
    g_wtMatchTimeLeft.m_Time = 0;
    g_iGoalEffect = 0;

    g_shCameraLevel = 0;

    SelectedNpc = -1;
    SelectedOperate = -1;
    SelectedCharacter = -1;
    SelectedItem = -1;

    Attacking = -1;

    CheckInventory = nullptr;

    SocketClient->ToGameServer()->SendCloseNpcRequest();

    g_iFollowCharacter = -1;

    LockInputStatus = false;

    RepairEnable = 0;
    CheckSkill = -1;

    UI::Notices::Clear();

    CharacterAttribute->InventoryExtensions = 0;
    CharacterAttribute->Ability = 0;
    CharacterAttribute->AbilityTime[0] = 0;
    CharacterAttribute->AbilityTime[1] = 0;
    CharacterAttribute->AbilityTime[2] = 0;

    CharacterMachine->StorageGold = 0;
    CharacterMachine->Gold = 0;

    g_shEventChipCount = 0;
    g_shMutoNumber[0] = -1;
    g_shMutoNumber[1] = -1;
    g_shMutoNumber[2] = -1;

    UI::Chat::Whisper::Clear();

    matchEvent::ClearMatchInfo();

    InitPartyList();

    g_csQuest.clearQuest();

    g_DuelMgr.Reset();
    UI::Windows::Hide(mu::ui::window::INTERFACE_DUEL_WINDOW);

    UI::Windows::ResetLegacyPanels();

    UI::Siege::ResetMiniMap();

    g_Direction.Init();
    g_Direction.DeleteMonster();

    RemoveAllPerosnalItemPrice(PSHOPWNDTYPE_SALE);
    RemoveAllPerosnalItemPrice(PSHOPWNDTYPE_PURCHASE);

    UI::Hud::SetGameOver(false);
    UI::Shop::ResetOwnShopTitle();
    UI::Chat::ResetLogFilter();

    UI::Guild::ClearNotices();

    // A warp list of the previous server doesn't apply to the next one; it sends its own, if any.
    SEASON3B::CMoveCommandData::GetInstance()->RestoreDataFileWarpList();
}

BOOL ReceiveLogOut(const BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    LogOut = false;
    auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
    switch (Data->Value)
    {
    case 0:
        g_GuildCache.Reset();
        memset(GuildMark[MARK_EDIT].Mark, 0, sizeof(GuildMark[MARK_EDIT].Mark));
        memset(GuildMark[MARK_EDIT].GuildName, 0, sizeof(GuildMark[MARK_EDIT].GuildName));
        SelectMarkColor = 0;
        Core::Platform::RequestQuit();
        break;
    case 1:
        App::Control::Events::RecordDisconnected("the session went back to the character list");
        StopMusic();
        AllStopSound();

        UI::Inventory::RestorePickedItem();

        MUHelper::g_MuHelper.EndSession();
        ReleaseMainData();
        CryWolfMVPInit();

        SceneFlag = CHARACTER_SCENE;
        CurrentProtocolState = REQUEST_CHARACTERS_LIST;
        SocketClient->ToGameServer()->SendRequestCharacterList(g_pMultiLanguage->GetLanguage());

        g_sceneInit.ResetForDisconnect();
        CurrentProtocolState = REQUEST_JOIN_SERVER;
        InitGame();
        break;
    case 2:
        if (SceneFlag == MAIN_SCENE)
        {
            CryWolfMVPInit();
            StopMusic();
            AllStopSound();
            UI::Inventory::RestorePickedItem();
            MUHelper::g_MuHelper.EndSession();
            ReleaseMainData();
        }

        g_GuildCache.Reset();
        memset(GuildMark[MARK_EDIT].Mark, 0, sizeof(GuildMark[MARK_EDIT].Mark));
        memset(GuildMark[MARK_EDIT].GuildName, 0, sizeof(GuildMark[MARK_EDIT].GuildName));
        SelectMarkColor = 0;
        g_ErrorReport.Write(L"[ReceiveLogOut]");
        App::Control::Events::RecordDisconnected("the server closed the session");
        if (SocketClient != nullptr)
        {
            SocketClient->Close();
            g_bGameServerConnected = false;
        }

        ReleaseCharacterSceneData();
        SceneFlag = LOG_IN_SCENE;

        g_sceneInit.ResetForDisconnect();
        CurrentProtocolState = REQUEST_JOIN_SERVER;

        LogIn = 0;
        g_csMapServer.Init();
        InitGame();
        break;
    }

    UI::Social::Reset();

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x02 [ReceiveServerList(%d)]", Data->Value);

    return (TRUE);
}

void ResetClientToLoginScene()
{
    App::Control::Events::RecordDisconnected("the game session was torn down");
    // Before ReleaseMainData: a map load's steps hold world state that it releases.
    World::MapLoad::Cancel();
    GameLogic::Monsters::Packs::Cancel();
    // A long load showed the loading screen, which only an entered world closes.
    HideLoadingSceneOverlay();

    // Mirror of the in-game logout path (see ReceiveLogOut, case 2): release the
    // active game session and return to a clean login scene. The auto-reconnect
    // flow always runs this from MAIN_SCENE, so the teardown is unconditional.
    CryWolfMVPInit();
    StopMusic();
    AllStopSound();
    UI::Inventory::RestorePickedItem();
    MUHelper::g_MuHelper.EndSession();
    ReleaseMainData();

    g_GuildCache.Reset();
    memset(GuildMark[MARK_EDIT].Mark, 0, sizeof(GuildMark[MARK_EDIT].Mark));
    memset(GuildMark[MARK_EDIT].GuildName, 0, sizeof(GuildMark[MARK_EDIT].GuildName));
    SelectMarkColor = 0;

    if (SocketClient != nullptr)
    {
        // Close but do NOT null the pointer: lots of code (and queued packet
        // handlers) dereference SocketClient unconditionally, and Send/Close
        // safely no-op on a closed connection. Nulling it here crashes them.
        // The reconnect's Waiting phase calls DeleteSocket() before reconnecting.
        SocketClient->Close();
        g_bGameServerConnected = false;
    }

    // Drop packets received for the session we just tore down so they are not
    // processed against the freed world data on the next frame.
    Network::IncomingPacketQueue::Instance().Clear();

    ReleaseCharacterSceneData();
    SceneFlag = LOG_IN_SCENE;
    g_sceneInit.ResetForDisconnect();
    CurrentProtocolState = REQUEST_JOIN_SERVER;
    LogIn = 0;
    g_csMapServer.Init();
    InitGame();

    UI::Social::Reset();
}

int HeroIndex;

void LogSafeCastSizeMismatch(const char* packet_type, std::size_t received, std::size_t expected)
{
    // %u + cast (instead of %zu) keeps the format compatible with older msvcrt
    // builds where vswprintf does not recognise C99 length modifiers. Packet
    // sizes always fit in 32 bits.
    g_ConsoleDebug->Write(MCD_ERROR, L"safe_cast<%.64hs>: received %u bytes, expected at least %u -- packet dropped",
                          packet_type ? packet_type : "?", static_cast<unsigned>(received),
                          static_cast<unsigned>(expected));
}

// C3 F3 03 CharacterInformationExtended: OpenMU appends the discriminator at
// 92, so the packet is 93 bytes.
static_assert(sizeof(PRECEIVE_JOIN_MAP_SERVER_EXTENDED) == 92);

int GetJoinMapServerStage(std::span<const BYTE> packet)
{
    constexpr std::size_t StageIndex = sizeof(PRECEIVE_JOIN_MAP_SERVER_EXTENDED);
    return packet.size() > StageIndex ? packet[StageIndex] : 0;
}

static void FinishJoinMapServer(CHARACTER* c, const PRECEIVE_JOIN_MAP_SERVER_EXTENDED* Data);

// What a hero starts a world with, before the join packet is read: no ability running, and no time or value the server
// sent for its buffs before (a new hero, or the same one in a new world).
void ResetHeroForNewWorld()
{
    CharacterAttribute->Ability = 0;
    CharacterAttribute->AbilityTime[0] = 0;
    CharacterAttribute->AbilityTime[1] = 0;
    CharacterAttribute->AbilityTime[2] = 0;
    GameLogic::Buffs::ForgetHeroSentBuffs();
}

BOOL ReceiveJoinMapServer(std::span<const BYTE> ReceiveBuffer)
{
    MouseLButton = false;
    HeroIndex = Random::Rand() % MAX_CHARACTERS_CLIENT;
    CHARACTER* c = &CharactersClient[HeroIndex];

    ResetHeroForNewWorld();

    auto const Data = safe_cast<PRECEIVE_JOIN_MAP_SERVER_EXTENDED>(ReceiveBuffer, "PRECEIVE_JOIN_MAP_SERVER_EXTENDED");
    if (Data == nullptr)
    {
        assert(false);
        return false;
    }

    CharacterAttribute->Experience = ntoh64(Data->CurrentExperience);
    CharacterAttribute->NextExperience = ntoh64(Data->ExperienceForNextLevel);
    CharacterAttribute->LevelUpPoint = Data->LevelUpPoint;
    CharacterAttribute->Strength = Data->Strength;
    CharacterAttribute->Dexterity = Data->Dexterity;
    CharacterAttribute->Vitality = Data->Vitality;
    CharacterAttribute->Energy = Data->Energy;
    CharacterAttribute->Charisma = Data->Charisma;
    CharacterAttribute->Life = Data->Life;
    CharacterAttribute->LifeMax = Data->LifeMax;
    CharacterAttribute->Mana = Data->Mana;
    CharacterAttribute->ManaMax = Data->ManaMax;
    CharacterAttribute->SkillMana = Data->SkillMana;
    CharacterAttribute->SkillManaMax = Data->SkillManaMax;
    CharacterAttribute->Shield = Data->Shield;
    CharacterAttribute->ShieldMax = Data->ShieldMax;
    CharacterAttribute->AddPoint = Data->AddPoint;
    CharacterAttribute->MaxAddPoint = Data->MaxAddPoint;
    CharacterAttribute->wMinusPoint = Data->wMinusPoint;
    CharacterAttribute->wMaxMinusPoint = Data->wMaxMinusPoint;
    CharacterAttribute->InventoryExtensions = Data->InventoryExtensions;
    CharacterAttribute->Resets = Data->Resets;
    CharacterAttribute->AttackSpeed = Data->AttackSpeed;
    CharacterAttribute->MagicSpeed = Data->MagicSpeed;
    CharacterAttribute->MaxAttackSpeed = Data->MaxAttackSpeed;
    CharacterMachine->Gold = Data->Gold;

    // Before LoadWorld, which loads the stage's map parts.
    gMapManager.SetServerStage(GetJoinMapServerStage(ReceiveBuffer));
    gMapManager.WorldActive = Data->Map;
    World::MapLoad::Begin(World::MapLoad::PackOf(gMapManager.WorldActive),
                          gMapManager.LoadWorldSteps(gMapManager.WorldActive),
                          [c, data = *Data] { FinishJoinMapServer(c, &data); });
    return TRUE;
}

// ReceiveJoinMapServer once the map is ready.
static void FinishJoinMapServer(CHARACTER* c, const PRECEIVE_JOIN_MAP_SERVER_EXTENDED* Data)
{
    if (gMapManager.WorldActive == WD_34CRYWOLF_1ST)
    {
        SocketClient->ToGameServer()->SendCrywolfInfoRequest();
    }

    matchEvent::CreateEventMatch(gMapManager.WorldActive);

    CreateCharacterPointer(c, MODEL_PLAYER, Data->PositionX, Data->PositionY, ((float)Data->Angle - 1.f) * 45.f);
    c->Key = HeroKey;

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x03 [ReceiveJoinMapServer] Key: %d Map: %d X: %d Y:%d", c->Key,
                          gMapManager.WorldActive, Data->PositionX, Data->PositionY);
    OBJECT* o = &c->Object;
    c->Class = CharacterAttribute->Class;
    c->SkinIndex = gCharacterManager.GetSkinModelIndex(c->Class);
    c->Skin = 0;
    c->PK = Data->PK;
    c->CtlCode = Data->CtlCode;

    o->Kind = KIND_PLAYER;
    SetCharacterClass(c);

    Hero = c;

    memset(c->ID, 0, sizeof c->ID);
    wcscpy(c->ID, CharacterAttribute->Name);

    for (auto& i : CharacterMachine->Equipment)
    {
        i.Type = -1;
        i.Level = 0;
        i.ExcellentFlags = 0;
    }

    CreateEffect(BITMAP_MAGIC + 2, o->Position, o->Angle, o->Light, 0, o);
    CurrentProtocolState = RECEIVE_JOIN_MAP_SERVER;

    LockInputStatus = false;
    Input::IME::CheckStatus(true, 0);

    // The other way a character lands somewhere: a warp to a map on another
    // map server arrives here instead of through the teleport packet, and a
    // scripted `warp` waits for exactly this signal.
    App::Control::Events::RecordTeleportPacket();

    LoadingWorld = 30;
    MouseUpdateTime = 0;
    MouseUpdateTimeMax = 6;

    CreatePetDarkSpirit_Now(Hero);

    CreateEffect(BITMAP_MAGIC + 2, o->Position, o->Angle, o->Light, 0, o);
    o->Alpha = 0.f;

    UI::Windows::HideAll();

    SelectedItem = -1;
    SelectedNpc = -1;
    SelectedCharacter = -1;
    SelectedOperate = -1;
    Attacking = -1;
    RepairEnable = 0;

    Hero->Movement = false;
    SetPlayerStop(Hero);

    if (gMapManager.InBloodCastle() == false)
    {
        StopBuffer(SOUND_BLOODCASTLE, true);
    }

    if (gMapManager.InChaosCastle() == false)
    {
        StopBuffer(SOUND_CHAOSCASTLE, true);
        StopBuffer(SOUND_CHAOS_ENVIR, true);
    }

    if (gMapManager.IsEmpireGuardian1() == false && gMapManager.IsEmpireGuardian2() == false &&
        gMapManager.IsEmpireGuardian3() == false && gMapManager.IsEmpireGuardian4() == false)
    {
        StopBuffer(SOUND_EMPIREGUARDIAN_WEATHER_RAIN, true);
        StopBuffer(SOUND_EMPIREGUARDIAN_WEATHER_FOG, true);
        StopBuffer(SOUND_EMPIREGUARDIAN_WEATHER_STORM, true);
        StopBuffer(SOUND_EMPIREGUARDIAN_INDOOR_SOUND, true);
    }

    UI::Hud::ShowMapName();

    CreateMyGensInfluenceGroundEffect();

    if (gMapManager.WorldActive >= WD_65DOPPLEGANGER1 && gMapManager.WorldActive <= WD_68DOPPLEGANGER4)
        ;
    else
    {
        wchar_t Text[256];
        mu_swprintf(Text, I18N::Game::WelcomeTo, gMapManager.GetMapName(gMapManager.WorldActive));

        UI::Chat::PostSystem(Text, mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }

    if (gMapManager.WorldActive == WD_30BATTLECASTLE)
    {
        UI::Siege::ShowMiniMap();
    }

    if (gMapManager.WorldActive < WD_65DOPPLEGANGER1 || gMapManager.WorldActive > WD_68DOPPLEGANGER4)
    {
        UI::Windows::Hide(mu::ui::window::INTERFACE_DOPPELGANGER_FRAME);
    }

    if (gMapManager.WorldActive < WD_69EMPIREGUARDIAN1 || WD_72EMPIREGUARDIAN4 < gMapManager.WorldActive)
    {
        UI::Windows::Hide(mu::ui::window::INTERFACE_EMPIREGUARDIAN_TIMER);
    }

    // Initialize skill requirements cache on character login
    gSkillManager.InitializeSkillAttributeRequirementsCache();

    // The commands belong to the character which just entered, so forget the
    // ones of a previous character before asking for them again.
    GameLogic::Commands::Catalog().Reset();
    GameLogic::Commands::Catalog().RequestOnce();

    // A character without a stored key configuration gets none from the server
    // (OpenMU sends it right after the join packet, or not at all; it waited in
    // the queue while the map loaded), so its settings are saved a moment after
    // this, too.
    SetJoinedMapServer();

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x03 [ReceiveJoinMapServer]");
}

static void RevivalAfterMapLoad(CHARACTER* c, int OldWorld);
static void FinishRevival(CHARACTER* c);

void ReceiveRevival(const BYTE* ReceiveBuffer)
{
    MouseLButton = false;
    Hero->Object.Teleport = false;
    Hero->Object.Live = false;
    auto Data = (LPPRECEIVE_REVIVAL_EXTENDED)ReceiveBuffer;

    CharacterAttribute->Life = Data->Life;
    CharacterAttribute->Mana = Data->Mana;
    CharacterAttribute->Shield = Data->Shield;
    CharacterAttribute->SkillMana = Data->SkillMana;

    if (gCharacterManager.IsMasterExperienceActive(CharacterAttribute->Class, CharacterAttribute->Level) == true)
    {
        const auto lowerBound = GetMasterLowerBound(Master_Level_Data.nMLevel);
        const auto upperBound = Master_Level_Data.lNext_MasterLevel_Experince;
        const auto currentExperience = Master_Level_Data.lMasterLevel_Experince;
        const auto rawRevivalExperience = Data->CurrentExperience;
        const auto swappedRevivalExperience = ntoh64(Data->CurrentExperience);

        const bool rawConvertible = rawRevivalExperience <= static_cast<uint64_t>(kInt64Max);
        const bool swappedConvertible = swappedRevivalExperience <= static_cast<uint64_t>(kInt64Max);
        const auto rawCandidate = rawConvertible ? static_cast<int64_t>(rawRevivalExperience) : currentExperience;
        const auto swappedCandidate =
            swappedConvertible ? static_cast<int64_t>(swappedRevivalExperience) : currentExperience;

        const bool isRawPlausible = rawConvertible && (rawCandidate >= lowerBound && rawCandidate <= upperBound);
        const bool isSwappedPlausible =
            swappedConvertible && (swappedCandidate >= lowerBound && swappedCandidate <= upperBound);

        int64_t selectedExperience = currentExperience;
        if (isRawPlausible != isSwappedPlausible)
        {
            selectedExperience = isRawPlausible ? rawCandidate : swappedCandidate;
        }
        else if (isRawPlausible && isSwappedPlausible)
        {
            selectedExperience = rawCandidate;
        }

        Master_Level_Data.lMasterLevel_Experince = ClampToInterval(selectedExperience, lowerBound, upperBound);
    }
    else
    {
        const auto lowerBound = GetNormalLowerBound(CharacterAttribute->Level);
        const auto upperBound = CharacterAttribute->NextExperience;
        const auto currentExperience = CharacterAttribute->Experience;
        const auto rawRevivalExperience = Data->CurrentExperience;
        const auto swappedRevivalExperience = ntoh64(Data->CurrentExperience);

        const bool isRawPlausible = rawRevivalExperience >= lowerBound && rawRevivalExperience <= upperBound;
        const bool isSwappedPlausible =
            swappedRevivalExperience >= lowerBound && swappedRevivalExperience <= upperBound;

        uint64_t selectedExperience = currentExperience;
        if (isRawPlausible != isSwappedPlausible)
        {
            selectedExperience = isRawPlausible ? rawRevivalExperience : swappedRevivalExperience;
        }
        else if (isRawPlausible && isSwappedPlausible)
        {
            selectedExperience = rawRevivalExperience;
        }

        CharacterAttribute->Experience = ClampToInterval(selectedExperience, lowerBound, upperBound);
    }

    CharacterMachine->Gold = Data->Gold;
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        c->Object.Live = false;
    }

    BYTE Temp = Hero->PK;
    int TempGuild = Hero->GuildMarkIndex;

    CHARACTER* c = &CharactersClient[HeroIndex];

    BYTE BackUpGuildStatus = c->GuildStatus;
    BYTE BackUpGuildType = c->GuildType;
    BYTE BackUpGuildRelationShip = c->GuildRelationShip;
    BYTE byBackupEtcPart = c->EtcPart;

    CreateCharacterPointer(c, MODEL_PLAYER, Data->PositionX, Data->PositionY, ((float)Data->Angle - 1.f) * 45.f);
    c->Key = HeroKey;
    c->GuildStatus = BackUpGuildStatus;
    c->GuildType = BackUpGuildType;
    c->GuildRelationShip = BackUpGuildRelationShip;
    c->EtcPart = byBackupEtcPart;

    OBJECT* o = &c->Object;
    c->Class = CharacterAttribute->Class;
    c->Skin = 0;
    c->PK = Temp;
    o->Kind = KIND_PLAYER;
    c->GuildMarkIndex = TempGuild;
    c->SafeZone = true;
    SetCharacterClass(c);
    SetPlayerStop(c);
    CreateEffect(BITMAP_MAGIC + 2, o->Position, o->Angle, o->Light, 0, o);
    ClearItems();
    ClearCharacters(HeroKey);
    RemoveAllShopTitleExceptHero();

    if (gMapManager.WorldActive >= WD_45CURSEDTEMPLE_LV1 && gMapManager.WorldActive <= WD_45CURSEDTEMPLE_LV6)
    {
        if (!(Data->Map >= WD_45CURSEDTEMPLE_LV1 && Data->Map <= WD_45CURSEDTEMPLE_LV6))
        {
            g_CursedTemple->ResetCursedTemple();
            UI::Windows::Hide(mu::ui::window::INTERFACE_CURSEDTEMPLE_GAMESYSTEM);
        }
    }

    // A revival names no stage of the map.
    gMapManager.SetServerStage(0);
    if (!gMapManager.IsServerMapLoaded(Data->Map))
    {
        const int OldWorld = gMapManager.WorldActive;

        gMapManager.WorldActive = Data->Map;
        World::MapLoad::Begin(World::MapLoad::PackOf(gMapManager.WorldActive),
                              gMapManager.LoadWorldSteps(gMapManager.WorldActive),
                              [c, OldWorld]
                              {
                                  RevivalAfterMapLoad(c, OldWorld);
                                  FinishRevival(c);
                              });
        return;
    }
    FinishRevival(c);
}

// ReceiveRevival on another map, once that map is ready.
static void RevivalAfterMapLoad(CHARACTER* c, int OldWorld)
{
    OBJECT* o = &c->Object;
    if ((gMapManager.InChaosCastle(OldWorld) == true && OldWorld != gMapManager.WorldActive) ||
        gMapManager.InChaosCastle() == true)
    {
        SetCharacterClass(Hero);
    }

    if (gMapManager.InChaosCastle() == false)
    {
        StopBuffer(SOUND_CHAOSCASTLE, true);
        StopBuffer(SOUND_CHAOS_ENVIR, true);
    }

    if (gMapManager.IsEmpireGuardian1() == false && gMapManager.IsEmpireGuardian2() == false &&
        gMapManager.IsEmpireGuardian3() == false && gMapManager.IsEmpireGuardian4() == false)
    {
        StopBuffer(SOUND_EMPIREGUARDIAN_WEATHER_RAIN, true);
        StopBuffer(SOUND_EMPIREGUARDIAN_WEATHER_FOG, true);
        StopBuffer(SOUND_EMPIREGUARDIAN_WEATHER_STORM, true);
        StopBuffer(SOUND_EMPIREGUARDIAN_INDOOR_SOUND, true);
    }

    if (gMapManager.WorldActive == -1 || c->Helper.Type != MODEL_HORN_OF_DINORANT || c->SafeZone)
    {
        o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]);
    }
    else
    {
        if (gMapManager.WorldActive == WD_8TARKAN || gMapManager.WorldActive == WD_10HEAVEN)
            o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]) + 90.f;
        else
            o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]) + 30.f;
    }
}

// The end of ReceiveRevival, on its map.
static void FinishRevival(CHARACTER* c)
{
    CreatePetDarkSpirit_Now(c);
    SummonLife = 0;
    GuildTeam(c);

    UI::Hud::ShowMapName();

    CreateMyGensInfluenceGroundEffect();

    if (gMapManager.WorldActive < WD_65DOPPLEGANGER1 || gMapManager.WorldActive > WD_68DOPPLEGANGER4)
    {
        UI::Windows::Hide(mu::ui::window::INTERFACE_DOPPELGANGER_FRAME);
    }
    if (gMapManager.WorldActive < WD_69EMPIREGUARDIAN1 || WD_72EMPIREGUARDIAN4 < gMapManager.WorldActive)
    {
        UI::Windows::Hide(mu::ui::window::INTERFACE_EMPIREGUARDIAN_TIMER);
    }

    UI::Windows::HideAll();

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x04 [ReceiveRevival]");
}

void ReceiveMagicList(const BYTE* ReceiveBuffer)
{
    int Master_Skill_Bool = -1;
    int Skill_Bool = -1;

    auto Data = (LPPHEADER_MAGIC_LIST_COUNT)ReceiveBuffer;
    int Offset = sizeof(PHEADER_MAGIC_LIST_COUNT);
    if (Data->Value == 0xFF)
    {
        auto Data2 = (LPPRECEIVE_MAGIC_LIST)(ReceiveBuffer + Offset);
        CharacterAttribute->Skill[Data2->Index] = AT_SKILL_UNDEFINED;
        CharacterAttribute->SkillLevel[Data2->Index] = 0;
    }
    else if (Data->Value == 0xFE)
    {
        auto Data2 = (LPPRECEIVE_MAGIC_LIST)(ReceiveBuffer + Offset);
        CharacterAttribute->Skill[Data2->Index] = (ActionSkillType)Data2->Type;
        CharacterAttribute->SkillLevel[Data2->Index] = Data2->Level;
    }
    else if (Data->ListType == 0x02)
    {
        for (int i = 0; i < Data->Value; ++i)
        {
            auto Data2 = (LPPRECEIVE_MAGIC_LIST)(ReceiveBuffer + Offset);
            CharacterAttribute->Skill[Data2->Index] = AT_SKILL_UNDEFINED;
            CharacterAttribute->SkillLevel[Data2->Index] = 0;
        }
    }
    else
    {
        if (Data->ListType == 0x00)
        {
            ZeroMemory(CharacterAttribute->Skill, sizeof(CharacterAttribute->Skill));
            ZeroMemory(CharacterAttribute->SkillLevel, sizeof(CharacterAttribute->SkillLevel));
        }
        for (int i = 0; i < Data->Value; i++)
        {
            auto Data2 = (LPPRECEIVE_MAGIC_LIST)(ReceiveBuffer + Offset);
            CharacterAttribute->Skill[Data2->Index] = (ActionSkillType)Data2->Type;
            CharacterAttribute->SkillLevel[Data2->Index] = Data2->Level;
            Offset += sizeof(PRECEIVE_MAGIC_LIST);
        }

        if (gCharacterManager.GetBaseClass(Hero->Class) == CLASS_DARK_LORD)
        {
            for (int i = 0; i < PET_CMD_END; ++i)
            {
                CharacterAttribute->Skill[AT_PET_COMMAND_DEFAULT + i] = (ActionSkillType)(AT_PET_COMMAND_DEFAULT + i);
            }
        }
    }

    CharacterAttribute->SkillNumber = 0;
    CharacterAttribute->SkillMasterNumber = 0;

    int SkillType = 0;
    for (auto& i : CharacterAttribute->Skill)
    {
        SkillType = i;
        if (SkillType != 0)
        {
            CharacterAttribute->SkillNumber++;
            BYTE SkillUseType = g_SkillDatabase.Get(SkillType).SkillUseType;
            if (SkillUseType == SKILL_USE_TYPE_MASTER)
            {
                CharacterAttribute->SkillMasterNumber++;
            }
        }
    }
    if (Hero->CurrentSkill >= CharacterAttribute->SkillNumber)
        Hero->CurrentSkill = 0;
    if (CharacterAttribute->SkillNumber == 1)
        Hero->CurrentSkill = 0;
    if (Hero->CurrentSkill >= 0 && CharacterAttribute->Skill[Hero->CurrentSkill] == AT_SKILL_UNDEFINED)
        Hero->CurrentSkill = 0;
    auto Skill = AT_SKILL_UNDEFINED;

    for (int i = 0; i < MAX_SKILL_SLOTS; i++)
    {
        Skill = CharacterAttribute->Skill[Hero->CurrentSkill];
        if (Skill >= AT_SKILL_STUN && Skill <= AT_SKILL_REMOVAL_BUFF)
            Hero->CurrentSkill++;
        else
            break;
    }

    for (int i = 0; i < MAX_SKILL_SLOTS; i++)
    {
        Skill = CharacterAttribute->Skill[i];
        if (AT_SKILL_POWER_SLASH_STR == Skill || AT_SKILL_TRIPLE_SHOT_STR == Skill ||
            AT_SKILL_TRIPLE_SHOT_MASTERY == Skill)
        {
            Master_Skill_Bool = i;
        }
        if (AT_SKILL_POWER_SLASH == Skill || Skill == AT_SKILL_TRIPLE_SHOT)
        {
            Skill_Bool = i;
        }
    }

    if (Master_Skill_Bool > -1 && Skill_Bool > -1)
        CharacterAttribute->Skill[Skill_Bool] = AT_SKILL_UNDEFINED;

    // Skills have changed, invalidate skill requirements cache
    gSkillManager.InvalidateSkillAttributeRequirementsCache();

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x11 [ReceiveMagicList]");
}

static_assert(sizeof(PMSG_MASTER_SKILL_LIST_SEND) == Network::Packets::MasterSkillListHeaderSize);
static_assert(sizeof(PMSG_MASTER_SKILL_LIST) == Network::Packets::MasterSkillListRow::Size);

void Receive_Master_SetSkillList(std::span<const BYTE> ReceiveBuffer)
{
    const auto rows = Network::Packets::ParseMasterSkillList(ReceiveBuffer);
    if (!rows)
    {
        LogSafeCastSizeMismatch("PMSG_MASTER_SKILL_LIST_SEND", ReceiveBuffer.size(),
                                Network::Packets::MasterSkillListHeaderSize);
        return;
    }

    g_MasterSkillLevels.Clear();

    std::vector<UI::Hud::MasterSkill> skills;
    skills.reserve(rows->size());
    for (const auto& row : *rows)
    {
        skills.push_back({row.index, row.level, row.value, row.nextValue});
    }
    UI::Hud::ReplaceMasterSkills(Hero->Class, skills);

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x53 [Receive_Master_SetSkillList]");
}

void ReceiveMuHelperConfigurationData(std::span<const BYTE> ReceiveBuffer)
{
    auto pMuHelperData = safe_cast<PRECEIVE_MUHELPER_DATA>(ReceiveBuffer.subspan(4));
    if (pMuHelperData == nullptr)
    {
        assert(false);
        return;
    }

    MUHelper::ConfigData config;
    MUHelper::ConfigDataSerDe::Deserialize(*pMuHelperData, config);
    UI::MuHelper::LoadSavedConfig(config);

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0xAE [ReceiveMuHelperConfigurationData]");
}

void ReceiveMuHelperStatusUpdate(std::span<const BYTE> ReceiveBuffer)
{
    auto pMuHelperStatus = safe_cast<PRECEIVE_MUHELPER_STATUS>(ReceiveBuffer.subspan(4));
    if (pMuHelperStatus == nullptr)
    {
        assert(false);
        return;
    }

    if (pMuHelperStatus->Pause)
    {
        MUHelper::g_MuHelper.Stop();
    }
    else
    {
        MUHelper::g_MuHelper.Start();

        if (pMuHelperStatus->Money > 0 && pMuHelperStatus->ConsumeMoney)
        {
            MUHelper::g_MuHelper.AddCost(pMuHelperStatus->Money);
            int iTotalCost = MUHelper::g_MuHelper.GetTotalCost();

            wchar_t Text[100];
            mu_swprintf(Text, I18N::Game::DZenSHaveBeenSpentInImplementingOfficialMUHelper, iTotalCost);
            UI::Chat::PostSystem(Text, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        }
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x51 [ReceiveMuHelperStatusUpdate]");
}

void ReceiveDeleteInventory(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
    if (Data->SubCode != 0xff)
        UI::Inventory::RemoveItem(Data->SubCode);

    if (Data->Value)
    {
        // The answer to a use: the used item is gone.
        EnableUse = 0;
        if (Data->SubCode != 0xff)
            GameLogic::Items::HeroPendingItemUses().Answered(Data->SubCode);
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x28 [ReceiveDeleteInventory(%d %d)]", Data->SubCode, Data->Value);
}

int CalcItemLength(std::span<const BYTE> ReceiveBuffer)
{
    const int available = static_cast<int>(ReceiveBuffer.size());
    auto Data = safe_cast<PITEM_EXTENDED_BASE>(ReceiveBuffer, "item");
    if (Data == nullptr)
    {
        return available;
    }

    int size = 5;
    if (Data->OptionFlags & ItemOptionFlags::HasOption)
    {
        size++;
    }

    if (Data->OptionFlags & ItemOptionFlags::HasExcellent)
    {
        size++;
    }

    if (Data->OptionFlags & ItemOptionFlags::HasAncient)
    {
        size++;
    }

    if (Data->OptionFlags & ItemOptionFlags::HasHarmony)
    {
        size++;
    }

    if (Data->OptionFlags & ItemOptionFlags::HasSockets)
    {
        const int socketCount = size < available ? ReceiveBuffer[size] & 0xF : 0;
        size++;
        size += socketCount;
    }

    if (size > available)
    {
        g_ConsoleDebug->Write(MCD_ERROR, L"Item data cut short: %d of %d bytes", available, size);
        return available;
    }
    return size;
}

BOOL ReceiveInventoryExtended(std::span<const BYTE> ReceiveBuffer)
{
    for (auto& i : CharacterMachine->Equipment)
    {
        i.Type = -1;
        i.Number = 0;
        i.ExcellentFlags = 0;
    }

    UI::Inventory::ClearAllItems();

    auto Data = safe_cast<PHEADER_DEFAULT_SUBCODE_WORD>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return false;
    }

    int Offset = sizeof(PHEADER_DEFAULT_SUBCODE_WORD);
    DeleteMount(&Hero->Object);
    giPetManager::DeletePet(Hero);

    ThePetProcess().DeletePet(Hero);

    for (int i = 0; i < Data->Value; i++)
    {
        auto itemStartData = safe_cast<PRECEIVE_INVENTORY_EXTENDED>(ReceiveBuffer.subspan(Offset));
        if (itemStartData == nullptr)
        {
            assert(false);
            return false;
        }

        UI::Inventory::DiscardPickedItem();
        int itemindex = itemStartData->Index;
        Offset++;

        auto itemData = ReceiveBuffer.subspan(Offset);
        int length = CalcItemLength(itemData);
        itemData = itemData.subspan(0, length);

        UI::Inventory::InsertItem(itemindex, itemData);

        Offset += length;
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x10 [ReceiveInventory]");

    return (TRUE);
}

void ReceiveTradeInventoryExtended(std::span<const BYTE> ReceiveBuffer)
{
    auto Data = safe_cast<PHEADER_DEFAULT_SUBCODE_WORD>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    int Offset = sizeof(PHEADER_DEFAULT_SUBCODE_WORD);

    // SubCode 3 and 5: a combination result (5: a failed resurrection) whose items refill the mix
    // grid; anything else lists the open NPC shop's or vault's contents.
    const bool isMixResult = Data->SubCode == 3 || Data->SubCode == 5;
    if (Data->SubCode == 3)
    {
        UI::Mix::SetFinished();
        PlayBuffer(SOUND_MIX01);
        PlayBuffer(SOUND_BREAK01);
        UI::Mix::ClearItems();
    }
    else if (Data->SubCode == 5)
    {
        UI::Chat::PostSystem(I18N::Game::ResurrectionFailed, mu::ui::window::TYPE_ERROR_MESSAGE);
        PlayBuffer(SOUND_MIX01);
        PlayBuffer(SOUND_BREAK01);
        UI::Mix::SetFinished();
        UI::Mix::ClearItems();
    }
    else
    {
        for (auto& i : ShopInventory)
        {
            i.Type = -1;
            i.Number = 0;
        }
    }

    std::vector<UI::Storage::ContainerItem> listed;

    for (int i = 0; i < Data->Value; i++)
    {
        auto itemStartData = safe_cast<PRECEIVE_INVENTORY_EXTENDED>(ReceiveBuffer.subspan(Offset));
        if (itemStartData == nullptr)
        {
            assert(false);
            return;
        }

        int itemindex = itemStartData->Index;
        Offset++;

        auto itemData = ReceiveBuffer.subspan(Offset);
        int length = CalcItemLength(itemData);
        itemData = itemData.subspan(0, length);

        if (isMixResult)
            UI::Mix::InsertItem(itemindex, itemData);
        else
            listed.push_back({ itemindex, itemData });

        Offset += length;
    }

    if (!isMixResult)
        UI::Storage::ContainerListed(listed);

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x31 [ReceiveTradeInventoryExtended]");
}

void ReceiveChat(const BYTE* ReceiveBuffer)
{
    if (SceneFlag == LOG_IN_SCENE)
    {
        g_ErrorReport.Write(L"Send Request Server List.\r\n");
        SocketClient->ToConnectServer()->SendServerListRequest();
    }
    else
    {
        auto Data = (LPPCHATING)ReceiveBuffer;

        wchar_t ID[MAX_USERNAME_SIZE + 1]{};
        CMultiLanguage::ConvertFromUtf8(ID, Data->ID, MAX_USERNAME_SIZE);
        ID[MAX_USERNAME_SIZE] = L'\0';

        const auto messageSize = Data->Header.Size - MAX_USERNAME_SIZE - sizeof(PBMSG_HEADER);
        wchar_t Text[MAX_CHAT_SIZE + 1]{};
        CMultiLanguage::ConvertFromUtf8(Text, Data->ChatText);
        Text[MAX_CHAT_SIZE] = L'\0';

        // The prefix the branches below consume is what says which channel
        // this line belongs to; it is read before they shift it away.
        const char* chatKind = Text[0] == L'~'                        ? "party"
                               : (Text[0] == L'@' && Text[1] == L'@') ? "union"
                               : Text[0] == L'@'                      ? "guild"
                               : Text[0] == L'$'                      ? "gens"
                               : Text[0] == L'#'                      ? "gm"
                                                                      : "public";

        if (Text[0] == L'~')
        {
            for (int i = 0; i < messageSize - 1; i++)
                Text[i] = Text[i + 1];
            UI::Chat::PostChat(ID, Text, mu::ui::window::TYPE_PARTY_MESSAGE);
        }
        else if (Text[0] == L'@' && Text[1] == L'@')
        {
            for (int i = 0; i < messageSize - 2; i++)
                Text[i] = Text[i + 2];
            UI::Chat::PostChat(ID, Text, mu::ui::window::TYPE_UNION_MESSAGE);
        }
        else if (Text[0] == L'@')
        {
            for (int i = 0; i < messageSize - 1; i++)
                Text[i] = Text[i + 1];
            UI::Chat::PostChat(ID, Text, mu::ui::window::TYPE_GUILD_MESSAGE);
        }
        else if (Text[0] == L'$')
        {
            for (int i = 0; i < messageSize - 1; i++)
                Text[i] = Text[i + 2];
            UI::Chat::PostChat(ID, Text, mu::ui::window::TYPE_GENS_MESSAGE);
        }
        else if (Text[0] == L'#')
        {
            for (int i = 0; i < messageSize - 1; i++)
                Text[i] = Text[i + 1];

            CHARACTER* pFindGm = nullptr;

            for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
            {
                CHARACTER* c = &CharactersClient[i];
                OBJECT* o = &c->Object;
                if (o->Live && o->Kind == KIND_PLAYER &&
                    (g_isCharacterBuff((&c->Object), eBuff_GMEffect) || (c->CtlCode == CTLCODE_20OPERATOR) ||
                     (c->CtlCode == CTLCODE_08OPERATOR)))
                {
                    if (wcscmp(c->ID, ID) == 0)
                    {
                        pFindGm = c;
                        break;
                    }
                }
            }
            if (pFindGm)
            {
                UI::Chat::AssignChat(ID, Text);
                UI::Chat::PostChat(ID, Text, mu::ui::window::TYPE_GM_MESSAGE);
            }
            else
            {
                UI::Chat::AssignChat(ID, Text, 1);
            }
        }
        else
        {
            CHARACTER* pFindGm = nullptr;
            for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
            {
                CHARACTER* c = &CharactersClient[i];
                OBJECT* o = &c->Object;
                if (o->Live && o->Kind == KIND_PLAYER && g_isCharacterBuff((&c->Object), eBuff_GMEffect) ||
                    (c->CtlCode == CTLCODE_20OPERATOR) || (c->CtlCode == CTLCODE_08OPERATOR))
                {
                    if (wcscmp(c->ID, ID) == 0)
                    {
                        pFindGm = c;
                        break;
                    }
                }
            }
            if (pFindGm)
            {
                UI::Chat::AssignChat(ID, Text);
                UI::Chat::PostChat(ID, Text, mu::ui::window::TYPE_GM_MESSAGE);
            }
            else
            {
                UI::Chat::AssignChat(ID, Text);
                UI::Chat::PostChat(ID, Text, mu::ui::window::TYPE_CHAT_MESSAGE);
            }
        }

        App::Control::Events::RecordChatLine(ID, Text, chatKind);
    }
}

void ReceiveChatWhisper(const BYTE* ReceiveBuffer)
{
    if (UI::Chat::IsWhisperBlocked())
    {
        return;
    }

    auto Data = (LPPCHATING)ReceiveBuffer;

    wchar_t ID[MAX_USERNAME_SIZE + 1]{};
    CMultiLanguage::ConvertFromUtf8(ID, Data->ID, MAX_USERNAME_SIZE);
    ID[MAX_USERNAME_SIZE] = L'\0';

    const auto messageSize = Data->Header.Size - MAX_USERNAME_SIZE - sizeof(PBMSG_HEADER);
    wchar_t Text[MAX_CHAT_SIZE + 1]{};
    CMultiLanguage::ConvertFromUtf8(Text, Data->ChatText, messageSize);
    Text[messageSize] = L'\0';

    if (!UI::Chat::FilterIncoming(UI::Chat::IncomingKind::Whisper, ID, Text))
    {
        return;
    }

    UI::Chat::Whisper::Register(10, ID);

    if (UI::Options::IsWhisperSoundOn())
    {
        PlayBuffer(SOUND_WHISPER);
    }

    UI::Chat::PostChat(ID, Text, mu::ui::window::TYPE_WHISPER_MESSAGE);

    App::Control::Events::RecordChatLine(ID, Text, "whisper");
}

void ReceiveChatWhisperResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    switch (Data->Value)
    {
    case 0:
    {
        UI::Chat::PostChat(ChatWhisperID, I18N::Game::NoUsers, mu::ui::window::TYPE_ERROR_MESSAGE,
                                mu::ui::window::TYPE_WHISPER_MESSAGE);
    }
    }
}

void ReceiveChatKey(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPCHATING_KEY)ReceiveBuffer;
    int Key = ((int)(Data->KeyH) << 8) + Data->KeyL;
    int Index = FindCharacterIndex(Key);

    if (Hero->GuildStatus == G_MASTER && wcscmp(CharactersClient[Index].ID, L"길드 마스터") == 0)
    {
        UI::Windows::Show(mu::ui::window::INTERFACE_NPCGUILDMASTER);

        GuildInputEnable = true;
        InputEnable = false;
        ClearInput(FALSE);
        InputTextMax[0] = 8;
        InputNumber = 0;

        if (Hero->GuildMarkIndex == -1)
            Hero->GuildMarkIndex = MARK_EDIT;
        return;
    }

    wchar_t ChatText[sizeof Data->ChatText + 1]{};
    CMultiLanguage::ConvertFromUtf8(ChatText, Data->ChatText, sizeof Data->ChatText);
    UI::Chat::CreateChat(CharactersClient[Index].ID, ChatText, &CharactersClient[Index]);
}

void ReceiveNotice(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_NOTICE)ReceiveBuffer;
    wchar_t Text[256]{};
    CMultiLanguage::ConvertFromUtf8(Text, Data->Notice);
    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x0D [ReceiveNotice(%ls)]", Text);

    // A system line also answers a refused item use. A filter hides the line, not that answer.
    if (Data->Result == 1 && CHARACTER_SCENE != SceneFlag)
    {
        EnableUse = 0;
    }

    const UI::Chat::IncomingKind kind = Data->Result == 1   ? UI::Chat::IncomingKind::System
                                        : Data->Result == 2 ? UI::Chat::IncomingKind::Guild
                                                            : UI::Chat::IncomingKind::Banner;
    if (!UI::Chat::FilterIncoming(kind, L"", Text))
    {
        return;
    }

    if (Data->Result == 0)
    {
        UI::Notices::Create(Text, 0);
    }
    else if (Data->Result == 1)
    {
        if (CHARACTER_SCENE != SceneFlag)
        {
            UI::Chat::PostSystem(Text, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        }
        else
        {
            UI::LoginScene::AddServerMessage(Text);
        }
    }
    else if (Data->Result == 2)
    {
        wchar_t FullText[300]{0};
        mu_swprintf(FullText, I18N::Game::NoticeForGuildMembersS, Text);
        UI::Notices::Create(FullText, 1);
        UI::Guild::AddNotice(Text);
    }
    else if (Data->Result >= 10 && Data->Result <= 15)
    {
        if (Data->Notice[0] != '\0')
        {
            UI::Hud::AddSlideNotice(Data->Count, Data->Delay, Text, Data->Result - 10, Data->Speed / 10.0f,
                                    Data->Color);
        }
    }
}

void ReceiveMoveCharacter(std::span<const BYTE> ReceiveBuffer)
{
    auto fixedSize = sizeof(PMOVE_CHARACTER);
    auto Data = safe_cast<PMOVE_CHARACTER>(ReceiveBuffer.subspan(0, fixedSize));
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    auto pathNum = Data->PathMetadata & 0x0F;
    if (pathNum > MAX_PATH_FIND)
    {
        pathNum = MAX_PATH_FIND;
    }

    auto requiredSize = fixedSize + (pathNum + 1) / 2;
    if (ReceiveBuffer.size() < requiredSize)
    {
        assert(false);
        return;
    }

    int Key = ((int)(Data->KeyH) << 8) + Data->KeyL;
    CHARACTER* c = &CharactersClient[FindCharacterIndex(Key)];
    OBJECT* o = &c->Object;

    if (c->Dead > 0 || !o->Live)
    {
        return;
    }

    if (IsMonster(c))
    {
        MUHelper::g_MuHelper.AddTarget(Key, false);
    }

    c->TargetX = Data->TargetX;
    c->TargetY = Data->TargetY;
    c->TargetAngle = Data->PathMetadata >> 4;

    g_ConsoleDebug->Write(MCD_RECEIVE, L"ID : %ls | sX : %d | sY : %d | tX : %d | tY : %d", c->ID, Data->SourceX,
                          Data->SourceY, c->TargetX, c->TargetY);

    if (Key == HeroKey)
    {
        if (!c->Movement)
        {
            c->PositionX = Data->TargetX;
            c->PositionY = Data->TargetY;
        }
        return;
    }

    if (o->Type == MODEL_CRUST)
    {
        c->PositionX = Data->TargetX;
        c->PositionY = Data->TargetY;
        o->Angle[2] = CreateAngle(o->Position[0], o->Position[1], c->PositionX * 100.f, c->PositionY * 100.f);
        SetPlayerWalk(c);
        c->JumpTime = 1;

        return;
    }

    if (c->Appear != 0)
    {
        return;
    }

    // Without a path the running glide carries on to the walk's end, as before, so the character never freezes where
    // it is drawn. MoveMonsterClient tries the walk again every frame.
    if (!StartObservedWalk(c))
    {
        c->Movement = false;
        SetPlayerStop(c);
    }
}

void ReceiveMovePosition(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_MOVE_POSITION)ReceiveBuffer;
    int Key = ((int)(Data->KeyH) << 8) + Data->KeyL;
    CHARACTER* c = &CharactersClient[FindCharacterIndex(Key)];

    OBJECT* o = &c->Object;
    if (o->Type == MODEL_BALL)
    {
        o->Gravity = 20.f;
        o->Direction[1] = (Data->PositionX - (c->PositionX)) * 400.f;
        o->Direction[0] = -(Data->PositionY - (c->PositionY)) * 400.f;
        PlayBuffer(SOUND_MENU01);
        CreateBomb(o->Position, false);
    }

    c->PositionX = Data->PositionX;
    c->PositionY = Data->PositionY;
    c->TargetX = Data->PositionX;
    c->TargetY = Data->PositionY;
    c->JumpTime = 1;
    c->Movement = false;
    c->Path.PathNum = 0;
    c->Path.CurrentPath = 0;
    c->Path.CurrentPathFloat = 0;
    // It slides to the server's tile (PushingCharacter) from where it is drawn, without the sideways shift of a flying
    // bank.
    Engine::Characters::ForgetFlightPivotShift(c);
    SetPlayerStop(c);
}

extern int EnableEvent;

// C3 1C 0F MapChanged: the map number's low byte at 6. MapChangedExtended
// appends the discriminator at 15, so the packet is 16 bytes.
static_assert(offsetof(PRECEIVE_TELEPORT_POSITION, Map) == 6);
static_assert(offsetof(PRECEIVE_TELEPORT_POSITION, MapDiscriminator) == 15);

int GetTeleportStage(const PRECEIVE_TELEPORT_POSITION& packet)
{
    return packet.Header.Size > offsetof(PRECEIVE_TELEPORT_POSITION, MapDiscriminator) ? packet.MapDiscriminator : 0;
}

static void TeleportAfterMapLoad(OBJECT* o, int OldWorld);
static void TeleportIntoView(OBJECT* o);
static void FinishTeleport(BYTE flag, int iEtcPart);

BOOL ReceiveTeleport(const BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    UI::Inventory::RestorePickedItem();

    auto Data = (LPPRECEIVE_TELEPORT_POSITION)ReceiveBuffer;
    gMapManager.SetServerStage(GetTeleportStage(*Data));
    Hero->PositionX = Data->PositionX;
    Hero->PositionY = Data->PositionY;

    Hero->JumpTime = 0;

    OBJECT* o = &Hero->Object;
    o->Position[0] = ((float)(Hero->PositionX) + 0.5f) * TERRAIN_SCALE;
    o->Position[1] = ((float)(Hero->PositionY) + 0.5f) * TERRAIN_SCALE;
    Engine::Characters::ForgetFlightPivotShift(Hero);

    if (gMapManager.WorldActive == -1 || Hero->Helper.Type != MODEL_HORN_OF_DINORANT || Hero->SafeZone)
    {
        o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]);
    }
    else
    {
        if (gMapManager.WorldActive == WD_8TARKAN || gMapManager.WorldActive == WD_10HEAVEN)
            o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]) + 90.f;
        else
            o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]) + 30.f;
    }

    if (gMapManager.WorldActive >= WD_45CURSEDTEMPLE_LV1 && gMapManager.WorldActive <= WD_45CURSEDTEMPLE_LV6)
    {
        if (!(Data->Map >= WD_45CURSEDTEMPLE_LV1 && Data->Map <= WD_45CURSEDTEMPLE_LV6))
        {
            g_CursedTemple->ResetCursedTemple();
            UI::Windows::Hide(mu::ui::window::INTERFACE_CURSEDTEMPLE_GAMESYSTEM);
        }
    }

    int iEtcPart = Hero->EtcPart;

    o->Angle[2] = ((float)(Data->Angle) - 1.f) * 45.f;
    if (Data->Flag == 0)
    {
        CreateTeleportEnd(o);
    }
    else
    {
        // Before the view is emptied, not after: the events name the objects
        // that are about to disappear, and their slots are reused.
        App::Control::Events::RecordViewCleared("the character teleported");
        // The helper's targets, drops and starting position belong to the view being emptied; the stop
        // requested below may never be confirmed by the server.
        MUHelper::g_MuHelper.EndSession();
        ClearItems();
        ClearCharacters(HeroKey);
        RemoveAllShopTitleExceptHero();
        if (!gMapManager.IsServerMapLoaded(Data->Map))
        {
            const int OldWorld = gMapManager.WorldActive;
            const BYTE flag = Data->Flag;

            gMapManager.WorldActive = Data->Map;
            World::MapLoad::Begin(World::MapLoad::PackOf(gMapManager.WorldActive),
                                  gMapManager.LoadWorldSteps(gMapManager.WorldActive),
                                  [o, OldWorld, flag, iEtcPart]
                                  {
                                      TeleportAfterMapLoad(o, OldWorld);
                                      TeleportIntoView(o);
                                      FinishTeleport(flag, iEtcPart);
                                  });
            return TRUE;
        }
        TeleportIntoView(o);
    }

    FinishTeleport(Data->Flag, iEtcPart);
    return TRUE;
}

// ReceiveTeleport to another map, once that map is ready.
static void TeleportAfterMapLoad(OBJECT* o, int OldWorld)
{
    if (gMapManager.WorldActive == WD_34CRYWOLF_1ST)
    {
        SocketClient->ToGameServer()->SendCrywolfInfoRequest();
    }

    if ((gMapManager.InChaosCastle(OldWorld) == true && OldWorld != gMapManager.WorldActive) ||
        gMapManager.InChaosCastle() == true)
    {
        PlayBuffer(SOUND_CHAOS_ENVIR, nullptr, true);

        UI::Windows::Hide(mu::ui::window::INTERFACE_FRIEND);

        SetCharacterClass(Hero);
        DeleteMount(&Hero->Object);
    }
    if (gMapManager.InChaosCastle() == false)
    {
        StopBuffer(SOUND_CHAOSCASTLE, true);
        StopBuffer(SOUND_CHAOS_ENVIR, true);
    }

    if (gMapManager.IsEmpireGuardian1() == false && gMapManager.IsEmpireGuardian2() == false &&
        gMapManager.IsEmpireGuardian3() == false && gMapManager.IsEmpireGuardian4() == false)
    {
        StopBuffer(SOUND_EMPIREGUARDIAN_WEATHER_RAIN, true);
        StopBuffer(SOUND_EMPIREGUARDIAN_WEATHER_FOG, true);
        StopBuffer(SOUND_EMPIREGUARDIAN_WEATHER_STORM, true);
        StopBuffer(SOUND_EMPIREGUARDIAN_INDOOR_SOUND, true);
    }

    matchEvent::CreateEventMatch(gMapManager.WorldActive);

    if (gMapManager.WorldActive == -1 || Hero->Helper.Type != MODEL_HORN_OF_DINORANT || Hero->SafeZone)
    {
        o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]);
    }
    else
    {
        if (gMapManager.WorldActive == WD_8TARKAN || gMapManager.WorldActive == WD_10HEAVEN)
            o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]) + 90.f;
        else
            o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]) + 30.f;
    }

    if (gMapManager.WorldActive >= WD_65DOPPLEGANGER1 && gMapManager.WorldActive <= WD_68DOPPLEGANGER4)
        ;
    else
    {
        wchar_t Text[256];
        mu_swprintf(Text, I18N::Game::WelcomeTo, gMapManager.GetMapName(gMapManager.WorldActive));

        UI::Chat::PostSystem(Text, mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }
}

// A teleport that empties the view: the server sends the new one once the client is ready.
static void TeleportIntoView(OBJECT* o)
{
    SocketClient->ToGameServer()->SendClientReadyAfterMapChange();

    g_dwLatestZoneMoving = GetTickCount();
    g_bWhileMovingZone = FALSE;

    LoadingWorld = 30;

    MouseUpdateTime = 0;
    MouseUpdateTimeMax = 6;

    if (gMapManager.WorldActive < WD_65DOPPLEGANGER1 || gMapManager.WorldActive > WD_68DOPPLEGANGER4)
    {
        UI::Windows::Hide(mu::ui::window::INTERFACE_DOPPELGANGER_FRAME);
    }
    if (gMapManager.WorldActive < WD_69EMPIREGUARDIAN1 || WD_72EMPIREGUARDIAN4 < gMapManager.WorldActive)
    {
        UI::Windows::Hide(mu::ui::window::INTERFACE_EMPIREGUARDIAN_TIMER);
    }

    UI::Windows::HideAll();

    CreatePetDarkSpirit_Now(Hero);
    CreateEffect(BITMAP_MAGIC + 2, o->Position, o->Angle, o->Light, 0, o);

    o->Alpha = 0.f;
    EnableEvent = 0; // USE_EVENT_ELDORADO

    SelectedItem = -1;
    SelectedNpc = -1;
    SelectedCharacter = -1;
    SelectedOperate = -1;
    Attacking = -1;
    RepairEnable = 0;
}

// The end of ReceiveTeleport, on its map.
static void FinishTeleport(BYTE flag, int iEtcPart)
{
    MUHelper::g_MuHelper.TriggerStop();

    Hero->Movement = false;
    SetPlayerStop(Hero);

    if (flag)
        UI::Hud::ShowMapName();

    CreateMyGensInfluenceGroundEffect();

    if (gMapManager.InBattleCastle() && battleCastle::IsBattleCastleStart())
    {
        Hero->EtcPart = iEtcPart;
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x1C [ReceiveTeleport(%d)]", flag);

    App::Control::Events::RecordTeleportPacket();
}

void ReceiveEquipment(std::span<const BYTE> ReceiveBuffer)
{
    auto Data = safe_cast<PRECEIVE_EQUIPMENT_EXTENDED>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    int Key = ((int)(Data->KeyH) << 8) + Data->KeyL;
    ReadEquipmentExtended(FindCharacterIndex(Key), 0, Data->Equipment);
}

void ReceiveChangePlayer(std::span<const BYTE> ReceiveBuffer)
{
    auto Data = safe_cast<PCHANGE_CHARACTER_EXTENDED>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    int Key = Data->Key;

    CHARACTER* c = &CharactersClient[FindCharacterIndex(Key)];
    OBJECT* o = &c->Object;

    int Type = ((Data->ItemGroup & 0xF) * MAX_ITEM_INDEX) | Data->ItemNumber;
    // BYTE Level = Data->Item[1] & 0xf;
    // BYTE Option = Data->Item[3] & 63;
    // BYTE ExtOption = Data->Item[4];

    g_ConsoleDebug->Write(
        MCD_RECEIVE,
        L"0x25 ReceiveChangePlayer Key(0x%04X) Item Slot(0x%02X) Group(0x%02X) Number(0x%04X) Level(0x%02X)", Data->Key,
        Data->ItemSlot, Data->ItemGroup, Data->ItemNumber, Data->ItemLevel);

    int maxClass = MAX_CLASS;

    switch (Data->ItemSlot)
    {
    case 0:
        if (Data->ItemGroup == 0xFF)
        {
            c->Weapon[0].Type = -1;
            c->Weapon[0].ExcellentFlags = 0;
        }
        else
        {
            c->Weapon[0].Type = Data::Items::ToModelSlot(Type);
            c->Weapon[0].Level = Data->ItemLevel;
            c->Weapon[0].ExcellentFlags = Data->ExcellentFlags;
        }
        break;
    case 1:
        if (Data->ItemGroup == 0xFF)
        {
            c->Weapon[1].Type = -1;
            c->Weapon[1].ExcellentFlags = 0;
            DeletePet(c);
        }
        else
        {
            c->Weapon[1].Type = Data::Items::ToModelSlot(Type);
            c->Weapon[1].Level = Data->ItemLevel;
            c->Weapon[1].ExcellentFlags = Data->ExcellentFlags;
            CreatePetDarkSpirit_Now(c);
            g_SummonSystem.RemoveEquipEffects(c);
        }
        break;
    case 2:
        if (Data->ItemGroup == 0xFF)
        {
            c->BodyPart[BODYPART_HELM].Type = static_cast<int>(MODEL_BODY_HELM) + c->SkinIndex;
            c->BodyPart[BODYPART_HELM].Level = 0;
            c->BodyPart[BODYPART_HELM].ExcellentFlags = 0;
            c->BodyPart[BODYPART_HELM].AncientDiscriminator = 0;
        }
        else
        {
            c->BodyPart[BODYPART_HELM].Type = Data::Items::ToModelSlot(Type);
            c->BodyPart[BODYPART_HELM].Level = Data->ItemLevel;
            c->BodyPart[BODYPART_HELM].ExcellentFlags = Data->ExcellentFlags;
            c->BodyPart[BODYPART_HELM].AncientDiscriminator = Data->AncientDiscriminator;
        }
        break;
    case 3:
        if (Data->ItemGroup == 0xFF)
        {
            c->BodyPart[BODYPART_ARMOR].Type = static_cast<int>(MODEL_BODY_ARMOR) + c->SkinIndex;
            c->BodyPart[BODYPART_ARMOR].Level = 0;
            c->BodyPart[BODYPART_ARMOR].ExcellentFlags = 0;
            c->BodyPart[BODYPART_ARMOR].AncientDiscriminator = 0;
        }
        else
        {
            c->BodyPart[BODYPART_ARMOR].Type = Data::Items::ToModelSlot(Type);
            c->BodyPart[BODYPART_ARMOR].Level = Data->ItemLevel;
            c->BodyPart[BODYPART_ARMOR].ExcellentFlags = Data->ExcellentFlags;
            c->BodyPart[BODYPART_ARMOR].AncientDiscriminator = Data->AncientDiscriminator;
        }
        break;
    case 4:
        if (Data->ItemGroup == 0xFF)
        {
            c->BodyPart[BODYPART_PANTS].Type = static_cast<int>(MODEL_BODY_PANTS) + c->SkinIndex;
            c->BodyPart[BODYPART_PANTS].Level = 0;
            c->BodyPart[BODYPART_PANTS].ExcellentFlags = 0;
            c->BodyPart[BODYPART_PANTS].AncientDiscriminator = 0;
        }
        else
        {
            c->BodyPart[BODYPART_PANTS].Type = Data::Items::ToModelSlot(Type);
            c->BodyPart[BODYPART_PANTS].Level = Data->ItemLevel;
            c->BodyPart[BODYPART_PANTS].ExcellentFlags = Data->ExcellentFlags;
            c->BodyPart[BODYPART_PANTS].AncientDiscriminator = Data->AncientDiscriminator;
        }
        break;
    case 5:
        if (Data->ItemGroup == 0xFF)
        {
            c->BodyPart[BODYPART_GLOVES].Type = static_cast<int>(MODEL_BODY_GLOVES) + c->SkinIndex;
            c->BodyPart[BODYPART_GLOVES].Level = 0;
            c->BodyPart[BODYPART_GLOVES].ExcellentFlags = 0;
            c->BodyPart[BODYPART_GLOVES].AncientDiscriminator = 0;
        }
        else
        {
            c->BodyPart[BODYPART_GLOVES].Type = Data::Items::ToModelSlot(Type);
            c->BodyPart[BODYPART_GLOVES].Level = Data->ItemLevel;
            c->BodyPart[BODYPART_GLOVES].ExcellentFlags = Data->ExcellentFlags;
            c->BodyPart[BODYPART_GLOVES].AncientDiscriminator = Data->AncientDiscriminator;
        }
        break;
    case 6:
        if (Data->ItemGroup == 0xFF)
        {
            c->BodyPart[BODYPART_BOOTS].Type = static_cast<int>(MODEL_BODY_BOOTS) + c->SkinIndex;
            c->BodyPart[BODYPART_BOOTS].Level = 0;
            c->BodyPart[BODYPART_BOOTS].ExcellentFlags = 0;
            c->BodyPart[BODYPART_BOOTS].AncientDiscriminator = 0;
        }
        else
        {
            c->BodyPart[BODYPART_BOOTS].Type = Data::Items::ToModelSlot(Type);
            c->BodyPart[BODYPART_BOOTS].Level = Data->ItemLevel;
            c->BodyPart[BODYPART_BOOTS].ExcellentFlags = Data->ExcellentFlags;
            c->BodyPart[BODYPART_BOOTS].AncientDiscriminator = Data->AncientDiscriminator;
        }
        break;
    case 7:
        if (Data->ItemGroup == 0xFF)
        {
            if (GameLogic::Items::IsClothWingModel(c->Wing.Type))
            {
                DeleteCloth(c, o);
            }
            c->Wing.Type = -1;
        }
        else
        {
            c->Wing.Type = Data::Items::ToModelSlot(Type);
            c->Wing.Level = 0;
            if (GameLogic::Items::IsClothWingModel(c->Wing.Type))
            {
                DeleteCloth(c, o);
            }
        }
        break;
    case 8:
        DeleteCharacterCompanions(c);
        if (Data->ItemGroup == 0xFF)
        {
            c->Helper.Type = -1;
        }
        else
        {
            c->Helper.Type = Data::Items::ToModelSlot(Type);
            c->Helper.Level = 0;
            switch (Type)
            {
            case ITEM_HELPER:
                CreateMount(MODEL_HELPER, o->Position, o);
                break;
            case ITEM_HORN_OF_UNIRIA:
                CreateMount(MODEL_UNICON, o->Position, o);
                break;
            case ITEM_HORN_OF_DINORANT:
                CreateMount(MODEL_PEGASUS, o->Position, o);
                break;
            case ITEM_DARK_HORSE_ITEM:
                CreateMount(MODEL_DARK_HORSE, o->Position, o);
                break;
            case ITEM_HORN_OF_FENRIR:
                c->Helper.ExcellentFlags = Data->ExcellentFlags;
                if (Data->ExcellentFlags == 0x01)
                {
                    CreateMount(MODEL_FENRIR_BLACK, o->Position, o);
                }
                else if (Data->ExcellentFlags == 0x02)
                {
                    CreateMount(MODEL_FENRIR_BLUE, o->Position, o);
                }
                else if (Data->ExcellentFlags == 0x04)
                {
                    CreateMount(MODEL_FENRIR_GOLD, o->Position, o);
                }
                else
                {
                    CreateMount(MODEL_FENRIR_RED, o->Position, o);
                }
                break;
            case ITEM_DEMON:
            case ITEM_SPIRIT_OF_GUARDIAN:
            {
                {
                    ThePetProcess().CreatePet(Type, c->Helper.Type, o->Position, c);
                }
            }
            break;
            case ITEM_PET_RUDOLF:
                ThePetProcess().CreatePet(Type, c->Helper.Type, o->Position, c);
                break;
            case ITEM_PET_PANDA:
                ThePetProcess().CreatePet(Type, c->Helper.Type, o->Position, c);
                break;
            case ITEM_PET_UNICORN:
                ThePetProcess().CreatePet(Type, c->Helper.Type, o->Position, c);
                break;
            case ITEM_PET_SKELETON:
                ThePetProcess().CreatePet(Type, c->Helper.Type, o->Position, c);
                break;
            }
        }
        break;
    }

    // Ancient full-set glow state (purple aura) is sent explicitly per equipment change.
    c->ExtendState = Data->IsAncientSetComplete > 0;

    ChangeChaosCastleUnit(c);

    SetCharacterScale(c);
}

void RegisterBuff(eBuffState buff, OBJECT* o, const int bufftime = 0);

void UnRegisterBuff(eBuffState buff, OBJECT* o);

void ReceiveCreatePlayerViewportExtended(std::span<const BYTE> ReceiveBuffer)
{
    auto Data = safe_cast<PCREATE_CHARACTER_EXTENDED>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    WORD Key = Data->Key;
    int CreateFlag = (Key >> 15);
    Key &= 0x7FFF;

    // if (Index != MAX_CHARACTERS_CLIENT)
    //{
    // auto BackUpGuildMarkIndex = CharactersClient[Index].GuildMarkIndex;
    // auto BackUpGuildStatus = CharactersClient[Index].GuildStatus;
    // auto BackUpGuildType = CharactersClient[Index].GuildType;
    // auto BackUpGuildRelationShip = CharactersClient[Index].GuildRelationShip;
    // auto BackUpGuildMasterKillCount = CharactersClient[Index].GuildMasterKillCount;
    // auto EtcPart = CharactersClient[Index].EtcPart;
    // BYTE BackupCtlcode = 0;
    // if (&CharactersClient[Index] == Hero)
    //{
    //     BackupCtlcode = CharactersClient[Index].CtlCode;
    // }
    // }

    CHARACTER* c = CreateCharacter(Key, MODEL_PLAYER, Data->PositionX, Data->PositionY, 0);
    memset(c->ID, 0, sizeof c->ID);
    CMultiLanguage::ConvertFromUtf8(c->ID, Data->ID, MAX_USERNAME_SIZE);
    OBJECT* o = &c->Object;
    // DeleteCloth(c, o);
    c->Class = gCharacterManager.ChangeServerClassTypeToClientClassType(Data->Class);
    c->SkinIndex = gCharacterManager.GetSkinModelIndex(c->Class);
    c->Skin = 0;
    c->AttackSpeed = Data->AttackSpeed;
    c->MagicSpeed = Data->MagicSpeed;
    c->PK = Data->RotationAndHeroState & 0xf;
    c->Object.Angle[2] = ((float)(Data->RotationAndHeroState >> 4) - 1.f) * 45.f;
    o->Kind = KIND_PLAYER;
    o->Type = MODEL_PLAYER;
    c->PositionX = Data->PositionX;
    c->PositionY = Data->PositionY;
    c->TargetX = Data->TargetX;
    c->TargetY = Data->TargetY;
    switch (Data->Flags & 0x07)
    {
    case 1:
        CreateTeleportEnd(o);
        // AddDebugText(ReceiveBuffer, Size);
        break;
    case 2:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_SIT1);
        else
            SetAction(o, PLAYER_SIT_FEMALE1);
        break;
    case 3:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_POSE1);
        else
            SetAction(o, PLAYER_POSE_FEMALE1);
        break;
    case 4:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_HEALING1);
        else
            SetAction(o, PLAYER_HEALING_FEMALE1);
        break;
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"(RCPV)ID : %ls | sX : %d | sY : %d | tX : %d | tY : %d", c->ID, c->PositionX,
                          c->PositionY, c->TargetX, c->TargetY);

    if (CreateFlag)
    {
        c->Object.Position[0] = ((c->PositionX) + 0.5f) * TERRAIN_SCALE;
        c->Object.Position[1] = ((c->PositionY) + 0.5f) * TERRAIN_SCALE;
        CreateEffect(BITMAP_MAGIC + 2, o->Position, o->Angle, o->Light, 0, o);
        c->Object.Alpha = 0.f;
    }
    else if (PathFinding2(c->PositionX, c->PositionY, Data->TargetX, Data->TargetY, &c->Path))
    {
        c->Movement = true;
    }

    if (gMapManager.InHellas())
    {
        CreateJoint(BITMAP_FLARE + 1, o->Position, o->Position, o->Angle, 8, o, 20.f);
    }

    int Index = FindCharacterIndex(Key);
    ReadEquipmentExtended(Index, Data->Flags, Data->Equipment);

    // if ((Data->Flags & 0x07) == 1)
    //{
    //     // after teleport between servers, restore some previous values.
    //     c->GuildMarkIndex = BackUpGuildMarkIndex;
    //     c->GuildStatus = BackUpGuildStatus;
    //     c->GuildType = BackUpGuildType;
    //     c->GuildRelationShip = BackUpGuildRelationShip;
    //     c->EtcPart = EtcPart;
    //     c->GuildMasterKillCount = BackUpGuildMasterKillCount;

    //    if (&CharactersClient[Index] == Hero)
    //    {
    //        c->CtlCode = BackupCtlcode;
    //    }
    //}

    if (Data->s_BuffCount > 0)
    {
        auto buffs = ReceiveBuffer.subspan(sizeof(PCREATE_CHARACTER_EXTENDED), Data->s_BuffCount);

        for (int j = 0; j < Data->s_BuffCount; ++j)
        {
            auto buff = static_cast<eBuffState>(buffs[j]);
            RegisterBuff(buff, o);
            battleCastle::SettingBattleFormation(c, buff);
            g_ConsoleDebug->Write(MCD_RECEIVE, L"ID : %ls, Buff : %d", c->ID, static_cast<int>(buff));
        }

        if (gMapManager.InBattleCastle() && battleCastle::IsBattleCastleStart())
        {
        }
    }

    App::Control::Events::RecordViewEnterKey(Key);

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x12 [ReceiveCreatePlayerViewportExtended]");
}

namespace
{
// A summon or a transformed player whose monster files are still on the way stands in; when they arrive, its own
// packet entry makes it again, where the stand-in is by then and without the appear effect. Buffs and equipment
// changes received while it waited are not replayed.
template <typename Entry, typename Handler>
void RespawnFromEntry(int key, const BYTE* packet, std::size_t offset, std::size_t length, Handler handle)
{
    std::vector<BYTE> single(packet, packet + sizeof(PWHEADER_DEFAULT_WORD));
    single.insert(single.end(), packet + offset, packet + offset + length);
    reinterpret_cast<PWHEADER_DEFAULT_WORD*>(single.data())->Value = 1;

    GameLogic::Monsters::Packs::SetRespawn(
        key,
        [single, handle](const CHARACTER& standIn) mutable
        {
            auto& entry = *reinterpret_cast<Entry*>(single.data() + sizeof(PWHEADER_DEFAULT_WORD));
            entry.KeyH &= 0x7F;
            entry.PositionX = static_cast<BYTE>(standIn.PositionX);
            entry.PositionY = static_cast<BYTE>(standIn.PositionY);
            entry.TargetX = static_cast<BYTE>(standIn.TargetX);
            entry.TargetY = static_cast<BYTE>(standIn.TargetY);
            const int direction = (static_cast<int>(std::lround(standIn.Object.Angle[2] / 45.f)) + 1) & 0x0F;
            entry.Path = static_cast<BYTE>((direction << 4) | (entry.Path & 0x0F));
            handle(single);
        });
}
} // namespace

void ReceiveCreateTransformViewport(std::span<const BYTE> ReceiveBuffer)
{
    auto Data = safe_cast<PWHEADER_DEFAULT_WORD>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    std::size_t Offset = sizeof(PWHEADER_DEFAULT_WORD);

    for (int i = 0; i < Data->Value; i++)
    {
        const auto EntryLength = Network::Viewport::TransformViewportEntryLength(ReceiveBuffer, Offset);
        if (!EntryLength)
        {
            assert(false);
            return;
        }

        // Checked above: the fixed fields and the s_BuffCount buffs of the entry are in the packet.
        auto Data2 = reinterpret_cast<PCREATE_TRANSFORM_EXTENDED*>(const_cast<BYTE*>(ReceiveBuffer.data() + Offset));

        WORD Key = ((WORD)(Data2->KeyH) << 8) + Data2->KeyL;
        int CreateFlag = (Key >> 15);
        Key &= 0x7FFF;

        wchar_t characterName[MAX_USERNAME_SIZE + 1]{};
        CMultiLanguage::ConvertFromUtf8(characterName, Data2->ID, MAX_USERNAME_SIZE);

        CHARACTER* pCha;
        int iIndex = FindCharacterIndex(Key);
        pCha = &CharactersClient[iIndex];

        short sBackUpGuildMarkIndex = -1;
        BYTE byBackUpGuildStatus = 0;
        BYTE byBackUpGuildType = 0;
        BYTE byBackUpGuildRelationShip = 0;
        BYTE byBackUpGuildMasterKillCount = 0;
        BYTE byEtcPart = 0;
        BYTE byBackupCtlcode = 0;

        if (iIndex != MAX_CHARACTERS_CLIENT)
        {
            sBackUpGuildMarkIndex = pCha->GuildMarkIndex;
            byBackUpGuildStatus = pCha->GuildStatus;
            byBackUpGuildType = pCha->GuildType;
            byBackUpGuildRelationShip = pCha->GuildRelationShip;
            byBackUpGuildMasterKillCount = pCha->GuildMasterKillCount;
            byEtcPart = pCha->EtcPart;
            byBackupCtlcode = pCha->CtlCode;
        }

        if (FindText(characterName, L"webzen") == false)
        {
            auto Class = gCharacterManager.ChangeServerClassTypeToClientClassType(Data2->Class);

            auto Type = (EMonsterType)(((WORD)(Data2->TypeH) << 8) + Data2->TypeL);

            CHARACTER* c = nullptr;
            {
                // The monster data's state playerTransformed (Q-MN38d).
                const World::Monsters::PlayerTransformScope transformed;
                c = CreateMonster(Type, Data2->PositionX, Data2->PositionY, Key);
            }
            OBJECT* o = &c->Object;

            if (Type == MONSTER_JACK_OLANTERN)
            {
                DeleteCloth(c, o);
            }

            if (Type == MONSTER_MU_ALLIES || Type == MONSTER_ILLUSION_SORCERER)
            {
                DeleteCloth(c, o);
            }

            DeleteCloth(c, o);

            c->GuildMarkIndex = sBackUpGuildMarkIndex;
            c->GuildStatus = byBackUpGuildStatus;
            c->GuildType = byBackUpGuildType;
            c->GuildRelationShip = byBackUpGuildRelationShip;
            c->GuildMasterKillCount = byBackUpGuildMasterKillCount;
            c->EtcPart = byEtcPart;
            c->CtlCode = byBackupCtlcode;
            c->Class = Class;
            c->SkinIndex = gCharacterManager.GetSkinModelIndex(c->Class);
            c->PK = Data2->Path & 0xf;
            o->Kind = KIND_PLAYER;
            c->Change = true;

            ReadEquipmentExtended(Key, Data2->Flags, Data2->Equipment, c);

            for (int j = 0; j < Data2->s_BuffCount; ++j)
            {
                RegisterBuff(static_cast<eBuffState>(Data2->s_BuffEffectState[j]), o);
                battleCastle::SettingBattleFormation(c, static_cast<eBuffState>(Data2->s_BuffEffectState[j]));

                g_ConsoleDebug->Write(MCD_RECEIVE, L"ID : %ls, Buff : %d", c->ID,
                                      static_cast<int>(Data2->s_BuffEffectState[j]));
            }

            c->PositionX = Data2->PositionX;
            c->PositionY = Data2->PositionY;
            c->TargetX = Data2->PositionX;
            c->TargetY = Data2->PositionY;
            c->Object.Angle[2] = ((float)(Data2->Path >> 4) - 1.f) * 45.f;

            if (CreateFlag)
            {
                c->Object.Position[0] = ((c->PositionX) + 0.5f) * TERRAIN_SCALE;
                c->Object.Position[1] = ((c->PositionY) + 0.5f) * TERRAIN_SCALE;
                c->Object.Alpha = 0.f;
                CreateEffect(MODEL_MAGIC_CIRCLE1, o->Position, o->Angle, o->Light, 0, o);
                CreateParticle(BITMAP_LIGHTNING + 1, o->Position, o->Angle, o->Light, 2, 1.f, o);
            }
            else if (PathFinding2((c->PositionX), (c->PositionY), Data2->TargetX, Data2->TargetY, &c->Path))
            {
                c->Movement = true;
            }

            memset(c->ID, 0, sizeof c->ID);
            CMultiLanguage::ConvertFromUtf8(c->ID, Data2->ID, MAX_USERNAME_SIZE);

            RespawnFromEntry<PCREATE_TRANSFORM_EXTENDED>(Key, ReceiveBuffer.data(), Offset, *EntryLength,
                                                         [](const std::vector<BYTE>& packet)
                                                         { ReceiveCreateTransformViewport(packet); });
        }

        Offset += *EntryLength;
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x45 [ReceiveCreateTransformViewport(%d)]", Data->Value);
}

void ReceiveCreateMonsterViewport(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPWHEADER_DEFAULT_WORD)ReceiveBuffer;
    int Offset = sizeof(PWHEADER_DEFAULT_WORD);
    for (int i = 0; i < Data->Value; i++)
    {
        auto Data2 = (LPPCREATE_MONSTER)(ReceiveBuffer + Offset);
        WORD Key = ((WORD)(Data2->KeyH) << 8) + Data2->KeyL;

        BYTE bMyMob = (Data2->TypeH) & 0x80;
        BYTE byBuildTime = (Data2->TypeH & 0x70) >> 4;
        auto Type = (EMonsterType)(((WORD)(Data2->TypeH & 0x03) << 8) + Data2->TypeL);

        if (Type != 106)
            int a = 0;

        int CreateFlag = (Key >> 15);
        int TeleportFlag = (Data2->KeyH & 0x40) >> 6;

        Key &= 0x7FFF;
        CHARACTER* c = CreateMonster(Type, Data2->PositionX, Data2->PositionY, Key);

        g_ConsoleDebug->Write(MCD_RECEIVE, L"0x13 [ReceiveCreateMonsterViewport(Type : %d | Key : %d)]", Type, Key);

        if (c == nullptr)
            break;

        OBJECT* o = &c->Object;
        if (IsMonster(c))
        {
            MUHelper::g_MuHelper.AddTarget(Key, false);
        }

        App::Control::Events::RecordViewEnterKey(Key);

        for (int j = 0; j < Data2->s_BuffCount; ++j)
        {
            RegisterBuff(static_cast<eBuffState>(Data2->s_BuffEffectState[j]), o);

            g_ConsoleDebug->Write(MCD_RECEIVE, L"ID : %ls, Buff : %d", c->ID,
                                  static_cast<int>(Data2->s_BuffEffectState[j]));
        }

        // CreateMonster keeps the server's tile: the facing by tile is the
        // server's.
        c->Object.Angle[2] =
            GameLogic::Monsters::Facing::AngleOnArrival(*c, Data2->Path >> 4, World::Monsters::GetSpawnWorld());

        c->m_byFriend = bMyMob;
        o->m_byBuildTime = byBuildTime;

        // A castle gate shows what its buff says (Q-MN38c).
        if (gMapManager.InBattleCastle())
        {
            if (const std::optional<battleCastle::GateLooks> gate = battleCastle::GateLooksOf(*c))
                battleCastle::ShowGateOnArrival(*c, *gate, Data2->PositionX, Data2->PositionY, false);
        }
        // How it comes in, from its entry (Q-MN38c).
        if (CreateFlag)
            GameLogic::Monsters::Setup::Appear(*c, World::Monsters::GetSpawnWorld());
        else if (TeleportFlag)
            GameLogic::Monsters::Setup::Teleport(*c, World::Monsters::GetSpawnWorld());

        int iDefaultWall = TW_CHARACTER;

        if (gMapManager.WorldActive >= WD_65DOPPLEGANGER1 && gMapManager.WorldActive <= WD_68DOPPLEGANGER4 &&
            Key != HeroKey)
        {
            iDefaultWall = TW_NOMOVE;
        }

        else if (PathFinding2(c->PositionX, c->PositionY, Data2->TargetX, Data2->TargetY, &c->Path, 0.0f, iDefaultWall))
        {
            c->Movement = true;
        }
        else
        {
            c->Movement = false;
        }

        Offset += (sizeof(PCREATE_MONSTER) - (sizeof(BYTE) * (MAX_BUFF_SLOT_INDEX - Data2->s_BuffCount)));
    }
}

void ReceiveCreateSummonViewport(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPWHEADER_DEFAULT_WORD)ReceiveBuffer;
    int Offset = sizeof(PWHEADER_DEFAULT_WORD);
    for (int i = 0; i < Data->Value; i++)
    {
        auto Data2 = (LPPCREATE_SUMMON)(ReceiveBuffer + Offset);
        WORD Key = ((WORD)(Data2->KeyH) << 8) + Data2->KeyL;
        auto Type = (EMonsterType)(((WORD)(Data2->TypeH) << 8) + Data2->TypeL);
        int CreateFlag = (Key >> 15);
        Key &= 0x7FFF;

        CHARACTER* c;

        if (Type >= MONSTER_GATE_TO_KALIMA_1 && Type <= MONSTER_GATE_TO_KALIMA_7)
        {
            c = CreateHellGate(Data2->ID, Key, Type, Data2->PositionX, Data2->PositionY, CreateFlag);
        }
        else
        {
            c = CreateMonster(Type, Data2->PositionX, Data2->PositionY, Key);
        }

        if (c == nullptr)
            break;

        OBJECT* o = &c->Object;

        for (int j = 0; j < Data2->s_BuffCount; ++j)
        {
            RegisterBuff(static_cast<eBuffState>(Data2->s_BuffEffectState[j]), o);
        }

        c->Object.Angle[2] = ((float)(Data2->Path >> 4) - 1.f) * 45.f;
        c->PositionX = Data2->PositionX;
        c->PositionY = Data2->PositionY;
        c->TargetX = Data2->PositionX;
        c->TargetY = Data2->PositionY;
        o->Kind = KIND_PLAYER;
        c->PK = Data2->Path & 0xf;

        if (c->PK >= PVP_MURDERER2)
            c->Level = 1;

        if (Type < 152 || Type > 158)
        {
            wchar_t Temp[100]{};
            CMultiLanguage::ConvertFromUtf8(Temp, Data2->ID, MAX_USERNAME_SIZE);

            // The localized text carries both placeholders, so a language can order the
            // monster and its owner the way its grammar needs, with its own separator.
            // _TRUNCATE: swprintf_s would abort the MSVC client on a long name.
            wchar_t OwnedName[MAX_MONSTER_NAME + 1]{};
            _snwprintf_s(OwnedName, std::size(OwnedName), _TRUNCATE, I18N::Game::SummonedMonsterOwner, c->ID, Temp);
            wcscpy(c->ID, OwnedName);

            CMultiLanguage::ConvertFromUtf8(c->OwnerID, Data2->ID, MAX_USERNAME_SIZE);
            c->OwnerID[MAX_USERNAME_SIZE] = 0;
        }

        if (CreateFlag)
        {
            // How it comes in, from its entry (Q-MN38c): the Kalima gates'
            // thunder, frame and sound too.
            GameLogic::Monsters::Setup::Appear(*c, World::Monsters::GetSpawnWorld());
            CreateEffect(MODEL_MAGIC_CIRCLE1, o->Position, o->Angle, o->Light, 0, o);
            CreateParticle(BITMAP_LIGHTNING + 1, o->Position, o->Angle, o->Light, 2, 1.f, o);
        }
        else if (PathFinding2(c->PositionX, c->PositionY, Data2->TargetX, Data2->TargetY, &c->Path))
        {
            c->Movement = true;
        }

        const std::size_t entryLength =
            sizeof(PCREATE_SUMMON) - (sizeof(BYTE) * (MAX_BUFF_SLOT_INDEX - Data2->s_BuffCount));
        RespawnFromEntry<PCREATE_SUMMON>(Key, ReceiveBuffer, Offset, entryLength, [](const std::vector<BYTE>& packet)
                                         { ReceiveCreateSummonViewport(packet.data()); });
        Offset += static_cast<int>(entryLength);
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x1F [ReceiveCreateSummonViewport(%d)]", Data->Value);
}

void ReceiveDeleteCharacterViewport(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    int Offset = sizeof(PHEADER_DEFAULT);
    for (int i = 0; i < Data->Value; i++)
    {
        auto Data2 = (LPPDELETE_CHARACTER)(ReceiveBuffer + Offset);

        if (Switch_Info != nullptr)
        {
            WORD Key = ((WORD)(Data2->KeyH) << 8) + Data2->KeyL;
            if (Key == FIRST_CROWN_SWITCH_NUMBER)
            {
                Switch_Info[0].Reset();
            }
            else
            {
                Switch_Info[1].Reset();
            }
        }

        int Key = ((int)(Data2->KeyH) << 8) + Data2->KeyL;
        int DeleteFlag = (Key >> 15);

        Key &= 0x7FFF;

        int iIndex = UI::Shop::BrowsedShopCharacterIndex();
        if (iIndex >= 0 && iIndex < MAX_CHARACTERS_CLIENT)
        {
            CHARACTER* pCha = &CharactersClient[iIndex];
            if (pCha && pCha->Key == Key)
            {
                UI::Windows::Hide(mu::ui::window::INTERFACE_PURCHASESHOP_INVENTORY);
            }
        }

        iIndex = FindCharacterIndex(Key);
        CHARACTER* pCha = &CharactersClient[iIndex];

        int buffSize = g_CharacterBuffSize((&pCha->Object));

        for (int k = 0; k < buffSize; k++)
        {
            UnRegisterBuff(g_CharacterBuff((&pCha->Object), k), &pCha->Object);
        }

        App::Control::Events::RecordViewLeaveKey(Key);

        DeleteCharacter(Key);
        CHARACTER* pPlayer = FindCharacterTagShopTitle(Key);
        if (pPlayer)
        {
            RemoveShopTitle(pPlayer);
        }

        Offset += sizeof(PDELETE_CHARACTER);
    }
}
int AttackPlayer = 0;
static bool SuppressOptionalPresentation = false;

void ReceiveDamage(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_DAMAGE)ReceiveBuffer;
    int Damage = ((int)(Data->DamageH) << 8) + Data->DamageL;
    if (CharacterAttribute->Life >= Damage)
        CharacterAttribute->Life -= Damage;
    else
        CharacterAttribute->Life = 0;

    int ShieldDamage = ((int)(Data->ShieldDamageH) << 8) + Data->ShieldDamageL;
    if (CharacterAttribute->Shield >= ShieldDamage)
        CharacterAttribute->Shield = ShieldDamage;
    else
        CharacterAttribute->Shield = 0;

    App::Control::Events::RecordAttackDamage(AttackPlayer, HeroKey, Damage, ShieldDamage, 0);
}

void ReceiveAttackDamageCastle(CHARACTER* c, OBJECT* o, const bool success, const int key, const int damage,
                               const int shieldDamage, const int damageType, const bool bRepeatedly,
                               const bool bEndRepeatedly, const bool bDoubleEnable, const bool bComboEnable)
{
    vec3_t Light;
    int accumDamage = shieldDamage + damage;
    int rstDamage = -1;
    float rstScale = 0.8f;
    Vector(0.5f, 0.5f, 0.5f, Light);
    if (accumDamage > 0)
    {
        rstDamage = -2;
        if (accumDamage > 0 && accumDamage < 1000)
        {
            Vector(1.f, 0.f, 0.f, Light);
        }
        else if (accumDamage >= 1000 && accumDamage < 3000)
        {
            Vector(0.95f, 0.7f, 0.15f, Light);
        }
        else if (accumDamage >= 3000)
        {
            Vector(0.95f, 0.7f, 0.15f, Light);
            rstScale = 1.5f;
        }
    }
    else
    {
        if (key == HeroKey)
        {
            Vector(1.f, 1.f, 1.f, Light);
        }
        else
        {
            Vector(0.5f, 0.5f, 0.5f, Light);
        }
    }

    if (success)
    {
        SetPlayerShock(c, damage);
        Vector(1.f, 0.f, 0.f, Light);
        if (key == HeroKey)
        {
            if (damage >= CharacterAttribute->Life)
                CharacterAttribute->Life = 0;
            else
                CharacterAttribute->Life -= damage;

            if (shieldDamage >= CharacterAttribute->Shield)
                CharacterAttribute->Shield = 0;
            else
                CharacterAttribute->Shield -= shieldDamage;
        }

        CreatePoint(o->Position, rstDamage, Light, rstScale);
    }
    else
    {
        if (key == HeroKey)
        {
            if (damage >= CharacterAttribute->Life)
                CharacterAttribute->Life = 0;
            else
                CharacterAttribute->Life -= damage;

            if (shieldDamage >= CharacterAttribute->Shield)
                CharacterAttribute->Shield = 0;
            else
                CharacterAttribute->Shield -= shieldDamage;

            if (g_isCharacterBuff(o, eBuff_WizDefense) && o->Type == MODEL_PLAYER)
            {
                CHARACTER* cm = &CharactersClient[AttackPlayer];
                OBJECT* om = &cm->Object;
                float fAngle = CreateAngle2D(om->Position, o->Position);
                if (fabs(fAngle - om->Angle[2]) < 10.f)
                {
                    vec3_t Angle = {0.0f, 0.0f, fAngle + 180.f};
                    CreateEffect(MODEL_MAGIC_CAPSULE2, o->Position, Angle, o->Light, 0, o);
                }
            }
#ifdef _PVP_ADD_MOVE_SCROLL
            if (Damage > 0)
                g_MurdererMove.CancelMove();
#endif // _PVP_ADD_MOVE_SCROLL
        }
        else
        {
            if (c->MonsterIndex != MONSTER_ILLUSION_OF_KUNDUN_7 && (Random::Rand() % 2 == 0))
            {
                SetPlayerShock(c, damage);
            }
        }

        if (damageType == 4)
        {
            Vector(1.f, 0.f, 1.f, Light);
        }

        CreatePoint(o->Position, rstDamage, Light, rstScale);
    }

    c->Hit = damage;
}

void ReceiveAttackDamage(CHARACTER* c, OBJECT* o, const bool success, const int key, const int damage,
                         const int shieldDamage, const int damageType, const bool bRepeatedly,
                         const bool bEndRepeatedly, const bool bDoubleEnable, const bool bComboEnable)
{
    vec3_t Light;
    if (success)
    {
        SetPlayerShock(c, damage);
        Vector(1.f, 0.f, 0.f, Light);

        if (!SuppressOptionalPresentation)
            CreatePoint(o->Position, damage, Light);

        if (shieldDamage > 0)
        {
            vec3_t nPosShieldDamage;
            Vector(0.8f, 1.f, 0.f, Light);
            nPosShieldDamage[0] = o->Position[0];
            nPosShieldDamage[1] = o->Position[1];
            nPosShieldDamage[2] = o->Position[2] + 25.f;
            if (!SuppressOptionalPresentation)
                CreatePoint(nPosShieldDamage, shieldDamage, Light);
        }

        if (key == HeroKey)
        {
            if (damage >= CharacterAttribute->Life)
                CharacterAttribute->Life = 0;
            else
                CharacterAttribute->Life -= damage;

            if (shieldDamage >= CharacterAttribute->Shield)
                CharacterAttribute->Shield = 0;
            else
                CharacterAttribute->Shield -= shieldDamage;
        }
    }
    else
    {
        if (key == HeroKey)
        {
            if (damage >= CharacterAttribute->Life)
                CharacterAttribute->Life = 0;
            else
                CharacterAttribute->Life -= damage;

            if (shieldDamage >= CharacterAttribute->Shield)
                CharacterAttribute->Shield = 0;
            else
                CharacterAttribute->Shield -= shieldDamage;

            if (g_isCharacterBuff(o, eBuff_WizDefense) && o->Type == MODEL_PLAYER)
            {
                CHARACTER* cm = &CharactersClient[AttackPlayer];
                OBJECT* om = &cm->Object;
                float fAngle = CreateAngle2D(om->Position, o->Position);
                if (fabs(fAngle - om->Angle[2]) < 10.f)
                {
                    vec3_t Angle = {0.0f, 0.0f, fAngle + 180.f};
                    CreateEffect(MODEL_MAGIC_CAPSULE2, o->Position, Angle, o->Light, 0, o);
                }
            }
        }
        else
        {
            if (c->MonsterIndex != MONSTER_ILLUSION_OF_KUNDUN_7 && (Random::Rand() % 2 == 0))
            {
                SetPlayerShock(c, damage);
            }
        }
        float scale = 15.f;
        if (damage == 0)
        {
            if (key == HeroKey)
            {
                Vector(1.f, 1.f, 1.f, Light);
            }
            else
            {
                Vector(0.5f, 0.5f, 0.5f, Light);
            }
        }
        else
        {
            switch (damageType)
            {
            case 0: //	DT_NONE
                if (key == HeroKey)
                {
                    Vector(1.f, 0.f, 0.f, Light);
                }
                else
                {
                    Vector(1.f, 0.6f, 0.f, Light);
                }
                break;
            case 1: //	DT_PERFECT
                scale = 50.f;
                Vector(0.0f, 1.f, 1.f, Light);
                break;
            case 2: //	DT_EXCELLENT
                scale = 50.f;
                Vector(0.f, 1.f, 0.6f, Light);
                break;
            case 3: //	DT_CRITICAL
                scale = 50.f;
                Vector(0.f, 0.6f, 1.f, Light);
                break;
            case 4: //	DT_MIRROR
                Vector(1.f, 0.f, 1.f, Light);
                break;
            case 5: //	DT_POSION
                Vector(0.f, 1.f, 0.f, Light);
                break;
            case 6: //	DT_DOT
                Vector(0.7f, 0.4f, 1.0f, Light);
                break;
            default:
                Vector(1.f, 1.f, 1.f, Light);
                break;
            }

            if (bComboEnable)
            {
                scale = 50.f;
            }
        }

        if (bRepeatedly || bEndRepeatedly)
        {
            g_CMonkSystem.SetRepeatedly(damage, damageType, bDoubleEnable, bEndRepeatedly);
            if (bEndRepeatedly)
            {
                g_CMonkSystem.CreateRepeatedDamagePoints(key, o);
            }
        }
        else if (damage == 0 && !SuppressOptionalPresentation)
            CreatePoint(o->Position, -1, Light);
        else if (!SuppressOptionalPresentation)
        {
            if (bComboEnable)
            {
                vec3_t Position, Light2;
                VectorCopy(o->Position, Position);
                Vector(Light[0] - 0.4f, Light[1] - 0.4f, Light[2] - 0.4f, Light2);
                CreatePoint(Position, damage, Light2, scale);
                Position[2] += 10.f;
                Vector(Light[0] - 0.2f, Light[1] - 0.2f, Light[2] - 0.2f, Light2);
                CreatePoint(Position, damage, Light2, scale + 5.f);
                Position[2] += 10.f;
                CreatePoint(Position, damage, Light, scale + 10.f);
            }
            else if (bDoubleEnable) //  Double Damage
            {
                vec3_t Position, Light2;
                VectorCopy(o->Position, Position);
                Vector(Light[0] - 0.4f, Light[1] - 0.4f, Light[2] - 0.4f, Light2);
                CreatePoint(Position, damage, Light2, scale);
                Position[2] += 10.f;
                Vector(Light[0] - 0.2f, Light[1] - 0.2f, Light[2] - 0.2f, Light2);
                CreatePoint(Position, damage, Light2, scale + 5.f);
            }

            CreatePoint(o->Position, damage, Light, scale);
        }

        if (shieldDamage > 0 && !SuppressOptionalPresentation)
        {
            vec3_t nPosShieldDamage;
            Vector(0.8f, 1.f, 0.f, Light);
            nPosShieldDamage[0] = o->Position[0];
            nPosShieldDamage[1] = o->Position[1];
            nPosShieldDamage[2] = o->Position[2] + 25.f;
            CreatePoint(nPosShieldDamage, shieldDamage, Light);
        }
    }
    c->Hit = damage;

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x15 [ReceiveAttackDamage(%d %d)]", AttackPlayer, damage);
}

void ReceiveAttackDamageExtended(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_ATTACK_EXTENDED)ReceiveBuffer;

    int Key = Data->TargetId;
    int Success = (Key >> 15);
    Key &= 0x7FFF;

    int Index = FindCharacterIndex(Key);
    CHARACTER* c = &CharactersClient[Index];
    OBJECT* o = &c->Object;

    auto Damage = Data->HealthDamage;
    // DamageType
    int DamageType = (Data->DamageType) & 0x0f;
    bool bRepeatedly = (Data->DamageType >> 4) & 0x01;
    bool bEndRepeatedly = (Data->DamageType >> 5) & 0x01;
    bool bDoubleEnable = (Data->DamageType >> 6) & 0x01;
    bool bComboEnable = (Data->DamageType >> 7) & 0x01;
    auto ShieldDamage = Data->ShieldDamage;

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x15 [ReceiveAttackDamageExtended(%d %d)]", AttackPlayer, Damage);
    // The key is the monster receiving damage, not its attacker.
    if (IsMonster(c))
    {
        MUHelper::g_MuHelper.AddTarget(Key, false);
    }

    if (Data->HealthStatus == 0xFF)
    {
        c->HealthStatus = -1;
    }
    else if (Data->HealthStatus == 0)
    {
        c->HealthStatus = 0;
    }
    else
    {
        c->HealthStatus = static_cast<float>(Data->HealthStatus) / 250.f;
    }

    if (Data->ShieldStatus == 0xFF)
    {
        c->ShieldStatus = -1;
    }
    else if (Data->ShieldStatus == 0)
    {
        c->ShieldStatus = 0;
    }
    else
    {
        c->ShieldStatus = static_cast<float>(Data->HealthStatus) / 250.f;
    }

    if (gMapManager.InChaosCastle())
    {
        ReceiveAttackDamageCastle(c, o, Success, Key, Damage, ShieldDamage, DamageType, bRepeatedly, bEndRepeatedly,
                                  bDoubleEnable, bComboEnable);
    }
    else
    {
        ReceiveAttackDamage(c, o, Success, Key, Damage, ShieldDamage, DamageType, bRepeatedly, bEndRepeatedly,
                            bDoubleEnable, bComboEnable);
    }

    App::Control::Events::RecordAttackDamage(AttackPlayer, Key, Damage, ShieldDamage, DamageType);
}

namespace
{
constexpr int NoActionTargetKey = 0;

void StartReceivedAttack(CHARACTER* character, int targetIndex)
{
    // A monster's attack data may pick the animation from the stored player skill.
    SetPlayerAttack(character);
    character->Skill = 0;
    character->AttackTime = 1;
    character->LastAttackEffectTime = -1;
    character->Object.AnimationFrame = 0;
    const bool targetFound = targetIndex != MAX_CHARACTERS_CLIENT;
    character->TargetCharacter = targetFound ? static_cast<short>(targetIndex) : -1;
    character->ReceivedAttackTargetUnknown = !targetFound;
}
} // namespace

void ReceiveAction(const BYTE* ReceiveBuffer, int Size)
{
    auto Data = (LPPRECEIVE_ACTION)ReceiveBuffer;
    int Key = ((int)(Data->KeyH) << 8) + Data->KeyL;

    int Index = FindCharacterIndex(Key);
    CHARACTER* c = &CharactersClient[Index];
    OBJECT* o = &c->Object;

    int iTargetKey, iTargetIndex;

    iTargetKey = ((int)(Data->TargetKeyH) << 8) + Data->TargetKeyL;
    // OpenMU sends 0 for an animation without a target; local characters can use key 0 too.
    iTargetIndex = iTargetKey != NoActionTargetKey ? FindCharacterIndex(iTargetKey) : MAX_CHARACTERS_CLIENT;

    if (!c->SafeZone && c->Helper.Type == MODEL_DARK_HORSE_ITEM)
    {
        // on a Dark Horse, don't show

        return;
    }
    // if(c->Helper.Type == MODEL_HELPER+37) return;

    const float angle = ((float)(Data->Angle) - 1.f) * 45.f;
    // Standing, another character turns toward the new direction with its feet stepping around; any other action
    // (an attack, a skill) faces it at once.
    const bool standing = Data->Action == AT_STAND1 || Data->Action == AT_STAND2;
    if (!standing || c == Hero)
    {
        c->Object.Angle[2] = angle;
    }
    c->Movement = false;

    c->Object.Position[0] = c->TargetX * TERRAIN_SCALE + TERRAIN_SCALE * 0.5f;
    c->Object.Position[1] = c->TargetY * TERRAIN_SCALE + TERRAIN_SCALE * 0.5f;
    Engine::Characters::ForgetFlightPivotShift(c);
    switch (Data->Action)
    {
    case AT_STAND1:
    case AT_STAND2:
        SetPlayerStop(c);
        if (c != Hero)
        {
            StartStandingTurn(c, angle);
        }
        break;
    case AT_ATTACK1:
    case AT_ATTACK2:
        StartReceivedAttack(c, iTargetIndex);
        if (IsMonster(c))
        {
            MUHelper::g_MuHelper.AddTarget(Key, iTargetKey == HeroKey);
        }

        AttackPlayer = Index;
        break;
    case AT_SKILL_BLOCKING:
        SetAction(o, PLAYER_DEFENSE1);
        PlayBuffer(SOUND_SKILL_DEFENSE);
        break;
    case AT_SIT1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(&c->Object, PLAYER_SIT1);
        else
            SetAction(&c->Object, PLAYER_SIT_FEMALE1);
        break;
    case AT_POSE1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(&c->Object, PLAYER_POSE1);
        else
            SetAction(&c->Object, PLAYER_POSE_FEMALE1);
        break;
    case AT_HEALING1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(&c->Object, PLAYER_HEALING1);
        else
            SetAction(&c->Object, PLAYER_HEALING_FEMALE1);
        break;
    case AT_GREETING1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_GREETING1);
        else
            SetAction(o, PLAYER_GREETING_FEMALE1);
        break;
    case AT_GOODBYE1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_GOODBYE1);
        else
            SetAction(o, PLAYER_GOODBYE_FEMALE1);
        break;
    case AT_CLAP1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_CLAP1);
        else
            SetAction(o, PLAYER_CLAP_FEMALE1);
        break;
    case AT_GESTURE1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_GESTURE1);
        else
            SetAction(o, PLAYER_GESTURE_FEMALE1);
        break;
    case AT_DIRECTION1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_DIRECTION1);
        else
            SetAction(o, PLAYER_DIRECTION_FEMALE1);
        break;
    case AT_UNKNOWN1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_UNKNOWN1);
        else
            SetAction(o, PLAYER_UNKNOWN_FEMALE1);
        break;
    case AT_CRY1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_CRY1);
        else
            SetAction(o, PLAYER_CRY_FEMALE1);
        break;
    case AT_AWKWARD1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_AWKWARD1);
        else
            SetAction(o, PLAYER_AWKWARD_FEMALE1);
        break;
    case AT_SEE1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_SEE1);
        else
            SetAction(o, PLAYER_SEE_FEMALE1);
        break;
    case AT_CHEER1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_CHEER1);
        else
            SetAction(o, PLAYER_CHEER_FEMALE1);
        break;
    case AT_WIN1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_WIN1);
        else
            SetAction(o, PLAYER_WIN_FEMALE1);
        break;
    case AT_SMILE1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_SMILE1);
        else
            SetAction(o, PLAYER_SMILE_FEMALE1);
        break;
    case AT_SLEEP1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_SLEEP1);
        else
            SetAction(o, PLAYER_SLEEP_FEMALE1);
        break;
    case AT_COLD1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_COLD1);
        else
            SetAction(o, PLAYER_COLD_FEMALE1);
        break;
    case AT_AGAIN1:
        if (!gCharacterManager.IsFemale(c->Class))
            SetAction(o, PLAYER_AGAIN1);
        else
            SetAction(o, PLAYER_AGAIN_FEMALE1);
        break;
    case AT_RESPECT1:
        SetAction(o, PLAYER_RESPECT1);
        break;
    case AT_SALUTE1:
        SetAction(o, PLAYER_SALUTE1);
        break;
    case AT_RUSH1:
        SetAction(o, PLAYER_RUSH1);
        break;
    case AT_SCISSORS:
        SetAction(o, PLAYER_SCISSORS);
        break;
    case AT_ROCK:
        SetAction(o, PLAYER_ROCK);
        break;
    case AT_PAPER:
        SetAction(o, PLAYER_PAPER);
        break;
    case AT_HUSTLE:
        SetAction(o, PLAYER_HUSTLE);
        break;
    case AT_POINT_DANCE:
        SetAction(o, PLAYER_POINT_DANCE);
        break;
    case AT_DAMAGE1:
        SetAction(&c->Object, MONSTER01_SHOCK);
        break;
    case AT_PROVOCATION:
        SetAction(o, PLAYER_PROVOCATION);
        break;
    case AT_LOOK_AROUND:
        SetAction(o, PLAYER_LOOK_AROUND);
        break;
    case AT_CHEERS:
        SetAction(o, PLAYER_CHEERS);
        break;
    case AT_JACK1:
        SetAction(o, PLAYER_JACK_1);
        o->m_iAnimation = 0;
        break;
    case AT_JACK2:
        SetAction(o, PLAYER_JACK_2);
        o->m_iAnimation = 0;
        break;
    case AT_SANTA1_1:
    case AT_SANTA1_2:
    case AT_SANTA1_3:
    {
        SetAction(o, PLAYER_SANTA_1);
        int i = Data->Action % AT_SANTA1_1;
        g_XmasEvent->CreateXmasEventEffect(c, o, i);
        o->m_iAnimation = 0;
        PlayBuffer(static_cast<ESound>(SOUND_XMAS_JUMP_SANTA + i));
    }
    break;
    case AT_SANTA2_1:
    case AT_SANTA2_2:
    case AT_SANTA2_3:
    {
        SetAction(o, PLAYER_SANTA_2);
        int i = Data->Action % AT_SANTA2_1;
        g_XmasEvent->CreateXmasEventEffect(c, o, i);
        o->m_iAnimation = 0;
        PlayBuffer(SOUND_XMAS_TURN);
    }
    break;
    case AT_RAGEBUFF_1:
    {
        SetAction(o, PLAYER_SKILL_ATT_UP_OURFORCES);
        PlayBuffer(SOUND_RAGESKILL_BUFF_1);
    }
    break;
    case AT_RAGEBUFF_2:
    {
        SetAction(o, PLAYER_SKILL_HP_UP_OURFORCES);
        PlayBuffer(SOUND_RAGESKILL_BUFF_2);
    }
    break;
    default:
        SetAction(&c->Object, Data->Action);
        break;
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x18 [ReceiveAction(%d)]", Data->Angle);
}

namespace
{
// Names each value of the buff the client can't use in MuError.log, once per id (buffs design B23).
void LogUnknownSentValues(const GameLogic::Buffs::ExtendedBuffStatus& status, eBuffState buff,
                          GameLogic::Buffs::ServerBuffValues& values)
{
    for (const GameLogic::Buffs::UnknownSentValue& unknown : status.unknown)
    {
        if (!values.NoteUnknownId(unknown.id))
        {
            continue;
        }
        const std::wstring id = Data::Buffs::FormatOpenMuId(unknown.id);
        if (unknown.knownAttribute)
        {
            g_ErrorReport.Write(L"Buff %d: the server sent a value of attribute %ls of kind %d, which the client "
                                L"doesn't know.\r\n",
                                static_cast<int>(buff), id.c_str(), static_cast<int>(unknown.kind));
        }
        else
        {
            g_ErrorReport.Write(
                L"Buff %d: the server sent a value of attribute %ls, which the client doesn't know.\r\n",
                static_cast<int>(buff), id.c_str());
        }
    }
}

// The time and the values OpenMU sends with the extended C1 07 for a buff on the hero (buffs design B22 to B25): the
// time wins (0 means the server sends none for the buff), the values replace those of an earlier activation.
void ApplyExtendedBuffStatus(std::span<const BYTE> packet, const CHARACTER* c, eBuffState buff)
{
    if (c != Hero)
    {
        return;
    }
    std::optional<GameLogic::Buffs::ExtendedBuffStatus> status = GameLogic::Buffs::ReadExtendedBuffStatus(packet);
    if (!status.has_value())
    {
        return;
    }

    GameLogic::Buffs::ServerBuffValues& values = GameLogic::Buffs::HeroServerBuffValues();
    LogUnknownSentValues(*status, buff, values);

    TheBuffTimeControl().SetSentTime(buff, status->seconds);
    values.Set(static_cast<int>(buff), std::move(status->values));
    CharacterMachine->CalculateAll();
}
} // namespace

void ReceiveSkillStatus(std::span<const BYTE> ReceiveBuffer)
{
    if (ReceiveBuffer.size() < sizeof(PMSG_VIEWSKILLSTATE))
    {
        return;
    }
    auto Data = (LPPMSG_VIEWSKILLSTATE)ReceiveBuffer.data();
    int Key = ((int)(Data->KeyH) << 8) + Data->KeyL;
    CHARACTER* c = &CharactersClient[FindCharacterIndex(Key)];
    OBJECT* o = &c->Object;

    if (Data->State == 1) // add
    {
        auto bufftype = static_cast<eBuffState>(Data->BuffIndex);

        if (bufftype == eBuffNone || bufftype >= eBuff_Count)
            return;

        if (g_isCharacterBuff(o, bufftype))
        {
            // Shown already (a monster's spawn buff): the server's now too.
            GameLogic::Monsters::Setup::NoteServerBuff(*o, static_cast<int>(bufftype), true);
            // The altars and the Crywolf NPCs take part in the hero contract
            // (their entries' crywolfContract).
            const Data::Monsters::MonsterDefinition* entry = g_MonsterDatabase.Find(c->MonsterIndex);
            if (entry != nullptr && GameLogic::Monsters::Setup::SetupWithField(
                                        *entry, [](const Data::Monsters::MonsterSetup& setup)
                                        { return setup.crywolfContract.has_value(); }, World::Monsters::GetSpawnWorld())
                                        .crywolfContract.value_or(false))
            {
                if (g_isCharacterBuff(o, eBuff_CrywolfHeroContracted))
                {
                    g_TokenCharacterBuff(o, eBuff_CrywolfHeroContracted);
                }
                else
                {
                    g_TokenCharacterBuff(o, eBuff_CrywolfHeroContracted);
                    g_CharacterUnRegisterBuff(o, eBuff_CrywolfHeroContracted);
                }
            }
        }
        else
        {
            RegisterBuff(bufftype, o);
            if (bufftype == eBuff_CastleRegimentDefense || bufftype == eBuff_CastleRegimentAttack1 ||
                bufftype == eBuff_CastleRegimentAttack2 || bufftype == eBuff_CastleRegimentAttack3)
            {
                battleCastle::SettingBattleFormation(c, bufftype);
            }
            else if (bufftype == eBuff_GMEffect)
            {
                if (c->m_pParts != nullptr)
                {
                    DeleteParts(c);
                }
                c->EtcPart = PARTS_WEBZEN;
            }

            g_ConsoleDebug->Write(MCD_RECEIVE, L"RegisterBuff ID : %ls, Buff : %d", c->ID, static_cast<int>(bufftype));
        }

        // A recast or an update of a buff that is already on comes the same way.
        ApplyExtendedBuffStatus(ReceiveBuffer, c, bufftype);
    }
    else // clear
    {
        auto bufftype = static_cast<eBuffState>(Data->BuffIndex);

        if (bufftype == eBuffNone || bufftype >= eBuff_Count)
            return;

        UnRegisterBuff(bufftype, o);
        if (bufftype == eBuff_CastleRegimentDefense || bufftype == eBuff_CastleRegimentAttack1 ||
            bufftype == eBuff_CastleRegimentAttack2 || bufftype == eBuff_CastleRegimentAttack3)
        {
            battleCastle::DeleteBattleFormation(c, bufftype);

            g_ConsoleDebug->Write(MCD_RECEIVE, L"UnRegisterBuff ID : %ls, Buff : %d", c->ID,
                                  static_cast<int>(bufftype));
        }
        else if (bufftype == eBuff_GMEffect)
        {
            DeleteParts(c);
        }
    }
}

void ReceiveMagicFinish(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT_VALUE_KEY)ReceiveBuffer;
    int Key = ((int)(Data->KeyH) << 8) + Data->KeyL;
    OBJECT* o = &CharactersClient[FindCharacterIndex(Key)].Object;

    switch ((ActionSkillType)Data->Value) // todo: is this correct? Data->Value is a byte, but ActionSkillType is an int
    {
    case AT_SKILL_POISON:
    case AT_SKILL_POISON_STR:
        UnRegisterBuff(eDeBuff_Poison, o);
        break;
    case AT_SKILL_ICE:
    case AT_SKILL_ICE_STR:
    case AT_SKILL_ICE_STR_MG:
        UnRegisterBuff(eDeBuff_Freeze, o);
        break;
    case AT_SKILL_STRIKE_OF_DESTRUCTION:
    case AT_SKILL_STRIKE_OF_DESTRUCTION_STR:
        UnRegisterBuff(eDeBuff_BlowOfDestruction, o);
        break;
    case AT_SKILL_ATTACK:
    case AT_SKILL_ATTACK_STR:
    case AT_SKILL_ATTACK_MASTERY:
        UnRegisterBuff(eBuff_Attack, o);
        break;
    case AT_SKILL_DEFENSE:
    case AT_SKILL_DEFENSE_STR:
    case AT_SKILL_DEFENSE_MASTERY:
        UnRegisterBuff(eBuff_Defense, o);
        break;
    case AT_SKILL_STUN:
        UnRegisterBuff(eDeBuff_Stun, o);
        break;
    case AT_SKILL_INVISIBLE:
        UnRegisterBuff(eBuff_Cloaking, o);
        break;
    case AT_SKILL_MANA:
        UnRegisterBuff(eBuff_AddMana, o);
        break;
    case AT_SKILL_BRAND_OF_SKILL:
        UnRegisterBuff(eBuff_AddSkill, o);
        break;
    case AT_SKILL_IMPROVE_AG:
        UnRegisterBuff(eBuff_AddAG, o);
        break;
    case AT_SKILL_ADD_CRITICAL:
    case AT_SKILL_ADD_CRITICAL_STR1:
    case AT_SKILL_ADD_CRITICAL_STR2:
    case AT_SKILL_ADD_CRITICAL_STR3:
        UnRegisterBuff(eBuff_AddCriticalDamage, o);
        break;
    case AT_SKILL_SWELL_LIFE:
    case AT_SKILL_SWELL_LIFE_STR:
    case AT_SKILL_SWELL_LIFE_PROFICIENCY:
        UnRegisterBuff(eBuff_Life, o);
        break;
    case AT_SKILL_ICE_ARROW:
    case AT_SKILL_ICE_ARROW_STR:
        UnRegisterBuff(eDeBuff_Harden, o);
        break;
    case AT_SKILL_FIRE_SLASH:
    case AT_SKILL_FIRE_SLASH_STR:
        UnRegisterBuff(eDeBuff_Defense, o);
        break;
    case AT_SKILL_SOUL_BARRIER:
    case AT_SKILL_SOUL_BARRIER_STR:
    case AT_SKILL_SOUL_BARRIER_PROFICIENCY:
        UnRegisterBuff(eBuff_WizDefense, o);
        break;
    case AT_SKILL_DECAY:
    case AT_SKILL_DECAY_STR:
        UnRegisterBuff(eDeBuff_Poison, o);
        break;
    case AT_SKILL_ICE_STORM:
        UnRegisterBuff(eDeBuff_Freeze, o);
        break;
    case AT_SKILL_MONSTER_MAGIC_DEF:
        SetActionDestroy_Def(o);
        UnRegisterBuff(eBuff_Defense, o);
        break;
    case AT_SKILL_MONSTER_PHY_DEF:
        SetActionDestroy_Def(o);
        UnRegisterBuff(eBuff_WizDefense, o);
        break;
    case AT_SKILL_ATT_UP_OURFORCES:
        UnRegisterBuff(eBuff_Att_up_Ourforces, o);
        break;
    // Only the base skills: their master versions never add the base buff (ReceiveMagic), and the server ends the
    // master buffs (153, 154, 155) itself.
    case AT_SKILL_HP_UP_OURFORCES:
        UnRegisterBuff(eBuff_Hp_up_Ourforces, o);
        break;
    case AT_SKILL_DEF_UP_OURFORCES:
        UnRegisterBuff(eBuff_Def_up_Ourforces, o);
        break;
    case AT_SKILL_ALICE_THORNS:
        UnRegisterBuff(eBuff_Thorns, o);
        break;
    case AT_SKILL_EXPANSION_OF_WIZARDRY:
    case AT_SKILL_EXPANSION_OF_WIZARDRY_STR:
    case AT_SKILL_EXPANSION_OF_WIZARDRY_MASTERY:
        UnRegisterBuff(eBuff_SwellOfMagicPower, o);
        break;
    case AT_SKILL_ALICE_BERSERKER:
    case AT_SKILL_ALICE_BERSERKER_STR:
    case AT_SKILL_BerserkerProficiency:
        UnRegisterBuff(eBuff_Berserker, o);
        break;
    default:
        break;
    }
}

void SetPlayerBow(CHARACTER* c)
{
    OBJECT* o = &c->Object;

    if (o->Type != MODEL_PLAYER || gCharacterManager.GetBaseClass(c->Class) != CLASS_ELF || c->SafeZone)
        return;

    SetAttackSpeed();

    switch (gCharacterManager.GetEquipedBowType(c))
    {
    case BOWTYPE_BOW:
    {
        if (c->Helper.Type == MODEL_HORN_OF_FENRIR)
        {
            SetAction(&c->Object, PLAYER_FENRIR_ATTACK_BOW);
        }
        else if ((c->Helper.Type == MODEL_HORN_OF_UNIRIA) || (c->Helper.Type == MODEL_HORN_OF_DINORANT))
        {
            SetAction(&c->Object, PLAYER_ATTACK_RIDE_BOW);
        }
        else if (c->Wing.Type != -1)
        {
            SetAction(&c->Object, PLAYER_ATTACK_FLY_BOW);
        }
        else
        {
            SetAction(&c->Object, PLAYER_ATTACK_BOW);
        }
    }
    break;
    case BOWTYPE_CROSSBOW:
    {
        if (c->Helper.Type == MODEL_HORN_OF_FENRIR && !c->SafeZone)
        {
            SetAction(&c->Object, PLAYER_FENRIR_ATTACK_CROSSBOW);
        }
        else if ((c->Helper.Type == MODEL_HORN_OF_UNIRIA) || (c->Helper.Type == MODEL_HORN_OF_DINORANT))
        {
            SetAction(&c->Object, PLAYER_ATTACK_RIDE_CROSSBOW);
        }
        else if (c->Wing.Type != -1)
        {
            SetAction(&c->Object, PLAYER_ATTACK_FLY_CROSSBOW);
        }
        else
        {
            SetAction(&c->Object, PLAYER_ATTACK_CROSSBOW);
        }
    }
    break;
    }
}

void SetPlayerHighBow(CHARACTER* c)
{
    switch (gCharacterManager.GetEquipedBowType(c))
    {
    case BOWTYPE_BOW:
    {
        if (c->Helper.Type == MODEL_HORN_OF_FENRIR)
        {
            SetAction(&c->Object, PLAYER_ATTACK_RIDE_BOW_UP);
        }
        else if ((c->Helper.Type == MODEL_HORN_OF_UNIRIA) || (c->Helper.Type == MODEL_HORN_OF_DINORANT))
        {
            SetAction(&c->Object, PLAYER_ATTACK_RIDE_BOW_UP);
        }
        else if (c->Wing.Type != -1)
        {
            SetAction(&c->Object, PLAYER_ATTACK_FLY_BOW_UP);
        }
        else
        {
            SetAction(&c->Object, PLAYER_ATTACK_BOW_UP);
        }
    }
    break;
    case BOWTYPE_CROSSBOW:
    {
        if (c->Helper.Type == MODEL_HORN_OF_FENRIR && !c->SafeZone)
        {
            SetAction(&c->Object, PLAYER_ATTACK_RIDE_CROSSBOW_UP);
        }
        else if ((c->Helper.Type == MODEL_HORN_OF_UNIRIA) || (c->Helper.Type == MODEL_HORN_OF_DINORANT))
        {
            SetAction(&c->Object, PLAYER_ATTACK_RIDE_CROSSBOW_UP);
        }
        else if (c->Wing.Type != -1)
        {
            SetAction(&c->Object, PLAYER_ATTACK_FLY_CROSSBOW_UP);
        }
        else
        {
            SetAction(&c->Object, PLAYER_ATTACK_CROSSBOW_UP);
        }
    }
    break;
    }
}

BOOL ReceiveMonsterSkill(const BYTE* ReceiveBuffer, int Size, BOOL bEncrypted)
{
    auto Data = (LPPRECEIVE_MONSTERSKILL)ReceiveBuffer;

    int SourceKey = Data->SourceKey;
    int TargetKey = Data->TargetKey;
    int Success = (TargetKey >> 15);

    WORD SkillNumber = ((WORD)(Data->MagicH) << 8) + Data->MagicL;

    int Index = FindCharacterIndex(SourceKey);
    int TargetIndex = FindCharacterIndex(TargetKey);
    if (TargetIndex == MAX_CHARACTERS_CLIENT)
        return (TRUE);
    AttackPlayer = Index;

    CHARACTER* sc = &CharactersClient[Index];
    CHARACTER* tc = &CharactersClient[TargetIndex];
    OBJECT* so = &sc->Object;
    OBJECT* to = &tc->Object;

    sc->MonsterSkill = SkillNumber;

    sc->SkillSuccess = (Success != 0);
    sc->TargetCharacter = TargetIndex;

    if (SkillNumber > ATMON_SKILL_BIGIN && SkillNumber < ATMON_SKILL_END)
    {
        sc->Object.Angle[2] = CreateAngle2D(so->Position, to->Position);
        // The skill's own attack.
        const GameLogic::Monsters::Attacks::SkillAttackScope skillAttack(*sc);
        SetPlayerAttack(sc);
        so->AnimationFrame = 0;
        sc->AttackTime = 1;
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x69 [ReceiveMonsterSkill(Skill : %d | SKey : %d |TKey : %d)]", SkillNumber,
                          SourceKey, TargetKey);

    return (TRUE);
}

BOOL ReceiveMagic(const BYTE* ReceiveBuffer, int Size, BOOL bEncrypted)
{
    auto Data = (LPPRECEIVE_MAGIC)ReceiveBuffer;
    int SourceKey = ((int)(Data->SourceKeyH) << 8) + Data->SourceKeyL;
    int TargetKey = ((int)(Data->TargetKeyH) << 8) + Data->TargetKeyL;
    int Success = (TargetKey >> 15);

    WORD MagicNumber = ((WORD)(Data->MagicH) << 8) + Data->MagicL;

    if (MagicNumber == AT_SKILL_ATTACK || MagicNumber == AT_SKILL_DEFENSE || MagicNumber == AT_SKILL_ATTACK_STR ||
        MagicNumber == AT_SKILL_DEFENSE_STR || MagicNumber == AT_SKILL_ATTACK_MASTERY ||
        MagicNumber == AT_SKILL_DEFENSE_MASTERY)
    {
        if (Success == false)
        {
            if (SourceKey == HeroKey)
            {
                UI::Chat::PostSystem(I18N::Game::StongerEffectHasTakenPlace, mu::ui::window::TYPE_SYSTEM_MESSAGE);
            }
            return FALSE;
        }
    }

    TargetKey &= 0x7FFF;

    int Index = FindCharacterIndex(SourceKey);
    int TargetIndex = FindCharacterIndex(TargetKey);
    if (TargetIndex == MAX_CHARACTERS_CLIENT)
        return (TRUE);

    AttackPlayer = Index;
    CHARACTER* sc = &CharactersClient[Index];
    CHARACTER* tc = &CharactersClient[TargetIndex];
    OBJECT* so = &sc->Object;
    OBJECT* to = &tc->Object;
    // The skill's sounds play for the caster (Q-SM13).
    std::optional<Audio::ScopedSoundPlace> casterPlace;
    Audio::PlaceCharacter(casterPlace, *sc);

    if (MagicNumber != AT_SKILL_COMBO)
    {
        if (sc != Hero && MagicNumber != AT_SKILL_TELEPORT && MagicNumber != AT_SKILL_TELEPORT_ALLY && to->Visible)
            so->Angle[2] = CreateAngle2D(so->Position, to->Position);
        sc->TargetCharacter = TargetIndex;

        if (MagicNumber == AT_SKILL_PLASMA_STORM_FENRIR)
            sc->m_iFenrirSkillTarget = TargetIndex;

        sc->SkillSuccess = (Success != 0);
        sc->Skill = MagicNumber;
    }
    switch (MagicNumber)
    {
    case AT_SKILL_MONSTER_SUMMON:
        SetPlayerAttack(sc);
        break;
    case AT_SKILL_RECOVER:
    {
        OBJECT* oh = &Hero->Object;
        OBJECT* o = so;
        vec3_t Light, Position, P, dp;
        vec3_t vFirePosition;

        float Matrix[3][4];

        if (sc != Hero)
        {
            Vector(0.f, -220.f, 130.f, P);
            AngleMatrix(o->Angle, Matrix);
            VectorRotate(P, Matrix, dp);
            VectorAdd(dp, o->Position, Position);
            Vector(0.7f, 0.6f, 0.f, Light);
            CreateEffect(BITMAP_IMPACT, Position, o->Angle, Light, 0, o);
            SetAction(o, PLAYER_RECOVER_SKILL);
            sc->AttackTime = 1;
        }

        o = to;

        Vector(0.4f, 0.6f, 1.f, Light);
        Vector(0.f, 0.f, 0.f, P);
        AngleMatrix(o->Angle, Matrix);
        VectorRotate(P, Matrix, dp);
        VectorAdd(dp, o->Position, Position);
        Position[2] += 130;
        VectorCopy(o->Position, Position);
        for (int i = 0; i < 19; ++i)
        {
            CreateJoint(BITMAP_FLARE, Position, Position, o->Angle, 47, o, 40, 2);
        }
        Vector(0.3f, 0.2f, 0.1f, Light);
        CreateEffect(MODEL_SUMMON, Position, o->Angle, Light, 0);
        CreateEffect(BITMAP_TWLIGHT, Position, o->Angle, Light, 0);
        CreateEffect(BITMAP_TWLIGHT, Position, o->Angle, Light, 1);
        CreateEffect(BITMAP_TWLIGHT, Position, o->Angle, Light, 2);

        for (int i = 0; i < 2; ++i)
        {
            int iNumBones = Models[o->Type].NumBones;
            Models[o->Type].TransformByObjectBone(vFirePosition, o, Random::Rand() % iNumBones);
            CreateEffect(BITMAP_FLARE, vFirePosition, o->Angle, Light, 3);
        }
    }

    break;
    case AT_SKILL_MONSTER_MAGIC_DEF:
        sc->AttackTime = 1;
        g_CharacterRegisterBuff(so, eBuff_WizDefense);
        SetPlayerAttack(sc);
        break;

    case AT_SKILL_MONSTER_PHY_DEF:
        sc->AttackTime = 1;
        g_CharacterRegisterBuff(so, eBuff_Defense);
        SetPlayerAttack(sc);
        break;
    case AT_SKILL_HEALING:
    case AT_SKILL_HEALING_STR:
    case AT_SKILL_ATTACK:
    case AT_SKILL_ATTACK_STR:
    case AT_SKILL_ATTACK_MASTERY:
    case AT_SKILL_DEFENSE:
    case AT_SKILL_DEFENSE_STR:
    case AT_SKILL_DEFENSE_MASTERY:
    case AT_SKILL_SUMMON:
    case AT_SKILL_SUMMON + 1:
    case AT_SKILL_SUMMON + 2:
    case AT_SKILL_SUMMON + 3:
    case AT_SKILL_SUMMON + 4:
    case AT_SKILL_SUMMON + 5:
    case AT_SKILL_SUMMON + 6:
#ifdef ADD_ELF_SUMMON
    case AT_SKILL_SUMMON + 7:
#endif // ADD_ELF_SUMMON
        if (sc->MonsterIndex != MONSTER_DARK_PHOENIX)
        {
            PlayBuffer(SOUND_SKILL_DEFENSE);
        }
    case AT_SKILL_SOUL_BARRIER:
    case AT_SKILL_SOUL_BARRIER_STR:
    case AT_SKILL_SOUL_BARRIER_PROFICIENCY:
        if (sc != Hero)
        {
            SetPlayerMagic(sc);
            so->AnimationFrame = 0;
        }
        sc->AttackTime = 1;
        break;
    case AT_SKILL_LIGHTNING:
    case AT_SKILL_LIGHTNING_STR:
    case AT_SKILL_LIGHTNING_STR_MG:
        if (so->Type != MODEL_QUEEN_BEE)
            PlayBuffer(SOUND_THUNDER01);
        if (to->CurrentAction == PLAYER_POSE1 || to->CurrentAction == PLAYER_POSE_FEMALE1 ||
            to->CurrentAction == PLAYER_SIT1 || to->CurrentAction == PLAYER_SIT_FEMALE1)
            SetPlayerStop(tc);
    case AT_SKILL_FIREBALL:
    case AT_SKILL_METEO:
    case AT_SKILL_ICE:
    case AT_SKILL_ICE_STR:
    case AT_SKILL_ICE_STR_MG:
    case AT_SKILL_ENERGYBALL:
    case AT_SKILL_POWERWAVE:
    case AT_SKILL_POISON:
    case AT_SKILL_POISON_STR:
    case AT_SKILL_FLAME:
    case AT_SKILL_FLAME_STR:
    case AT_SKILL_FLAME_STR_MG:
        if (sc != Hero)
        {
            if (so->Type == MODEL_PLAYER)
            {
                SetPlayerMagic(sc);
                so->AnimationFrame = 0;
            }
            else
            {
                SetPlayerAttack(sc);
                so->AnimationFrame = 0;
            }
        }
        sc->AttackTime = 1;
        break;

    case AT_SKILL_TELEPORT_ALLY:
        CreateTeleportBegin(to);
        CreateTeleportEnd(so);

        PlayBuffer(SOUND_TELEKINESIS, so);
        break;

    case AT_SKILL_TELEPORT:
        if (gMapManager.WorldActive == WD_39KANTURU_3RD && so->Type == MODEL_DARK_SKULL_SOLDIER_5)
        {
            vec3_t Light;
            Vector(1.0f, 1.0f, 1.0f, Light);
            so->AlphaTarget = 0.f;
            CreateEffect(BITMAP_SPARK + 1, so->Position, so->Angle, Light);
            CreateEffect(BITMAP_SPARK + 1, so->Position, so->Angle, Light);
            PlayBuffer(SOUND_KANTURU_3RD_NIGHTMARE_TELE);
        }
        else
            CreateTeleportBegin(so);
        break;

    case AT_SKILL_FORCE:
    case AT_SKILL_FORCE_WAVE:
    case AT_SKILL_FORCE_WAVE_STR:
        if ((sc->Helper.Type >= MODEL_HORN_OF_UNIRIA && sc->Helper.Type <= MODEL_DARK_HORSE_ITEM) && !sc->SafeZone)
        {
            SetAction(so, PLAYER_ATTACK_RIDE_STRIKE);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_FENRIR && !sc->SafeZone)
        {
            SetAction(so, PLAYER_FENRIR_ATTACK_DARKLORD_STRIKE);
        }
        else
        {
            SetAction(so, PLAYER_ATTACK_STRIKE);
        }
        sc->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_SWORD1);
        break;
    case AT_SKILL_FIREBURST:
    case AT_SKILL_FIREBURST_STR:
    case AT_SKILL_FIREBURST_MASTERY:
        if ((sc->Helper.Type >= MODEL_HORN_OF_UNIRIA && sc->Helper.Type <= MODEL_DARK_HORSE_ITEM) && !sc->SafeZone)
        {
            SetAction(so, PLAYER_ATTACK_RIDE_STRIKE);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_FENRIR && !sc->SafeZone)
        {
            SetAction(so, PLAYER_FENRIR_ATTACK_DARKLORD_STRIKE);
        }
        else
        {
            SetAction(so, PLAYER_ATTACK_STRIKE);
        }
        sc->AttackTime = 1;
        PlayBuffer(SOUND_ATTACK_FIRE_BUST);
        break;

    case AT_SKILL_FALLING_SLASH:
    case AT_SKILL_FALLING_SLASH_STR:
        SetAction(so, static_cast<int>(PLAYER_ATTACK_SKILL_SWORD1) + AT_SKILL_FALLING_SLASH - AT_SKILL_FALLING_SLASH);
        sc->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_SWORD1);
        break;

    case AT_SKILL_LUNGE:
    case AT_SKILL_LUNGE_STR:
        SetAction(so, static_cast<int>(PLAYER_ATTACK_SKILL_SWORD1) + AT_SKILL_LUNGE - AT_SKILL_FALLING_SLASH);
        sc->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_SWORD2);
        break;

    case AT_SKILL_UPPERCUT:
        SetAction(so, static_cast<int>(PLAYER_ATTACK_SKILL_SWORD1) + AT_SKILL_UPPERCUT - AT_SKILL_FALLING_SLASH);
        sc->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_SWORD3);
        break;

    case AT_SKILL_CYCLONE:
    case AT_SKILL_CYCLONE_STR:
    case AT_SKILL_CYCLONE_STR_MG:
        SetAction(so, static_cast<int>(PLAYER_ATTACK_SKILL_SWORD1) + AT_SKILL_CYCLONE - AT_SKILL_FALLING_SLASH);
        sc->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_SWORD4);
        break;

    case AT_SKILL_SLASH: // 베기
    case AT_SKILL_SLASH_STR:
        if (sc->SwordCount % 2 == 0)
        {
            SetAction(so, static_cast<int>(PLAYER_ATTACK_SKILL_SWORD1) + AT_SKILL_SLASH - AT_SKILL_FALLING_SLASH);
        }
        else
        {
            SetAction(so, PLAYER_ATTACK_TWO_HAND_SWORD1 + 2);
            // SetAction(so,PLAYER_ATTACK_TWO_HAND_SWORD1+sc->SwordCount%3);
        }
        sc->SwordCount++;
        sc->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_SWORD4);
        break;
    case AT_SKILL_POWER_SLASH:
    case AT_SKILL_POWER_SLASH_STR:
        SetAction(so, PLAYER_ATTACK_TWO_HAND_SWORD_TWO);
        sc->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_SWORD4);
        break;

    case AT_SKILL_IMPALE: // 창찌르기
        if (sc->Helper.Type == MODEL_HORN_OF_FENRIR)
            SetAction(so, PLAYER_FENRIR_ATTACK_SPEAR);
        else
            SetAction(so, PLAYER_ATTACK_SKILL_SPEAR);
        sc->AttackTime = 1;
        break;
    case AT_SKILL_DEATHSTAB:
    case AT_SKILL_DEATHSTAB_STR:
        SetAction(so, PLAYER_ATTACK_DEATHSTAB);
        if (sc != Hero && so->Type == MODEL_PLAYER)
        {
            so->AnimationFrame = 0;
        }
        sc->AttackTime = 1;
        break;
    case AT_SKILL_TRIPLE_SHOT:
    case AT_SKILL_TRIPLE_SHOT_STR:
    case AT_SKILL_TRIPLE_SHOT_MASTERY:
        SetPlayerBow(sc);
        sc->AttackTime = 1;
        break;
    case AT_SKILL_MULTI_SHOT:
        SetPlayerBow(sc);
        if (sc != Hero && so->Type == MODEL_PLAYER)
        {
            so->AnimationFrame = 0;
        }
        sc->AttackTime = 1;
        break;
    case AT_SKILL_BLAST_CROSSBOW4:
        SetPlayerBow(sc);
        sc->AttackTime = 1;
        break;
    case AT_SKILL_FIRE_SLASH:
    case AT_SKILL_FIRE_SLASH_STR:
        if (sc->SkillSuccess)
        {
            DeleteEffect(BITMAP_SKULL, to, 0);
            vec3_t Light = {1.0f, 1.f, 1.f};
            CreateEffect(BITMAP_SKULL, to->Position, to->Angle, Light, 0, to);

            PlayBuffer(SOUND_BLOODATTACK, to);
            g_CharacterRegisterBuff(to, eDeBuff_Defense);
        }
        if (so->Type != MODEL_PLAYER)
        {
            SetPlayerAttack(sc);
            so->AnimationFrame = 0;
            sc->AttackTime = 1;
        }
        break;

    case AT_SKILL_PENETRATION:
    case AT_SKILL_PENETRATION_STR:
        SetPlayerBow(sc);
        sc->AttackTime = 1;
        break;

    case AT_SKILL_ICE_ARROW:
    case AT_SKILL_ICE_ARROW_STR:
        SetPlayerBow(sc);
        if (sc->SkillSuccess)
        {
            DeleteEffect(MODEL_ICE, to, 1);

            vec3_t Angle;
            VectorCopy(to->Angle, Angle);

            CreateEffect(MODEL_ICE, to->Position, Angle, to->Light, 1, to);

            Angle[2] += 180.f;
            CreateEffect(MODEL_ICE, to->Position, Angle, to->Light, 2, to);

            tc->Movement = false;
            SetPlayerStop(tc);

            g_CharacterRegisterBuff(to, eDeBuff_Harden);
        }
        sc->AttackTime = 1;
        break;

    case AT_SKILL_RUSH:
        SetAction(so, PLAYER_ATTACK_RUSH);
        sc->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_SWORD2);
        break;

    case AT_SKILL_JAVELIN:
        if (sc != Hero)
        {
            if (so->Type == MODEL_PLAYER)
            {
                SetPlayerMagic(sc);
                so->AnimationFrame = 0;
            }
        }
        so->AnimationFrame = 0;
        sc->AttackTime = 1;
        break;

    case AT_SKILL_DEATH_CANNON:
        SetAction(so, PLAYER_ATTACK_DEATH_CANNON);
        so->AnimationFrame = 0;
        sc->AttackTime = 1;
        break;

    case AT_SKILL_DEEPIMPACT:
        SetPlayerHighBow(sc);
        sc->AttackTime = 1;
        break;

    case AT_SKILL_SPACE_SPLIT:
        if ((sc->Helper.Type >= MODEL_HORN_OF_UNIRIA && sc->Helper.Type <= MODEL_DARK_HORSE_ITEM) && !sc->SafeZone)
        {
            SetAction(so, PLAYER_ATTACK_RIDE_STRIKE);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_FENRIR && !sc->SafeZone)
        {
            SetAction(so, PLAYER_FENRIR_ATTACK_DARKLORD_STRIKE);
        }
        else
        {
            SetAction(so, PLAYER_ATTACK_STRIKE);
        }
        sc->AttackTime = 1;
        PlayBuffer(SOUND_ATTACK_FIRE_BUST);
        break;

    case AT_SKILL_BRAND_OF_SKILL:

        g_CharacterRegisterBuff(to, eBuff_AddSkill);

        if (sc->Helper.Type == MODEL_DARK_HORSE_ITEM && !sc->SafeZone)
        {
            SetAction(so, PLAYER_ATTACK_RIDE_ATTACK_MAGIC);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_FENRIR && !sc->SafeZone)
        {
            SetAction(so, PLAYER_FENRIR_ATTACK_MAGIC);
        }
        else
        {
            SetAction(so, PLAYER_SKILL_HAND1);
        }
        sc->AttackTime = 1;
        break;

    case AT_SKILL_SPIRAL_SLASH:
        SetAction(so, PLAYER_ATTACK_ONE_FLASH);
        sc->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_SWORD2);
        break;

    case AT_SKILL_STUN:
        if (sc->Helper.Type == MODEL_DARK_HORSE_ITEM && !sc->SafeZone)
        {
            SetAction(so, PLAYER_ATTACK_RIDE_ATTACK_MAGIC);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_UNIRIA && !sc->SafeZone)
        {
            SetAction(so, PLAYER_SKILL_RIDER);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_DINORANT && !sc->SafeZone)
        {
            SetAction(so, PLAYER_SKILL_RIDER_FLY);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_FENRIR && !sc->SafeZone)
        {
            SetAction(so, PLAYER_FENRIR_ATTACK_MAGIC);
        }
        else
        {
            SetAction(so, PLAYER_SKILL_VITALITY);
        }
        sc->AttackTime = 1;
        break;

    case AT_SKILL_REMOVAL_STUN:
        if (sc->Helper.Type == MODEL_DARK_HORSE_ITEM && !sc->SafeZone)
        {
            SetAction(so, PLAYER_ATTACK_RIDE_ATTACK_MAGIC);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_UNIRIA && !sc->SafeZone)
        {
            SetAction(so, PLAYER_SKILL_RIDER);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_DINORANT && !sc->SafeZone)
        {
            SetAction(so, PLAYER_SKILL_RIDER_FLY);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_FENRIR && !sc->SafeZone)
        {
            SetAction(so, PLAYER_FENRIR_ATTACK_MAGIC);
        }
        else
        {
            SetAction(so, PLAYER_ATTACK_REMOVAL);
        }

        if (sc->SkillSuccess)
        {
            UnRegisterBuff(eDeBuff_Stun, to);
        }
        sc->AttackTime = 1;
        break;

    case AT_SKILL_INVISIBLE:
        if (sc->Helper.Type == MODEL_DARK_HORSE_ITEM && !sc->SafeZone)
        {
            SetAction(so, PLAYER_ATTACK_RIDE_ATTACK_MAGIC);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_UNIRIA && !sc->SafeZone)
        {
            SetAction(so, PLAYER_SKILL_RIDER);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_DINORANT && !sc->SafeZone)
        {
            SetAction(so, PLAYER_SKILL_RIDER_FLY);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_FENRIR && !sc->SafeZone)
        {
            SetAction(so, PLAYER_FENRIR_ATTACK_MAGIC);
        }
        else
            SetAction(so, PLAYER_SKILL_VITALITY);
        if (sc->SkillSuccess)
        {
            if (!g_isCharacterBuff(to, eBuff_Cloaking))
            {
                if (so != to)
                {
                    g_CharacterRegisterBuff(to, eBuff_Cloaking);
                }
            }
        }
        sc->AttackTime = 1;
        break;

    case AT_SKILL_REMOVAL_INVISIBLE:
        if (sc->Helper.Type == MODEL_DARK_HORSE_ITEM && !sc->SafeZone)
        {
            SetAction(so, PLAYER_ATTACK_RIDE_ATTACK_MAGIC);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_UNIRIA && !sc->SafeZone)
        {
            SetAction(so, PLAYER_SKILL_RIDER);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_DINORANT && !sc->SafeZone)
        {
            SetAction(so, PLAYER_SKILL_RIDER_FLY);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_FENRIR && !sc->SafeZone)
        {
            SetAction(so, PLAYER_FENRIR_ATTACK_MAGIC);
        }
        else
            SetAction(so, PLAYER_ATTACK_REMOVAL);
        if (sc->SkillSuccess)
        {
            UnRegisterBuff(eBuff_Cloaking, to);
        }
        sc->AttackTime = 1;
        break;

    case AT_SKILL_MANA:
        if (sc->Helper.Type == MODEL_DARK_HORSE_ITEM && !sc->SafeZone)
        {
            SetAction(so, PLAYER_ATTACK_RIDE_ATTACK_MAGIC);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_UNIRIA && !sc->SafeZone)
        {
            SetAction(so, PLAYER_SKILL_RIDER);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_DINORANT && !sc->SafeZone)
        {
            SetAction(so, PLAYER_SKILL_RIDER_FLY);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_FENRIR && !sc->SafeZone)
        {
            SetAction(so, PLAYER_FENRIR_ATTACK_MAGIC);
        }
        else
            SetAction(so, PLAYER_SKILL_VITALITY);
        if (sc->SkillSuccess)
        {
            g_CharacterRegisterBuff(so, eBuff_AddMana);

            CreateEffect(MODEL_MANA_RUNE, so->Position, so->Angle, so->Light);
        }
        sc->AttackTime = 1;
        break;

    case AT_SKILL_REMOVAL_BUFF:
        if (sc->SkillSuccess)
        {
            UnRegisterBuff(eBuff_Attack, to);
            UnRegisterBuff(eBuff_Defense, to);
            UnRegisterBuff(eBuff_Life, to);
            UnRegisterBuff(eBuff_WizDefense, to);
            UnRegisterBuff(eBuff_AddCriticalDamage, to);
            UnRegisterBuff(eBuff_AddMana, to);
        }
        if (sc->Helper.Type == MODEL_DARK_HORSE_ITEM && !sc->SafeZone)
        {
            SetAction(so, PLAYER_ATTACK_RIDE_ATTACK_MAGIC);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_UNIRIA && !sc->SafeZone)
        {
            SetAction(so, PLAYER_SKILL_RIDER);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_DINORANT && !sc->SafeZone)
        {
            SetAction(so, PLAYER_SKILL_RIDER_FLY);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_FENRIR && !sc->SafeZone)
        {
            SetAction(so, PLAYER_FENRIR_ATTACK_MAGIC);
        }
        else
            SetAction(so, PLAYER_SKILL_VITALITY);
        sc->AttackTime = 1;
        break;
    case AT_SKILL_IMPROVE_AG:
        if (!g_isCharacterBuff(to, eBuff_AddAG))
        {
            DeleteEffect(BITMAP_LIGHT, to, 2);
            DeleteJoint(BITMAP_JOINT_HEALING, to, 9);

            CreateEffect(BITMAP_LIGHT, to->Position, to->Angle, to->Light, 2, to);
        }

        g_CharacterRegisterBuff(to, eBuff_AddAG);

        if (sc != Hero)
        {
            SetPlayerMagic(sc);
            so->AnimationFrame = 0;
        }
        sc->AttackTime = 1;
        break;
    case AT_SKILL_ADD_CRITICAL:
        SetAttackSpeed();

        g_CharacterRegisterBuff(to, eBuff_AddCriticalDamage);

        if (sc->Helper.Type == MODEL_DARK_HORSE_ITEM && !sc->SafeZone)
        {
            SetAction(so, PLAYER_ATTACK_RIDE_ATTACK_MAGIC);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_FENRIR && !sc->SafeZone)
        {
            SetAction(so, PLAYER_FENRIR_ATTACK_MAGIC);
        }
        else
        {
            SetAction(so, PLAYER_SKILL_HAND1);
        }
        sc->AttackTime = 1;
        break;
    case AT_SKILL_PARTY_TELEPORT:
        if ((sc->Helper.Type >= MODEL_HORN_OF_UNIRIA && sc->Helper.Type <= MODEL_DARK_HORSE_ITEM) && !sc->SafeZone)
        {
            SetAction(so, PLAYER_ATTACK_RIDE_TELEPORT);
        }
        else if (sc->Helper.Type == MODEL_HORN_OF_FENRIR && !sc->SafeZone)
        {
            SetAction(so, PLAYER_FENRIR_ATTACK_DARKLORD_TELEPORT);
        }
        else
        {
            SetAction(so, PLAYER_ATTACK_TELEPORT);
        }
        if (so->Type != MODEL_PLAYER)
        {
            SetPlayerAttack(sc);
            so->AnimationFrame = 0;
        }
        sc->AttackTime = 1;
        break;
    case AT_SKILL_SWELL_LIFE:
    case AT_SKILL_SWELL_LIFE_STR:
    case AT_SKILL_SWELL_LIFE_PROFICIENCY:
        if (!g_isCharacterBuff(to, eBuff_Life))
        {
            DeleteEffect(BITMAP_LIGHT, to, 1);

            CreateEffect(BITMAP_LIGHT, to->Position, to->Angle, to->Light, 1, to);
        }

        // The proficiency is a buff of its own (EFFECT_GREATER_LIFE_ENHANCED), which the server adds and removes. A
        // Swell Life registered here would never be removed: it stayed on screen and the MU Helper never cast again.
        if (MagicNumber != AT_SKILL_SWELL_LIFE_PROFICIENCY)
        {
            g_CharacterRegisterBuff(to, eBuff_Life);
        }

        SetAction(so, PLAYER_SKILL_VITALITY);
        sc->AttackTime = 1;
        break;

    case AT_SKILL_RIDER:
        if (gMapManager.WorldActive == WD_8TARKAN || gMapManager.WorldActive == WD_10HEAVEN ||
            g_Direction.m_CKanturu.IsMayaScene())
            SetAction(so, PLAYER_SKILL_RIDER_FLY);
        else
            SetAction(so, PLAYER_SKILL_RIDER);
        sc->AttackTime = 1;
        break;

    case AT_SKILL_BOSS:
        sc->AttackTime = 1;
        break;

    case AT_SKILL_COMBO:
        CreateEffect(MODEL_COMBO, so->Position, so->Angle, so->Light);
        PlayBuffer(SOUND_COMBO);
        break;
    case AT_SKILL_NOVA_BEGIN:
        SetAction(so, PLAYER_SKILL_HELL_BEGIN);
        PlayBuffer(SOUND_NUKE1);
        so->m_bySkillCount = 0;
        break;
    case AT_SKILL_NOVA:
        SetAction(so, PLAYER_SKILL_HELL_START);
        if (sc == Hero)
        {
            MouseRButtonPop = false;
            MouseRButtonPush = false;
            MouseRButton = false;

            MouseRButtonPress = 0;
        }
        sc->AttackTime = 1;
        break;
    case AT_SKILL_FIRE_SCREAM:
    case AT_SKILL_FIRE_SCREAM_STR:
    {
        if (sc->Helper.Type == MODEL_HORN_OF_FENRIR)
        {
            SetAction(so, PLAYER_FENRIR_ATTACK_DARKLORD_STRIKE);
        }
        else if ((sc->Helper.Type >= MODEL_HORN_OF_UNIRIA) && (sc->Helper.Type <= MODEL_DARK_HORSE_ITEM))
        {
            SetAction(so, PLAYER_ATTACK_RIDE_STRIKE);
        }
        else
        {
            SetAction(so, PLAYER_ATTACK_STRIKE);
        }
        PlayBuffer(SOUND_FIRE_SCREAM);
    }
    break;
    case AT_SKILL_EXPLODE:
    {
        vec3_t Pos;
        float addx, addz;
        for (int iaa = 0; iaa < 3; iaa++)
        {
            addx = Random::Rand() % 160;
            addz = Random::Rand() % 160;
            Vector(to->Position[0] + addx, to->Position[1] + addz, to->Position[2], Pos);

            CreateBomb(Pos, true);
        }
    }
    break;
    case AT_SKILL_INFINITY_ARROW:
    case AT_SKILL_INFINITY_ARROW_STR:
    {
        CharacterMachine->InfinityArrowAdditionalMana = 10;
        CreateEffect(MODEL_INFINITY_ARROW, so->Position, so->Angle, so->Light, 0, so);
        PlayBuffer(SOUND_INFINITYARROW);
    }
    break;
    case AT_SKILL_ALICE_CHAINLIGHTNING:
    case AT_SKILL_ALICE_CHAINLIGHTNING_STR:
    {
        sc->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_CHAIN_LIGHTNING);
    }
    break;
    case AT_SKILL_ALICE_SLEEP:
    case AT_SKILL_ALICE_SLEEP_STR:
    {
        sc->AttackTime = 1;

        switch (sc->Helper.Type)
        {
        case MODEL_HORN_OF_UNIRIA:
            SetAction(so, PLAYER_SKILL_SLEEP_UNI);
            break;
        case MODEL_HORN_OF_DINORANT:
            SetAction(so, PLAYER_SKILL_SLEEP_DINO);
            break;
        case MODEL_HORN_OF_FENRIR:
            SetAction(so, PLAYER_SKILL_SLEEP_FENRIR);
            break;
        default:
            SetAction(so, PLAYER_SKILL_SLEEP);
            break;
        }

        PlayBuffer(SOUND_SUMMON_SKILL_SLEEP);
    }
    break;
    case AT_SKILL_ALICE_BLIND:
        sc->AttackTime = 1; // todo: what is this?

        SetAttackSpeed();
        SetAction(so, PLAYER_SKILL_SLEEP); // todo: check if same action for this skill

        PlayBuffer(SOUND_SUMMON_SKILL_BLIND);
        break;
    case AT_SKILL_ALICE_THORNS:
        sc->AttackTime = 1; // todo: what is this?

        SetAttackSpeed();
        SetAction(so, PLAYER_SKILL_SLEEP); // todo: check if same action for this skill

        g_CharacterRegisterBuff(to, eBuff_Thorns);

        PlayBuffer(SOUND_SUMMON_SKILL_THORNS);
        break;
    case AT_SKILL_ALICE_BERSERKER:
    case AT_SKILL_ALICE_BERSERKER_STR:
    case AT_SKILL_BerserkerProficiency:
        sc->AttackTime = 1; // todo: what is this?

        SetAttackSpeed();
        SetAction(so, PLAYER_SKILL_SLEEP); // todo: check if same action for this skill

        g_CharacterRegisterBuff(to, eBuff_Berserker);

        PlayBuffer(SOUND_SKILL_BERSERKER);
        break;
    case AT_SKILL_EXPANSION_OF_WIZARDRY:
    case AT_SKILL_EXPANSION_OF_WIZARDRY_STR:
    case AT_SKILL_EXPANSION_OF_WIZARDRY_MASTERY:
    {
        SetAttackSpeed();
        SetAction(so, PLAYER_SKILL_SWELL_OF_MP);

        // The strengthener and the mastery are buffs of their own (EFFECT_MAGIC_CIRCLE_IMPROVED and _ENHANCED), which
        // the server adds and removes; registered here, this one would never be removed.
        if (MagicNumber == AT_SKILL_EXPANSION_OF_WIZARDRY)
        {
            g_CharacterRegisterBuff(to, eBuff_SwellOfMagicPower);
        }

        vec3_t vLight;
        Vector(0.3f, 0.2f, 0.9f, vLight);
        CreateEffect(MODEL_SWELL_OF_MAGICPOWER, so->Position, so->Angle, vLight, 0, so);
        PlayBuffer(SOUND_SKILL_SWELL_OF_MAGICPOWER);
    }
    break;
    case AT_SKILL_DOPPELGANGER_SELFDESTRUCTION:
    {
        SetAction(so, MONSTER01_APEAR);
        so->m_bActionStart = FALSE;
    }
    break;
    case AT_SKILL_CHAOTIC_DISEIER:
    {
        if (so->Type == MODEL_PLAYER)
        {
            if (sc->Helper.Type == MODEL_HORN_OF_FENRIR)
            {
                SetAction(&sc->Object, PLAYER_FENRIR_ATTACK_DARKLORD_STRIKE);
            }
            else if ((sc->Helper.Type >= MODEL_HORN_OF_UNIRIA) && (sc->Helper.Type <= MODEL_DARK_HORSE_ITEM))
            {
                SetAction(&sc->Object, PLAYER_ATTACK_RIDE_STRIKE);
            }
            else
            {
                SetAction(&sc->Object, PLAYER_ATTACK_STRIKE);
            }
        }
        else
        {
            SetPlayerAttack(sc);
        }

        OBJECT* o = so;
        vec3_t Light, Position, P, dp;

        float Matrix[3][4];
        Vector(0.f, -20.f, 0.f, P);
        Vector(0.f, 0.f, 0.f, P);
        AngleMatrix(o->Angle, Matrix);
        VectorRotate(P, Matrix, dp);
        VectorAdd(dp, o->Position, Position);

        Vector(0.5f, 0.5f, 0.5f, Light);
        for (int i = 0; i < 5; ++i)
        {
            CreateEffect(BITMAP_SHINY + 6, Position, o->Angle, Light, 3, o, -1, 0, 0, 0, 0.5f);
        }

        VectorCopy(o->Position, Position);

        for (int i = 0; i < 8; i++)
        {
            Position[0] = (o->Position[0] - 119.f) + (float)(Random::Rand() % 240);
            Position[2] = (o->Position[2] + 49.f) + (float)(Random::Rand() % 60);
            CreateJoint(BITMAP_2LINE_GHOST, Position, o->Position, o->Angle, 0, o, 20.f, o->PKKey, 0,
                        o->m_bySkillSerialNum);
        }
        if (sc == Hero && SelectedCharacter != -1)
        {
            vec3_t Pos;
            CHARACTER* st = &CharactersClient[SelectedCharacter];
            VectorCopy(st->Object.Position, Pos);
            CreateBomb(Pos, true);
        }
        PlayBuffer(SOUND_SKILL_CAOTIC);
    }
    break;
    case AT_SKILL_KILLING_BLOW:
    case AT_SKILL_KILLING_BLOW_STR:
    case AT_SKILL_KILLING_BLOW_MASTERY:
    {
        g_CMonkSystem.SetRageSkillAni(MagicNumber, so);
        so->m_sTargetIndex = TargetIndex;
        sc->AttackTime = 1;

        if (sc != Hero)
        {
            g_CMonkSystem.RageCreateEffect(so, MagicNumber);
        }
    }
    break;
    case AT_SKILL_ATT_UP_OURFORCES:
    case AT_SKILL_HP_UP_OURFORCES:
    case AT_SKILL_HP_UP_OURFORCES_STR:
    case AT_SKILL_DEF_UP_OURFORCES:
    case AT_SKILL_DEF_UP_OURFORCES_STR:
    case AT_SKILL_DEF_UP_OURFORCES_MASTERY:
    {
        if (sc == Hero)
        {
            if (so->CurrentAction == PLAYER_SKILL_ATT_UP_OURFORCES)
            {
                SendRequestAction(sc->Object, AT_RAGEBUFF_1);
            }
            else
            {
                SendRequestAction(sc->Object, AT_RAGEBUFF_2);
            }
        }
        OBJECT* _pObj = to;
        if (sc != Hero)
        {
            _pObj = so;
            g_CMonkSystem.RageCreateEffect(_pObj, MagicNumber);
        }

        if (MagicNumber == AT_SKILL_HP_UP_OURFORCES || MagicNumber == AT_SKILL_HP_UP_OURFORCES_STR)
        {
            DeleteEffect(BITMAP_LIGHT_RED, _pObj, 0);
            CreateEffect(BITMAP_LIGHT_RED, _pObj->Position, _pObj->Angle, _pObj->Light, 0, _pObj, -1, 0, 0, 0, 1.5f);
        }
        else if (MagicNumber == AT_SKILL_DEF_UP_OURFORCES || MagicNumber == AT_SKILL_DEF_UP_OURFORCES_STR ||
                 MagicNumber == AT_SKILL_DEF_UP_OURFORCES_MASTERY)
        {
            DeleteEffect(BITMAP_LIGHT_RED, _pObj, 2);
            CreateEffect(BITMAP_LIGHT_RED, _pObj->Position, _pObj->Angle, _pObj->Light, 2, _pObj, -1, 0, 0, 0, 1.5f);

            vec3_t vLight;
            Vector(0.7f, 0.7f, 1.0f, vLight);
            DeleteEffect(MODEL_WINDFOCE, _pObj, 1);
            CreateEffect(MODEL_WINDFOCE, _pObj->Position, _pObj->Angle, vLight, 1, _pObj, -1, 0, 0, 0, 1.0f);
        }
        else if (MagicNumber == AT_SKILL_ATT_UP_OURFORCES)
        {
            DeleteEffect(BITMAP_LIGHT_RED, _pObj, 1);
            CreateEffect(BITMAP_LIGHT_RED, _pObj->Position, _pObj->Angle, _pObj->Light, 1, _pObj, -1, 0, 0, 0, 1.5f);
        }

        // The master skills' versions add no buff here: their buff is one of their own, which the server sends
        // (Increase Health strengthened 155, Increase Block 153 and 154). The base buff next to it showed a second
        // icon for one cast until the next map change.
        switch (MagicNumber)
        {
        case AT_SKILL_ATT_UP_OURFORCES:
            g_CharacterRegisterBuff(_pObj, eBuff_Att_up_Ourforces);
            break;
        case AT_SKILL_HP_UP_OURFORCES:
            g_CharacterRegisterBuff(_pObj, eBuff_Hp_up_Ourforces);
            break;
        case AT_SKILL_DEF_UP_OURFORCES:
            g_CharacterRegisterBuff(_pObj, eBuff_Def_up_Ourforces);
            break;
        }
        sc->AttackTime = 1;
    }
    break;
    case AT_SKILL_BEAST_UPPERCUT:
    case AT_SKILL_BEAST_UPPERCUT_STR:
    case AT_SKILL_BEAST_UPPERCUT_MASTERY:
    {
        sc->AttackTime = 1;
    }
    break;
    case AT_SKILL_CHAIN_DRIVE:
    case AT_SKILL_CHAIN_DRIVE_STR:
    case AT_SKILL_DRAGON_KICK:
    {
        sc->AttackTime = 1;
        if (sc != Hero)
            g_CMonkSystem.RageCreateEffect(so, MagicNumber);
    }
    break;
    case AT_SKILL_OCCUPY:
    {
        SetAction(so, PLAYER_ATTACK_RUSH);
        sc->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_SWORD2);
    }
    break;
    case AT_SKILL_DRAGON_ROAR:
    case AT_SKILL_DRAGON_ROAR_STR:
    {
        vec3_t vLight;
        Vector(1.0f, 1.0f, 1.0f, vLight);
        if (g_CMonkSystem.SetLowerEffEct())
        {
            CreateEffect(MODEL_VOLCANO_OF_MONK, to->Position, to->Angle, vLight, g_CMonkSystem.GetLowerEffCnt(), to, -1,
                         0, 0, 0, 0.8f);
        }

        CreateEffect(MODEL_TARGETMON_EFFECT, to->Position, to->Angle, vLight, 0, to, -1, 0, 0, 0, 1.0f);
        StopBuffer(SOUND_RAGESKILL_DRAGONLOWER_ATTACK, true);
        PlayBuffer(SOUND_RAGESKILL_DRAGONLOWER_ATTACK);
    }
    break;
    case AT_SKILL_DARKSIDE:
    case AT_SKILL_DARKSIDE_STR:
    {
        if (sc != Hero)
            g_CMonkSystem.SetDarksideCnt();
    }
    break;
    }

#ifdef CONSOLE_DEBUG
    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x19 [ReceiveMagic(%d)]", MagicNumber);
#endif // CONSOLE_DEBUG

    return (TRUE);
}

BOOL ReceiveMagicContinue(const BYTE* ReceiveBuffer, int Size, BOOL bEncrypted)
{
    auto Data = (LPPRECEIVE_MAGIC_CONTINUE)ReceiveBuffer;
    int Key = ((int)(Data->KeyH) << 8) + Data->KeyL;
    WORD MagicNumber = ((WORD)(Data->MagicH) << 8) + Data->MagicL;

    CHARACTER* sc = &CharactersClient[FindCharacterIndex(Key)];
    OBJECT* so = &sc->Object;
    // The skill's sounds play for the caster (Q-SM13).
    std::optional<Audio::ScopedSoundPlace> casterPlace;
    Audio::PlaceCharacter(casterPlace, *sc);

    sc->Skill = MagicNumber;

    if (MagicNumber == AT_SKILL_PLASMA_STORM_FENRIR)
        sc->m_iFenrirSkillTarget = FindCharacterIndex(Key);

    so->Angle[2] = (Data->Angle / 255.f) * 360.f;

    if (so->Type == MODEL_PLAYER)
    {
        if (sc != Hero)
        {
            switch (MagicNumber)
            {
            case AT_SKILL_TRIPLE_SHOT:
            case AT_SKILL_TRIPLE_SHOT_STR:
            case AT_SKILL_TRIPLE_SHOT_MASTERY:
                SetPlayerAttack(sc);
                break;
            case AT_SKILL_BLAST_CROSSBOW4:
                SetPlayerAttack(sc);
                break;
            case AT_SKILL_DECAY:
            case AT_SKILL_DECAY_STR:
            case AT_SKILL_ICE_STORM:
                SetPlayerMagic(sc);
                break;

            case AT_SKILL_PENETRATION:
            case AT_SKILL_PENETRATION_STR:
                SetPlayerAttack(sc);
                break;

            case AT_SKILL_FLASH:
                SetAction(so, PLAYER_SKILL_FLASH);
                break;

            case AT_SKILL_HELL_FIRE:
            case AT_SKILL_HELL_FIRE_STR:
                SetAction(so, PLAYER_SKILL_HELL);
                break;

            case AT_SKILL_INFERNO:
            case AT_SKILL_INFERNO_STR:
            case AT_SKILL_INFERNO_STR_MG:
                SetAction(so, PLAYER_SKILL_INFERNO);
                break;
            case AT_SKILL_TWISTING_SLASH:
            case AT_SKILL_TWISTING_SLASH_STR:
            case AT_SKILL_TWISTING_SLASH_MASTERY:
            case AT_SKILL_TWISTING_SLASH_STR_MG:
#ifdef YDG_ADD_SKILL_RIDING_ANIMATIONS
                switch (sc->Helper.Type)
                {
                case MODEL_HORN_OF_UNIRIA:
                    SetAction(so, PLAYER_ATTACK_SKILL_WHEEL_UNI);
                    break;
                case MODEL_HORN_OF_DINORANT:
                    SetAction(so, PLAYER_ATTACK_SKILL_WHEEL_DINO);
                    break;
                case MODEL_HORN_OF_FENRIR:
                    SetAction(so, PLAYER_ATTACK_SKILL_WHEEL_FENRIR);
                    break;
                default:
                    SetAction(so, PLAYER_ATTACK_SKILL_WHEEL);
                    break;
                }
#else  // YDG_ADD_SKILL_RIDING_ANIMATIONS
                SetAction(so, PLAYER_ATTACK_SKILL_WHEEL);
#endif // YDG_ADD_SKILL_RIDING_ANIMATIONS
                break;

            case AT_SKILL_FIRE_SCREAM:
            case AT_SKILL_FIRE_SCREAM_STR:
            {
                if (sc->Helper.Type == MODEL_HORN_OF_FENRIR)
                {
                    SetAction(so, PLAYER_FENRIR_ATTACK_DARKLORD_STRIKE);
                }
                else if ((sc->Helper.Type >= MODEL_HORN_OF_UNIRIA) && (sc->Helper.Type <= MODEL_DARK_HORSE_ITEM))
                {
                    SetAction(so, PLAYER_ATTACK_RIDE_STRIKE);
                }
                else
                {
                    SetAction(so, PLAYER_ATTACK_STRIKE);
                }
                PlayBuffer(SOUND_FIRE_SCREAM);
            }
            break;

            case AT_SKILL_THUNDER_STRIKE:
                if (sc->Helper.Type == MODEL_HORN_OF_FENRIR)
                    SetAction(so, PLAYER_FENRIR_ATTACK_DARKLORD_FLASH);
                else
                    SetAction(so, PLAYER_SKILL_FLASH);
                break;
            case AT_SKILL_EARTHSHAKE:
            case AT_SKILL_EARTHSHAKE_STR:
            case AT_SKILL_EARTHSHAKE_MASTERY:
                SetAction(so, PLAYER_ATTACK_DARKHORSE);
                PlayBuffer(SOUND_EARTH_QUAKE);
                break;
            case AT_SKILL_RAGEFUL_BLOW:
            case AT_SKILL_RAGEFUL_BLOW_STR:
            case AT_SKILL_RAGEFUL_BLOW_MASTERY:

                SetAction(so, PLAYER_ATTACK_SKILL_FURY_STRIKE);
                break;
            case AT_SKILL_STRIKE_OF_DESTRUCTION:
            case AT_SKILL_STRIKE_OF_DESTRUCTION_STR:
                SetAction(so, PLAYER_SKILL_BLOW_OF_DESTRUCTION);
                break;
            case AT_SKILL_IMPALE:
                if (sc->Helper.Type == MODEL_HORN_OF_FENRIR)
                    SetAction(so, PLAYER_FENRIR_ATTACK_SPEAR);
                else
                    SetAction(so, PLAYER_ATTACK_SKILL_SPEAR);
                break;
            case AT_SKILL_FIRE_SLASH:
            case AT_SKILL_FIRE_SLASH_STR:
#ifdef YDG_ADD_SKILL_RIDING_ANIMATIONS
                switch (sc->Helper.Type)
                {
                case MODEL_HORN_OF_UNIRIA:
                    SetAction(so, PLAYER_ATTACK_SKILL_WHEEL_UNI);
                    break;
                case MODEL_HORN_OF_DINORANT:
                    SetAction(so, PLAYER_ATTACK_SKILL_WHEEL_DINO);
                    break;
                case MODEL_HORN_OF_FENRIR:
                    SetAction(so, PLAYER_ATTACK_SKILL_WHEEL_FENRIR);
                    break;
                default:
                    SetAction(so, PLAYER_ATTACK_SKILL_WHEEL);
                    break;
                }
#else  // YDG_ADD_SKILL_RIDING_ANIMATIONS
                SetAction(so, PLAYER_ATTACK_SKILL_WHEEL);
#endif // YDG_ADD_SKILL_RIDING_ANIMATIONS
                break;
            case AT_SKILL_POWER_SLASH:
            case AT_SKILL_POWER_SLASH_STR:
                SetAction(so, PLAYER_ATTACK_TWO_HAND_SWORD_TWO);
                break;
            case AT_SKILL_DEATHSTAB:
            case AT_SKILL_DEATHSTAB_STR:
                SetAction(so, PLAYER_ATTACK_DEATHSTAB);
                break;

            case AT_SKILL_STUN:
                SetAction(so, PLAYER_SKILL_VITALITY);
                break;

            case AT_SKILL_INVISIBLE:
                SetAction(so, PLAYER_SKILL_VITALITY);
                break;

            case AT_SKILL_PLASMA_STORM_FENRIR:
                SetAction_Fenrir_Skill(sc, so);
                break;
            case AT_SKILL_CHAOTIC_DISEIER:
            {
                if (sc->Helper.Type == MODEL_HORN_OF_FENRIR)
                {
                    SetAction(&sc->Object, PLAYER_FENRIR_ATTACK_DARKLORD_STRIKE);
                }
                else if ((sc->Helper.Type >= MODEL_HORN_OF_UNIRIA) && (sc->Helper.Type <= MODEL_DARK_HORSE_ITEM))
                {
                    SetAction(&sc->Object, PLAYER_ATTACK_RIDE_STRIKE);
                }
                else
                {
                    SetAction(&sc->Object, PLAYER_ATTACK_STRIKE);
                }

                OBJECT* o = so;
                vec3_t Light, Position, P, dp;

                float Matrix[3][4];
                Vector(0.f, -20.f, 0.f, P);
                Vector(0.f, 0.f, 0.f, P);
                AngleMatrix(o->Angle, Matrix);
                VectorRotate(P, Matrix, dp);
                VectorAdd(dp, o->Position, Position);

                Vector(0.5f, 0.5f, 0.5f, Light);
                for (int i = 0; i < 5; ++i)
                {
                    CreateEffect(BITMAP_SHINY + 6, Position, o->Angle, Light, 3, o, -1, 0, 0, 0, 0.5f);
                }

                VectorCopy(o->Position, Position);

                for (int i = 0; i < 8; i++)
                {
                    Position[0] = (o->Position[0] - 119.f) + (float)(Random::Rand() % 240);
                    Position[2] = (o->Position[2] + 49.f) + (float)(Random::Rand() % 60);
                    CreateJoint(BITMAP_2LINE_GHOST, Position, o->Position, o->Angle, 0, o, 20.f, o->PKKey, 0,
                                o->m_bySkillSerialNum);
                }
                if (sc == Hero && SelectedCharacter != -1)
                {
                    vec3_t Pos;
                    CHARACTER* st = &CharactersClient[SelectedCharacter];
                    VectorCopy(st->Object.Position, Pos);
                    CreateBomb(Pos, true);
                }
                PlayBuffer(SOUND_SKILL_CAOTIC);
            }
            break;
            case AT_SKILL_MULTI_SHOT:
            {
                SetPlayerBow(sc);
                OBJECT* o = so;
                vec3_t Light, Position, P, dp;

                float Matrix[3][4];
                Vector(0.f, 20.f, 0.f, P);
                AngleMatrix(o->Angle, Matrix);
                VectorRotate(P, Matrix, dp);
                VectorAdd(dp, o->Position, Position);
                Vector(0.8f, 0.9f, 1.6f, Light);
                CreateEffect(MODEL_MULTI_SHOT3, Position, o->Angle, Light, 0);
                CreateEffect(MODEL_MULTI_SHOT3, Position, o->Angle, Light, 0);

                Vector(0.f, -20.f, 0.f, P);
                Vector(0.f, 0.f, 0.f, P);
                AngleMatrix(o->Angle, Matrix);
                VectorRotate(P, Matrix, dp);
                VectorAdd(dp, o->Position, Position);

                CreateEffect(MODEL_MULTI_SHOT1, Position, o->Angle, Light, 0);
                CreateEffect(MODEL_MULTI_SHOT1, Position, o->Angle, Light, 0);
                CreateEffect(MODEL_MULTI_SHOT1, Position, o->Angle, Light, 0);

                Vector(0.f, 20.f, 0.f, P);
                AngleMatrix(o->Angle, Matrix);
                VectorRotate(P, Matrix, dp);
                VectorAdd(dp, o->Position, Position);
                CreateEffect(MODEL_MULTI_SHOT2, Position, o->Angle, Light, 0);
                CreateEffect(MODEL_MULTI_SHOT2, Position, o->Angle, Light, 0);

                Vector(0.f, -120.f, 145.f, P);
                AngleMatrix(o->Angle, Matrix);
                VectorRotate(P, Matrix, dp);
                VectorAdd(dp, o->Position, Position);

                short Key = -1;
                for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
                {
                    CHARACTER* tc = &CharactersClient[i];
                    if (tc == sc)
                    {
                        Key = i;
                        break;
                    }
                }

                CreateEffect(MODEL_BLADE_SKILL, Position, o->Angle, Light, 1, o, Key);
            }
            break;
            case AT_SKILL_RECOVER:
            {
                //			OBJECT* o = so;
                vec3_t Light, Position, P, dp;
                vec3_t vFirePosition;

                float Matrix[3][4];

                OBJECT* o = so;

                Vector(0.4f, 0.6f, 1.f, Light);
                Vector(0.f, 0.f, 0.f, P);
                AngleMatrix(o->Angle, Matrix);
                VectorRotate(P, Matrix, dp);
                VectorAdd(dp, o->Position, Position);
                Position[2] += 130;
                VectorCopy(o->Position, Position);
                for (int i = 0; i < 19; ++i)
                {
                    CreateJoint(BITMAP_FLARE, Position, Position, o->Angle, 47, o, 40, 2);
                }
                Vector(0.3f, 0.2f, 0.1f, Light);
                CreateEffect(MODEL_SUMMON, Position, o->Angle, Light, 0);
                CreateEffect(BITMAP_TWLIGHT, Position, o->Angle, Light, 0);
                CreateEffect(BITMAP_TWLIGHT, Position, o->Angle, Light, 1);
                CreateEffect(BITMAP_TWLIGHT, Position, o->Angle, Light, 2);

                for (int i = 0; i < 2; ++i)
                {
                    int iNumBones = Models[o->Type].NumBones;
                    Models[o->Type].TransformByObjectBone(vFirePosition, o, Random::Rand() % iNumBones);
                    CreateEffect(BITMAP_FLARE, vFirePosition, o->Angle, Light, 3);
                }
                PlayBuffer(SOUND_SKILL_RECOVER);
            }
            break;
            case AT_SKILL_ALICE_LIGHTNINGORB:
            {
                switch (sc->Helper.Type)
                {
                case MODEL_HORN_OF_UNIRIA:
                    SetAction(so, PLAYER_SKILL_LIGHTNING_ORB_UNI);
                    break;
                case MODEL_HORN_OF_DINORANT:
                    SetAction(so, PLAYER_SKILL_LIGHTNING_ORB_DINO);
                    break;
                case MODEL_HORN_OF_FENRIR:
                    SetAction(so, PLAYER_SKILL_LIGHTNING_ORB_FENRIR);
                    break;
                default:
                    SetAction(so, PLAYER_SKILL_LIGHTNING_ORB);
                    break;
                }
            }
            break;
            case AT_SKILL_ALICE_DRAINLIFE:
            case AT_SKILL_ALICE_DRAINLIFE_STR:
            {
                switch (sc->Helper.Type)
                {
                case MODEL_HORN_OF_UNIRIA:
                    SetAction(so, PLAYER_SKILL_DRAIN_LIFE_UNI);
                    break;
                case MODEL_HORN_OF_DINORANT:
                    SetAction(so, PLAYER_SKILL_DRAIN_LIFE_DINO);
                    break;
                case MODEL_HORN_OF_FENRIR:
                    SetAction(so, PLAYER_SKILL_DRAIN_LIFE_FENRIR);
                    break;
                default:
                    SetAction(so, PLAYER_SKILL_DRAIN_LIFE);
                    break;
                }
            }
            break;
            case AT_SKILL_ALICE_WEAKNESS:
            case AT_SKILL_ALICE_ENERVATION:
                switch (sc->Helper.Type)
                {
                case MODEL_HORN_OF_UNIRIA:
                    SetAction(so, PLAYER_SKILL_SLEEP_UNI);
                    break;
                case MODEL_HORN_OF_DINORANT:
                    SetAction(so, PLAYER_SKILL_SLEEP_DINO);
                    break;
                case MODEL_HORN_OF_FENRIR:
                    SetAction(so, PLAYER_SKILL_SLEEP_FENRIR);
                    break;
                default:
                    SetAction(so, PLAYER_SKILL_SLEEP);
                    break;
                }
                break;

            case AT_SKILL_SUMMON_EXPLOSION:
            case AT_SKILL_SUMMON_REQUIEM:
            case AT_SKILL_SUMMON_POLLUTION:
            {
                g_SummonSystem.CastSummonSkill(MagicNumber, sc, so, Data->PositionX, Data->PositionY);
            }
            break;
            case AT_SKILL_FLAME_STRIKE:
                SetAction(so, PLAYER_SKILL_FLAMESTRIKE);
                break;
            case AT_SKILL_GIGANTIC_STORM:
                SetAction(so, PLAYER_SKILL_GIGANTICSTORM);
                break;

            case AT_SKILL_LIGHTNING_SHOCK:
            case AT_SKILL_LIGHTNING_SHOCK_STR:
                SetAction(so, PLAYER_SKILL_LIGHTNING_SHOCK);
                break;
            case AT_SKILL_DRAGON_ROAR:
            case AT_SKILL_DRAGON_ROAR_STR:
            {
                if (sc != Hero)
                    g_CMonkSystem.RageCreateEffect(so, MagicNumber);

                g_CMonkSystem.SetRageSkillAni(MagicNumber, so);
            }
            break;
            default:
                SetPlayerMagic(sc);
                break;
            }
            so->AnimationFrame = 0;
        }
    }
    else
    {
        SetPlayerAttack(sc);
        so->AnimationFrame = 0;
    }
    sc->AttackTime = 1;
    sc->TargetCharacter = -1;
    sc->AttackFlag = ATTACK_FAIL;
    sc->SkillX = Data->PositionX;
    sc->SkillY = Data->PositionY;

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x1E [ReceiveMagicContinue(%d)]", MagicNumber);

    return (TRUE);
}

// ChainLightning
void ReceiveChainMagic(const BYTE* ReceiveBuffer)
{
    auto pPacketData = (LPPRECEIVE_CHAIN_MAGIC)ReceiveBuffer;

    CHARACTER* pSourceChar = &CharactersClient[FindCharacterIndex(pPacketData->wUserIndex)];
    OBJECT* pSourceObject = &pSourceChar->Object;
    OBJECT* pTempObject = nullptr;

    // SetAction(pSourceObject, PLAYER_SKILL_CHAIN_LIGHTNING);

    switch (pSourceChar->Helper.Type)
    {
    case MODEL_HORN_OF_UNIRIA:
        SetAction(pSourceObject, PLAYER_SKILL_CHAIN_LIGHTNING_UNI);
        break;
    case MODEL_HORN_OF_DINORANT:
        SetAction(pSourceObject, PLAYER_SKILL_CHAIN_LIGHTNING_DINO);
        break;
    case MODEL_HORN_OF_FENRIR:
        SetAction(pSourceObject, PLAYER_SKILL_CHAIN_LIGHTNING_FENRIR);
        break;
    default:
        SetAction(pSourceObject, PLAYER_SKILL_CHAIN_LIGHTNING);
        break;
    }

    pSourceChar->Skill = ((WORD)(pPacketData->MagicH) << 8) + pPacketData->MagicL;

    pTempObject = pSourceObject;

    int iOffset = sizeof(PRECEIVE_CHAIN_MAGIC);
    for (int i = 0; i < (int)(pPacketData->byCount); i++)
    {
        auto pPacketData2 = (LPPRECEIVE_CHAIN_MAGIC_OBJECT)(ReceiveBuffer + iOffset);
        CHARACTER* pTargetChar = &CharactersClient[FindCharacterIndex(pPacketData2->wTargetIndex)];
        OBJECT* pTargetObject = &pTargetChar->Object;

        if (pTempObject != pTargetObject && pTargetObject != nullptr && pTargetObject->Live == true)
        {
            vec3_t vAngle;
            Vector(-60.f, 0.f, pSourceObject->Angle[2], vAngle);

            // SetPlayerStop(pTargetChar);

            CreateEffect(MODEL_CHAIN_LIGHTNING, pSourceObject->Position, vAngle, pSourceObject->Light, i, pTempObject,
                         -1, 0, 0, 0, 0.f, pPacketData2->wTargetIndex);
        }

        pTempObject = pTargetObject;

        iOffset += sizeof(PRECEIVE_CHAIN_MAGIC_OBJECT);
    }
}

void ReceiveMagicPosition(const BYTE* ReceiveBuffer, int Size)
{
    auto Data = (LPPRECEIVE_MAGIC_POSITIONS)ReceiveBuffer;
    int SourceKey = ((int)(Data->KeyH) << 8) + Data->KeyL;
    WORD MagicNumber = ((WORD)(Data->MagicH) << 8) + Data->MagicL;
    int Index = FindCharacterIndex(SourceKey);
    AttackPlayer = Index;

    CHARACTER* c = &CharactersClient[Index];
    OBJECT* o = &c->Object;
    // The skill's sounds play for the caster (Q-SM13).
    std::optional<Audio::ScopedSoundPlace> casterPlace;
    Audio::PlaceCharacter(casterPlace, *c);
    CreateMagicShiny(c);
    PlayBuffer(SOUND_MAGIC);
    SetAction(o, PLAYER_SKILL_HELL);
    c->Skill = MagicNumber;
    c->AttackTime = 1;

    int Offset = sizeof(PRECEIVE_MAGIC_POSITIONS);
    for (int i = 0; i < Data->Count; i++)
    {
        auto Data2 = (LPPRECEIVE_MAGIC_POSITION)(ReceiveBuffer + Offset);
        int TargetKey = ((int)(Data2->KeyH) << 8) + Data2->KeyL;
        CHARACTER* tc = &CharactersClient[FindCharacterIndex(TargetKey)];
        OBJECT* to = &tc->Object;
        if (Random::Rand() % 2 == 0)
            SetPlayerShock(tc, tc->Hit);
        if (tc->Hit > 0)
        {
            vec3_t Light;
            Vector(1.f, 0.6f, 0.f, Light);
            CreatePoint(to->Position, tc->Hit, Light);
            if (TargetKey == HeroKey)
            {
                if (tc->Hit >= CharacterAttribute->Life)
                    CharacterAttribute->Life = 0;
                else
                    CharacterAttribute->Life -= tc->Hit;
            }
        }
        Offset += sizeof(PRECEIVE_MAGIC_POSITION);
    }
}

void ReceiveSkillCount(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_EX_SKILL_COUNT)ReceiveBuffer;
    int TargetKey = ((int)(Data->KeyH) << 8) + Data->KeyL;
    CHARACTER* tc = &CharactersClient[FindCharacterIndex(TargetKey)];
    OBJECT* to = &tc->Object;

    switch (Data->m_byType)
    {
    case AT_SKILL_NOVA_BEGIN:
        break;

    case AT_SKILL_NOVA:
        to->m_bySkillCount = Data->m_byCount;
        break;
    }
}

BOOL ReceiveDieExp(const BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    auto Data = (LPPRECEIVE_DIE)ReceiveBuffer;
    int Key = ((int)(Data->KeyH) << 8) + Data->KeyL;
    DWORD Exp = ((DWORD)(Data->ExpH) << 8) + Data->ExpL;
    int Damage = ((int)(Data->DamageH) << 8) + Data->DamageL;
    int Success = (Key >> 15);
    Key &= 0x7FFF;

    int Index = FindCharacterIndex(Key);
    CHARACTER* c = &CharactersClient[Index];
    OBJECT* o = &c->Object;
    vec3_t Light;
    Vector(1.f, 0.6f, 0.f, Light);
    if (Success)
    {
        SetPlayerDie(c);
        CreatePoint(o->Position, Damage, Light);
    }
    else
    {
        Hero->AttackFlag = ATTACK_DIE;
        Hero->Damage = Damage;
        Hero->TargetCharacter = Index;
        CreatePoint(o->Position, Damage, Light);
    }
    c->Dead = 1;
    c->Movement = false;

    App::Control::Events::RecordDeathOf(Key, HeroKey);
    App::Control::Events::RecordExperienceGain(Exp, Damage);

    if (gCharacterManager.IsMasterExperienceActive(CharacterAttribute->Class, CharacterAttribute->Level) == true)
    {
        UI::Hud::ShowExperienceGain(Master_Level_Data.lMasterLevel_Experince, Exp, true);

        const auto lowerBound = GetMasterLowerBound(Master_Level_Data.nMLevel);
        const auto upperBound = Master_Level_Data.lNext_MasterLevel_Experince;
        const auto currentExperience =
            ClampToInterval(Master_Level_Data.lMasterLevel_Experince, lowerBound, upperBound);
        const auto addedExperience = static_cast<int64_t>(Exp);
        Master_Level_Data.lMasterLevel_Experince = ClampToInterval(
            SaturatingAddToUpper(currentExperience, addedExperience, upperBound), lowerBound, upperBound);
    }
    else
    {
        UI::Hud::ShowExperienceGain(CharacterAttribute->Experience, Exp, false);

        const auto lowerBound = GetNormalLowerBound(CharacterAttribute->Level);
        const auto upperBound = CharacterAttribute->NextExperience;
        const auto currentExperience = ClampToInterval(CharacterAttribute->Experience, lowerBound, upperBound);
        const auto addedExperience = static_cast<uint64_t>(Exp);
        CharacterAttribute->Experience = ClampToInterval(
            SaturatingAddToUpper(currentExperience, addedExperience, upperBound), lowerBound, upperBound);
    }

    if (Exp > 0)
    {
        wchar_t Text[100];
        if (gCharacterManager.IsMasterExperienceActive(CharacterAttribute->Class, CharacterAttribute->Level) == true)
        {
            mu_swprintf(Text, I18N::Game::MasterEXPAchievementD, Exp);
        }
        else
            mu_swprintf(Text, I18N::Game::ObtainedDExp, Exp);
        UI::Chat::PostSystem(Text, mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }

#ifdef CONSOLE_DEBUG
    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x16 [ReceiveDieExp : %d]", Exp);
#endif // CONSOLE_DEBUG

    return (TRUE);
}

BOOL ReceiveDieExpLarge(const BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    auto Data = (LPPRECEIVE_EXP_EXTENDED)ReceiveBuffer;

    auto addedExperience = Data->AddedExperience;
    auto damageOfLastHit = Data->DamageOfLastHit;
    auto experienceType = Data->ExperienceType;
    auto killedId = Data->KilledObjectId;
    auto killerId = Data->KillerObjectId;

    int Index = FindCharacterIndex(killedId);
    CHARACTER* killedObject = &CharactersClient[Index];
    OBJECT* o = &killedObject->Object;
    vec3_t Light;
    Vector(1.f, 0.6f, 0.f, Light);
    if (Hero->Key == killerId)
    {
        Hero->AttackFlag = ATTACK_DIE;
        Hero->Damage = damageOfLastHit;
        Hero->TargetCharacter = Index;
    }
    else
    {
        SetPlayerDie(killedObject);
    }

    if (damageOfLastHit > 0)
    {
        CreatePoint(o->Position, damageOfLastHit, Light);
    }

    killedObject->Dead = 1;
    killedObject->Movement = false;

    switch (experienceType)
    {
    case eExperienceType_MaxLevelReached:
        // TODO: show message "You already reached maximum Level."
        UI::Chat::PostSystem(L"You already reached maximum Level.", mu::ui::window::TYPE_SYSTEM_MESSAGE);
        return TRUE;
    case eExperienceType_MaxMasterLevelReached:
        // TODO: show message "You already reached maximum master Level."
        UI::Chat::PostSystem(L"You already reached maximum master Level.", mu::ui::window::TYPE_SYSTEM_MESSAGE);
        return TRUE;
    case eExperienceType_MonsterLevelTooLowForMasterExperience:
        // TODO: You need to kill stronger monsters to gain master experience.
        UI::Chat::PostSystem(L"You need to kill stronger monsters to gain master experience.",
                                 mu::ui::window::TYPE_SYSTEM_MESSAGE);
        return TRUE;
    }

    if (addedExperience == 0)
    {
        return TRUE;
    }

    if (experienceType == eExperienceType_Master)
    {
        UI::Hud::ShowExperienceGain(Master_Level_Data.lMasterLevel_Experince, addedExperience, true);

        const auto lowerBound = GetMasterLowerBound(Master_Level_Data.nMLevel);
        const auto upperBound = Master_Level_Data.lNext_MasterLevel_Experince;
        const auto currentExperience =
            ClampToInterval(Master_Level_Data.lMasterLevel_Experince, lowerBound, upperBound);
        Master_Level_Data.lMasterLevel_Experince =
            ClampToInterval(SaturatingAddToUpper(currentExperience, static_cast<int64_t>(addedExperience), upperBound),
                            lowerBound, upperBound);
    }
    else
    {
        UI::Hud::ShowExperienceGain(CharacterAttribute->Experience, addedExperience, false);

        const auto lowerBound = GetNormalLowerBound(CharacterAttribute->Level);
        const auto upperBound = CharacterAttribute->NextExperience;
        const auto currentExperience = ClampToInterval(CharacterAttribute->Experience, lowerBound, upperBound);
        CharacterAttribute->Experience =
            ClampToInterval(SaturatingAddToUpper(currentExperience, static_cast<uint64_t>(addedExperience), upperBound),
                            lowerBound, upperBound);
    }

    if (addedExperience > 0)
    {
        wchar_t Text[100];

        if (experienceType == eExperienceType_Master)
        {
            mu_swprintf(Text, I18N::Game::MasterEXPAchievementD, addedExperience);
        }
        else
        {
            mu_swprintf(Text, I18N::Game::ObtainedDExp, addedExperience);
        }

        UI::Chat::PostSystem(Text, mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }

    return TRUE;
}

void FallingStartCharacter(CHARACTER* c, OBJECT* o)
{
    auto positionX = (BYTE)(o->Position[0] / TERRAIN_SCALE);
    auto positionY = (BYTE)(o->Position[1] / TERRAIN_SCALE);
    int WallIndex = TERRAIN_INDEX_REPEAT(positionX, positionY);
    int Wall = TerrainWall[WallIndex] & TW_ACTION;

    o->m_bActionStart = false;

    if (gMapManager.InChaosCastle() == true && (TerrainWall[WallIndex] & TW_NOGROUND) == TW_NOGROUND)
    {
        c->StormTime = 0;
        o->m_bActionStart = true;
        o->Gravity = Random::Rand() % 10 + 10.f;
        o->Velocity -= Random::Rand() % 3 + 3.f;

        Vector(0.f, 0.f, 1.f, o->Direction);
        VectorCopy(o->Position, o->m_vDeadPosition);

        PlayBuffer(SOUND_CHAOS_FALLING);
    }
    else if (Wall == TW_ACTION)
    {
        c->StormTime = 0;
        o->m_bActionStart = true;
        o->Gravity = Random::Rand() % 10 + 10.f;
        o->Velocity = Random::Rand() % 20 + 20.f;
        float angle = Random::Rand() % 10 + 85.f;

        if ((TerrainWall[WallIndex + 1] & TW_NOGROUND) == TW_NOGROUND)
        {
            Vector(0.f, 0.f, -angle, o->m_vDownAngle);
        }
        else if ((TerrainWall[WallIndex - 1] & TW_NOGROUND) == TW_NOGROUND)
        {
            Vector(0.f, 0.f, angle, o->m_vDownAngle);
        }

        o->Angle[2] = o->m_vDownAngle[2];
        Vector(Random::Rand() % 6 + 8.f, -Random::Rand() % 2 + 13.f, 5.f, o->Direction);
        VectorCopy(o->Position, o->m_vDeadPosition);
    }

    if (c == Hero)
    {
        matchEvent::ClearMatchInfo();
    }
}

void ReceiveDie(const BYTE* ReceiveBuffer, int Size)
{
    auto Data = (LPPHEADER_DEFAULT_DIE)ReceiveBuffer;

    int Key = ((int)(Data->KeyH) << 8) + Data->KeyL;

    int Index = FindCharacterIndex(Key);

    CHARACTER* c = &CharactersClient[Index];
    OBJECT* o = &c->Object;
    c->Dead = 1;
    c->Movement = false;

    WORD SkillType = ((int)(Data->MagicH) << 8) + Data->MagicL;

    c->m_byDieType = SkillType;

    App::Control::Events::RecordDeathOf(Key, -1);

    if (gMapManager.InBloodCastle() == true)
    {
        FallingStartCharacter(c, o);
    }
    else if (gMapManager.InChaosCastle() == true)
    {
        FallingStartCharacter(c, o);
    }
    else
    {
        if (c == Hero && g_PortalMgr.IsPortalUsable())
        {
            g_PortalMgr.SaveRevivePosition();
        }

        o->m_bActionStart = false;

        switch (SkillType)
        {
        case AT_SKILL_NOVA:
        case AT_SKILL_COMBO:
            o->m_bActionStart = true;
            c->StormTime = 0;
            o->Velocity = (Random::Rand() % 5 + 10.f) * 0.1f;
            o->m_bySkillCount = 0;

            Vector(0.f, Random::Rand() % 15 + 40.f, 0.f, o->Direction);
            VectorCopy(o->Position, o->m_vDeadPosition);
            break;
        }

        if (SkillType == AT_SKILL_NOVA || SkillType == AT_SKILL_COMBO)
        {
            int TKey = ((int)(Data->TKeyH) << 8) + Data->TKeyL;
            int TIndex = FindCharacterIndex(TKey);
            CHARACTER* tc = &CharactersClient[TIndex];
            OBJECT* to = &tc->Object;

            o->Angle[2] = CreateAngle2D(o->Position, to->Position);

            VectorCopy(o->Angle, o->HeadAngle);
        }
    }

    if (c == Hero)
    {
        MUHelper::g_MuHelper.TriggerStop();
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x17 [ReceiveDie(%d)]", Key);
}

void ReceiveCreateMoney(std::span<const BYTE> ReceiveBuffer)
{
    auto Data = safe_cast<PCREATE_MONEY>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    if (Data->Id < 0 || Data->Id >= MAX_ITEMS)
    {
        // we don't have a free place for it ...
        return;
    }

    vec3_t Position;
    Position[0] = (float)(Data->PositionX + 0.5f) * TERRAIN_SCALE;
    Position[1] = (float)(Data->PositionY + 0.5f) * TERRAIN_SCALE;

    CreateMoneyDrop(&Items[Data->Id], Data->Amount, Position, Data->IsFreshDrop);
    MUHelper::g_MuHelper.AddItem(Data->Id, {Data->PositionX, Data->PositionY});
    App::Control::Events::RecordDropAppeared(Data->Id);

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x20 [ReceiveCreateMoney]");
}

void ReceiveCreateItemViewportExtended(std::span<const BYTE> ReceiveBuffer)
{
    auto Data = safe_cast<PWHEADER_DEFAULT_WORD>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    int Offset = sizeof(PWHEADER_DEFAULT_WORD);
    for (int i = 0; i < Data->Value; i++)
    {
        auto itemStartData = safe_cast<PCREATE_ITEM_EXTENDED>(ReceiveBuffer.subspan(Offset));
        if (itemStartData == nullptr)
        {
            assert(false);
            return;
        }

        auto id = MAKEWORD(itemStartData->IdH, itemStartData->IdL) & 0x7FFF;
        auto isFreshDrop = (itemStartData->IdL & 0x80) > 0;
        if (id < 0 || id >= MAX_ITEMS)
        {
            // we don't have a free place for it ...
            continue;
        }

        Offset += 4;
        auto itemData = ReceiveBuffer.subspan(Offset);
        int length = CalcItemLength(itemData);
        itemData = itemData.subspan(0, length);

        auto params = ParseItemData(itemData);
        vec3_t Position;
        Position[0] = (float)(itemStartData->PositionX + 0.5f) * TERRAIN_SCALE;
        Position[1] = (float)(itemStartData->PositionY + 0.5f) * TERRAIN_SCALE;

        CreateItemDrop(&Items[id], params, Position, isFreshDrop);
        MUHelper::g_MuHelper.AddItem(id, {itemStartData->PositionX, itemStartData->PositionY});
        App::Control::Events::RecordDropAppeared(id);

        Offset += length;
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x20 [ReceiveCreateItemViewport]");
}

void ReceiveDeleteItemViewport(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPWHEADER_DEFAULT_WORD)ReceiveBuffer;
    int Offset = sizeof(PWHEADER_DEFAULT_WORD);
    for (int i = 0; i < Data->Value; i++)
    {
        auto Data2 = (LPPDELETE_CHARACTER)(ReceiveBuffer + Offset);
        int Key = ((int)(Data2->KeyH) << 8) + Data2->KeyL;
        const bool KeyInRange = Key >= 0 && Key < MAX_ITEMS;
        if (!KeyInRange)
            Key = 0;
        // Only a real slot is reported: the clamp above turns anything else
        // into slot 0, and announcing that as vanished would tell a
        // scripted caller a drop it is tracking is gone.
        if (KeyInRange)
            App::Control::Events::RecordDropVanished(Key, "gone");

        Items[Key].Object.Live = false;
        Offset += sizeof(PDELETE_CHARACTER);

        MUHelper::g_MuHelper.DeleteItem(Key);
    }
}

static const BYTE NOT_GET_ITEM = 0xff;
static const BYTE GET_ITEM_ZEN = 0xfe;
static const BYTE GET_ITEM_MULTI = 0xfd; // received when item was added in a stack

namespace
{
void RequestInventorySync()
{
    if (SocketClient != nullptr && SocketClient->ToGameServer() != nullptr)
    {
        SocketClient->ToGameServer()->SendInventoryRequest();
    }
}
} // namespace

extern int ItemKey;
void ReceiveGetItem(std::span<const BYTE> ReceiveBuffer)
{
    // Any reply answers the pending pick up, also one which can't be read:
    // otherwise no further pick up is sent until the next login.
    SendGetItem = -1;

    auto Data = safe_cast<PHEADER_DEFAULT>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    if (Data->Value == NOT_GET_ITEM)
    {
    }
    else
    {
        if (Data->Value == GET_ITEM_ZEN && ReceiveBuffer.size() < sizeof(PRECEIVE_INVENTORY_MONEY))
        {
            // Without the amount it is a refusal: OpenMU sends it when the
            // pile doesn't fit into the inventory money.
        }
        else if (Data->Value == GET_ITEM_ZEN)
        {
            auto Data2 = safe_cast<PRECEIVE_INVENTORY_MONEY>(ReceiveBuffer);
            if (Data2 == nullptr)
            {
                assert(false);
                return;
            }

            wchar_t szMessage[128];
            int backupGold = CharacterMachine->Gold;
            CharacterMachine->Gold =
                (Data2->Money[0] << 24) + (Data2->Money[1] << 16) + (Data2->Money[2] << 8) + (Data2->Money[3]);

            int getGold = CharacterMachine->Gold - backupGold;

            if (getGold > 0)
            {
                mu_swprintf(szMessage, L"%d %ls %ls", getGold, I18N::Game::Zen, I18N::Game::Obtained);
                UI::Chat::PostSystem(szMessage, mu::ui::window::TYPE_SYSTEM_MESSAGE);
                // Zen picked up sounds like a picked-up item; the original
                // played nothing (Q-SM12).
                PlayBuffer(SOUND_GET_ITEM01, &Hero->Object);
            }
        }
        else
        {
            const ITEM* pickedItem = &Items[ItemKey].Item;
            bool shouldResyncInventory = false;
            auto itemIndex = Data->Value;
            if (itemIndex != GET_ITEM_MULTI)
            {
                if (safe_cast<PRECEIVE_GET_ITEM_EXTENDED>(ReceiveBuffer) == nullptr)
                {
                    assert(false);
                    return;
                }

                auto offset = sizeof(PBMSG_HEADER) + 1;
                auto itemData = ReceiveBuffer.subspan(offset);
                int length = CalcItemLength(itemData);
                itemData = itemData.subspan(0, length);

                if (IsPlayerInventorySlot(itemIndex))
                {
                    if (UI::Inventory::InsertItem(itemIndex, itemData))
                    {
                        pickedItem = UI::Inventory::FindPlayerItem(itemIndex);
                    }
                    else
                    {
                        shouldResyncInventory = true;
                    }
                }
            }

            if (shouldResyncInventory)
            {
                RequestInventorySync();
            }

            wchar_t szItem[64] = {
                0,
            };
            int level = pickedItem->Level;
            GetItemName(pickedItem->Type, level, szItem);

            wchar_t szMessage[128];
            mu_swprintf(szMessage, L"%ls %ls", szItem, I18N::Game::Obtained);
            UI::Chat::PostSystem(szMessage, mu::ui::window::TYPE_SYSTEM_MESSAGE);

            int Type = pickedItem->Type;
            if (GameLogic::Items::IsJewelItem(pickedItem))
                PlayBuffer(SOUND_JEWEL01, &Hero->Object);
            else if (Type == ITEM_GEMSTONE)
                PlayBuffer(SOUND_JEWEL02, &Hero->Object);
            else
                PlayBuffer(SOUND_GET_ITEM01, &Hero->Object);
        }
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x22 [ReceiveGetItem(%d)]", Data->Value);
}

void ReceiveDropItem(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT_KEY)ReceiveBuffer;
    if (Data->KeyH)
    {
        UI::Inventory::RemoveDroppedItem(Data->KeyL);
        UI::Inventory::DiscardPickedItem();
    }
    else
    {
        UI::Inventory::RestorePickedItem();
    }

    SendDropItem = -1;
}

BOOL g_bPacketAfter_EquipmentItem = FALSE;
BYTE g_byPacketAfter_EquipmentItem[256];

void ReceiveTradeExit(const BYTE* ReceiveBuffer);

BOOL ReceiveEquipmentItemExtended(std::span<const BYTE> ReceiveBuffer)
{
    EquipmentItem = false;
    auto Data = safe_cast<PHEADER_DEFAULT_SUBCODE_ITEM_EXTENDED>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return false;
    }

    auto Offset = sizeof(PBMSG_HEADER) + 2;
    auto itemData = ReceiveBuffer.subspan(Offset);
    int length = CalcItemLength(itemData);
    itemData = itemData.subspan(0, length);

    if (Data->SubCode != 255)
    {
        const auto storageType = static_cast<STORAGE_TYPE>(Data->SubCode);
        int iSourceIndex = UI::Inventory::TransferSourceIndex();

        if (iSourceIndex >= MAX_MY_INVENTORY_EX_INDEX)
        {
            GameLogic::PersonalShop::ItemPrice price;
            if (GetPersonalItemPrice(iSourceIndex, price, g_IsPurchaseShop))
            {
                RemovePersonalItemPrice(iSourceIndex, g_IsPurchaseShop);
                if (Data->Index >= MAX_MY_INVENTORY_EX_INDEX)
                {
                    AddPersonalItemPrice(Data->Index, price, g_IsPurchaseShop);
                }
            }
        }

        if (storageType == STORAGE_TYPE::INVENTORY)
        {
            if (!UI::Inventory::ReceivePlayerTransfer(Data->Index, itemData))
            {
                RequestInventorySync();
            }
        }
        else if (storageType == STORAGE_TYPE::TRADE)
        {
            UI::Trade::OwnItemPlaced(Data->Index, itemData);
        }
        else if (storageType == STORAGE_TYPE::VAULT)
        {
            UI::Storage::VaultItemPlaced(Data->Index, itemData);
        }
        if (storageType == STORAGE_TYPE::CHAOS_MIX ||
            (storageType >= STORAGE_TYPE::TRAINER_MIX && storageType <= STORAGE_TYPE::DETACH_SOCKET_MIX))
        {
            UI::Mix::PlaceMovedItem(Data->Index, itemData);
        }
        else if (storageType == STORAGE_TYPE::LUCKYITEM_TRADE || storageType == STORAGE_TYPE::LUCKYITEM_REFINERY)
        {
            UI::Mix::LuckyItemResult(true, Data->Index, itemData);
        }

        PlayBuffer(SOUND_GET_ITEM01);
    }
    else
    {
        UI::Inventory::RejectTransfer();
    }

    if (g_bPacketAfter_EquipmentItem)
    {
        ReceiveTradeExit(g_byPacketAfter_EquipmentItem);
        g_bPacketAfter_EquipmentItem = FALSE;
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x24 [ReceiveEquipmentItem(%d %d)]", Data->SubCode, Data->Index);

    return (TRUE);
}

namespace
{
// The sound of an item which the player changed, e.g. with a jewel. An equipped item is only updated by the server,
// and so is a rented item which expired in the bag, so they play none.
void PlayModifiedItemSound(int itemindex)
{
    const ITEM* pItem = IsPlayerInventorySlot(itemindex) ? UI::Inventory::FindPlayerItem(itemindex) : nullptr;
    if (pItem == nullptr || GameLogic::Items::IsExpiredRental(pItem) || GambleSystem::Instance().IsGambleShop())
    {
        return;
    }

    if (pItem->Type == ITEM_LOST_MAP || pItem->Type == ITEM_POTION + 111)
    {
        PlayBuffer(SOUND_KUNDUN_ITEM_SOUND);
    }
    else
    {
        PlayBuffer(SOUND_JEWEL01);
    }
}
} // namespace

void ReceiveModifyItemExtended(std::span<const BYTE> ReceiveBuffer)
{
    auto Data = safe_cast<PHEADER_DEFAULT_SUBCODE_ITEM_EXTENDED>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    auto Offset = sizeof(PBMSG_HEADER) + 2;
    auto itemData = ReceiveBuffer.subspan(Offset);
    int length = CalcItemLength(itemData);
    itemData = itemData.subspan(0, length);

    int itemindex = Data->Index;
    // The answer to a use on this item (a jewel on a weapon), if one waits.
    GameLogic::Items::HeroPendingItemUses().Answered(itemindex);
    UI::Inventory::DiscardPickedItemUpdatedBy(itemindex);

    if (IsPlayerInventorySlot(itemindex) && UI::Inventory::FindPlayerItem(itemindex))
        UI::Inventory::RemoveItem(itemindex);

    bool shouldResyncInventory = false;
    if (IsPlayerInventorySlot(itemindex))
        shouldResyncInventory = !UI::Inventory::InsertItem(itemindex, itemData);
    else if (itemindex >= 0 && itemindex < MAX_EQUIPMENT_INDEX)
        // An equipped item changed, e.g. a rented one expired: it's equipped again, with the new data.
        shouldResyncInventory = !UI::Inventory::InsertItem(itemindex, itemData);

    if (shouldResyncInventory)
    {
        RequestInventorySync();
        return;
    }

    PlayModifiedItemSound(itemindex);
}

BOOL ReceiveTalk(const BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;

    UI::Windows::HideAll();

    if (UI::NpcWindowHandlers::Handle(Data->Value))
    {
        PlayBuffer(SOUND_CLICK01);
        PlayBuffer(SOUND_INTERFACE01);
        return (TRUE);
    }

    switch (Data->Value)
    {
    case 2:
        UI::Windows::Show(mu::ui::window::INTERFACE_STORAGE);
        break;

    case 3:
        g_MixRecipeMgr.SetMixType(SEASON3A::MIXTYPE_GOBLIN_NORMAL);
        UI::Windows::Show(mu::ui::window::INTERFACE_MIXINVENTORY);
        // BYTE *pbyChaosRate = ( &Data->Value) + 1;
        // int iDummyRate[6];	// 광장표 확률을 서버에서 받으나 사용하지 않고 버림
        // for ( int i = 0; i < 6; ++i)
        //	iDummyRate[i] = ( int)pbyChaosRate[i];	// 광장표 확률을 서버에서 받으나 사용하지 않고 버림(스크립트사용)
        break;

    case 4:
        UI::Windows::Show(mu::ui::window::INTERFACE_DEVILSQUARE);
        break;

    case 5:
        UI::Windows::OpenServerDivision();
        break;

    case 6:
        UI::Windows::Show(mu::ui::window::INTERFACE_BLOODCASTLE);
        break;

    case 7:
        mu::ui::window::ShowTrainerMenuDialog();
        break;

    case INDEX_NPC_LAHAP:
    {
        if (COMGEM::isAble())
        {
            UI::Windows::HideAll();
            mu::ui::window::ShowGemIntegrationMenuDialog();
        }
    }
    break;

    case 0x0C:
        UI::Windows::Show(mu::ui::window::INTERFACE_SENATUS);
        break;

    case 0x0D:
        SocketClient->ToGameServer()->SendCastleSiegeStatusRequest();
        break;
    case 0x11:
    {
        mu::ui::window::ShowElpisMenuDialog();
    }
    break;
    case 0x12:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines = {
            {I18N::Game::Warning2223, true, RGBA(255, 0, 0, 255)},
            {L" ", false},
            {I18N::Game::RefineryHasStartedRefineryIsA, true, RGBA(223, 191, 103, 255)},
        };
        cfg.onAccept = []
        {
            g_MixRecipeMgr.SetMixType(SEASON3A::MIXTYPE_OSBOURNE);
            UI::Windows::Show(mu::ui::window::INTERFACE_MIXINVENTORY);
        };
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    case 0x13:
    {
        g_MixRecipeMgr.SetMixType(SEASON3A::MIXTYPE_JERRIDON);
        UI::Windows::Show(mu::ui::window::INTERFACE_MIXINVENTORY);
    }
    break;
    case 0x14:
    {
        const BYTE* cursedtempleenterinfo = (&Data->Value) + 1;
        UI::CursedTemple::OpenEntryOffer(cursedtempleenterinfo[0], cursedtempleenterinfo[1]);
    }
    break;
    case 0x15:
    {
        g_MixRecipeMgr.SetMixType(SEASON3A::MIXTYPE_CHAOS_CARD);
        UI::Windows::Show(mu::ui::window::INTERFACE_MIXINVENTORY);
    }
    break;
    case 0x16:
    {
        g_MixRecipeMgr.SetMixType(SEASON3A::MIXTYPE_CHERRYBLOSSOM);
        UI::Windows::Show(mu::ui::window::INTERFACE_MIXINVENTORY);
    }
    break;
    case 0x17:
    {
        mu::ui::window::ShowSeedMasterMenuDialog();
    }
    break;
    case 0x18:
    {
        mu::ui::window::ShowSeedInvestigatorMenuDialog();
    }
    break;
    case 0x19:
    {
        mu::ui::window::ShowResetCharacterPointDialog();
    }
    break;
    case 0x20:
    {
        mu::ui::window::ShowDelgardoMainMenuDialog();
    }
    break;
    case 0x21:
    {
        UI::Windows::Show(mu::ui::window::INTERFACE_DUELWATCH);
    }
    break;
    case 0x22:
    {
        GambleSystem::Instance().SetGambleShop();
        UI::Windows::Show(mu::ui::window::INTERFACE_NPCSHOP);
    }
    break;
    case 0x23:
    {
        BYTE* pbtRemainTime = (&Data->Value) + 1;
        UI::Doppelganger::OpenEntry(*pbtRemainTime);
    }
    break;
    case 0x24:
    {
        UI::Windows::Show(mu::ui::window::INTERFACE_EMPIREGUARDIAN_NPC);
    }
    break;
    case 0x25:
    {
        UI::Windows::Show(mu::ui::window::INTERFACE_UNITEDMARKETPLACE_NPC_JULIA);
    }
    break;
    case 0x26:
    {
        mu::ui::window::ShowLuckyTradeMenuDialog();
    }
    break;
    default:
    {
        // Data->Value
        UI::Windows::Show(mu::ui::window::INTERFACE_NPCSHOP);
    }
    break;
    }
    PlayBuffer(SOUND_CLICK01);
    PlayBuffer(SOUND_INTERFACE01);
#ifndef FOR_WORK
#ifdef WINDOWMODE
    if (g_bUseWindowMode == FALSE)
    {
#endif // WINDOWMODE
        int x = 260 * MouseX / REFERENCE_WIDTH;
        SetCursorPos((x)*WindowWidth / REFERENCE_WIDTH, (MouseY)*WindowHeight / REFERENCE_HEIGHT);
#ifdef WINDOWMODE
    }
#endif // WINDOWMODE
#endif // FOR_WORK

    return (TRUE);
}

void ReceiveBuyExtended(const std::span<const BYTE> ReceiveBuffer)
{
    auto Data = safe_cast<PHEADER_DEFAULT_ITEM_EXTENDED_HEAD>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    constexpr BYTE BUY_FAILED = 0xFE;
    constexpr BYTE BUY_FAILED_SILENT = 0xFF;

    auto Offset = sizeof(PHEADER_DEFAULT_ITEM_EXTENDED_HEAD);
    auto itemData = ReceiveBuffer.subspan(Offset);
    if (!itemData.empty())
    {
        int length = CalcItemLength(itemData);
        itemData = itemData.subspan(0, length);
    }

    if (Data->Index == BUY_FAILED)
    {
        UI::Windows::HideAll();
        UI::Chat::PostChat(Hero->ID, I18N::Game::CannotBeTraded, mu::ui::window::TYPE_ERROR_MESSAGE);
    }
    else if (Data->Index == BUY_FAILED_SILENT)
    {
        // do nothing, error message is sent separately.
    }
    else
    {
        if (IsPlayerInventorySlot(Data->Index))
            UI::Inventory::InsertItem(Data->Index, itemData);

        PlayBuffer(SOUND_GET_ITEM01);
    }

    BuyCost = 0;

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x32 [ReceiveBuy(%d)]", Data->Index);
}

void ReceiveTradeYourInventoryExtended(std::span<const BYTE> ReceiveBuffer)
{
    auto Data = safe_cast<PHEADER_DEFAULT_ITEM_EXTENDED>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    auto Offset = sizeof(PBMSG_HEADER) + 1;
    auto itemData = ReceiveBuffer.subspan(Offset);
    int length = CalcItemLength(itemData);
    itemData = itemData.subspan(0, length);

    UI::Trade::PartnerItemAdded(Data->Index, itemData);
}

namespace
{
// The message a finished combination writes to the system log: a format and,
// where the format has a placeholder, the operation it names.
struct MixResultText
{
    const wchar_t* Format;
    const wchar_t* Operation;
};

MixResultText GetMixResultText(int mixType, bool succeeded)
{
    switch (mixType)
    {
    case SEASON3A::MIXTYPE_GOBLIN_NORMAL:
    case SEASON3A::MIXTYPE_GOBLIN_CHAOSITEM:
    case SEASON3A::MIXTYPE_GOBLIN_ADD380:
    case SEASON3A::MIXTYPE_EXTRACT_SEED:
    case SEASON3A::MIXTYPE_SEED_SPHERE:
        return {succeeded ? I18N::Game::ChaosCombinationHasSucceeded : I18N::Game::ChaosCombinationHasFailed, nullptr};
    case SEASON3A::MIXTYPE_OSBOURNE:
        return {succeeded ? I18N::Game::SWasSuccessful : I18N::Game::SHasFailed, I18N::Game::OperationRefining};
    case SEASON3A::MIXTYPE_JERRIDON:
        return {succeeded ? I18N::Game::SWasSuccessful : I18N::Game::SHasFailed, I18N::Game::OperationRestoring};
    case SEASON3A::MIXTYPE_ELPIS:
        return {succeeded ? I18N::Game::SWasSuccessful : I18N::Game::SHasFailed2112, I18N::Game::OperationRefining};
    case SEASON3A::MIXTYPE_CHAOS_CARD:
        return {succeeded ? I18N::Game::SWasSuccessful : I18N::Game::SHasFailed2112,
                I18N::Game::OperationChaosCardCombination};
    case SEASON3A::MIXTYPE_CHERRYBLOSSOM:
        return {succeeded ? I18N::Game::SWasSuccessful : I18N::Game::SHasFailed2112,
                I18N::Game::OperationCherryBlossomAssembly};
    default:
        return {nullptr, nullptr};
    }
}

void AddMixResultMessage(bool succeeded)
{
    const MixResultText text = GetMixResultText(g_MixRecipeMgr.GetMixInventoryType(), succeeded);
    if (text.Format == nullptr)
    {
        return;
    }

    const auto messageType = succeeded ? mu::ui::window::TYPE_SYSTEM_MESSAGE : mu::ui::window::TYPE_ERROR_MESSAGE;
    if (text.Operation == nullptr)
    {
        UI::Chat::PostSystem(text.Format, messageType);
        return;
    }

    wchar_t szText[256] = {};
    mu_swprintf(szText, text.Format, text.Operation);
    UI::Chat::PostSystem(szText, messageType);
}
} // namespace

void ReceiveMixExtended(std::span<const BYTE> ReceiveBuffer)
{
    auto Data = safe_cast<PHEADER_DEFAULT_ITEM_EXTENDED>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    auto Offset = sizeof(PBMSG_HEADER) + 1;
    auto itemData = ReceiveBuffer.subspan(Offset);
    int length = CalcItemLength(itemData);
    itemData = itemData.subspan(0, length);

    switch (Data->Index)
    {
    case 0:
    {
        if (UI::Mix::IsLuckyItemAwaiting(true))
        {
            UI::Mix::LuckyItemResult(false, Data->Index, {});
            break;
        }
        UI::Mix::SetFinished();
        AddMixResultMessage(false);
    }
    break;
    case 1:
    {
        if (UI::Mix::IsLuckyItemAwaiting(true))
        {
            UI::Mix::LuckyItemResult(true, 0, itemData);
            break;
        }
        UI::Mix::SetFinished();
        AddMixResultMessage(true);

        UI::Mix::ClearItems();
        UI::Mix::InsertItem(0, itemData);

        PlayBuffer(SOUND_MIX01);
        PlayBuffer(SOUND_JEWEL01);
    }
    break;
    case 2:
    case 0x0B:
    {
        UI::Mix::SetReady();
        UI::Chat::PostSystem(I18N::Game::NotEnoughZenToCombineItems, mu::ui::window::TYPE_ERROR_MESSAGE);
    }
    break;
    case 4:
        mu::ui::window::CreateOkMessageBox(I18N::Game::MustBeOverLevel10ToCombineTheInvitationToDevilSquare);
        UI::Mix::SetFinished();
        break;

    case 9:
        mu::ui::window::CreateOkMessageBox(I18N::Game::MustBeOverLevel15ToCombineACloakOfInvisibility);
        UI::Mix::SetFinished();
        break;

    case 100:
        UI::Mix::SetFinished();
        UI::Mix::ClearItems();
        UI::Mix::InsertItem(0, itemData);
        break;
    case 0x20:
        if (UI::Mix::IsLuckyItemAwaiting(false))
        {
            UI::Mix::LuckyItemResult(false, Data->Index, itemData);
        }
        break;
    case 3:
    case 5:
    case 7:
    case 8:
    case 0x0A:
    default:
        UI::Mix::SetFinished();
        break;
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x86 [ReceiveMix(%d)]", Data->Index);
}

void ReceiveSell(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_GOLD)ReceiveBuffer;
    if (Data->Flag != 0)
    {
        if (Data->Flag == 0xff)
        {
            UI::Inventory::RestorePickedItem();

            UI::Chat::PostChat(Hero->ID, I18N::Game::CannotBeSold, mu::ui::window::TYPE_ERROR_MESSAGE);
        }
        else if (Data->Flag == 0xfe)
        {
            UI::Windows::HideAll();

            UI::Chat::PostChat(Hero->ID, I18N::Game::CannotBeSold, mu::ui::window::TYPE_ERROR_MESSAGE);
        }
        else
        {
            UI::Inventory::DiscardPickedItem();

            CharacterMachine->Gold = Data->Gold;

            PlayBuffer(SOUND_GET_ITEM01);

            UI::Shop::NpcSaleFinished();
        }
    }
    else
    {
        UI::Inventory::RestorePickedItem();
    }

    UI::Shop::NpcSaleFinished();
}

void ReceiveRepair(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_REPAIR_GOLD)ReceiveBuffer;

    if (Data->Gold != 0)
    {
        CharacterMachine->Gold = Data->Gold;
        CharacterMachine->CalculateAll();
        PlayBuffer(SOUND_REPAIR);
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x34 [ReceiveRepair(%d)]", Data->Gold);
}

void ReceiveLevelUp(const BYTE* ReceiveBuffer, int Size)
{

    if (Size >= sizeof(PRECEIVE_LEVEL_UP_EXTENDED))
    {
        auto Data = (LPPRECEIVE_LEVEL_UP_EXTENDED)ReceiveBuffer;
        CharacterAttribute->Level = Data->Level;
        CharacterAttribute->LevelUpPoint = Data->LevelUpPoint;
        CharacterAttribute->LifeMax = Data->MaxLife;
        CharacterAttribute->ManaMax = Data->MaxMana;
        CharacterAttribute->Life = Data->MaxLife;
        CharacterAttribute->Mana = Data->MaxMana;

        // Character level changed, invalidate skill requirements cache
        gSkillManager.InvalidateSkillAttributeRequirementsCache();
        CharacterAttribute->ShieldMax = Data->MaxShield;
        CharacterAttribute->SkillManaMax = Data->SkillManaMax;
        CharacterAttribute->AddPoint = Data->AddPoint;
        CharacterAttribute->MaxAddPoint = Data->MaxAddPoint;
        CharacterAttribute->wMinusPoint = Data->wMinusPoint;
        CharacterAttribute->wMaxMinusPoint = Data->wMaxMinusPoint;
    }
    else
    {
        auto Data = (LPPRECEIVE_LEVEL_UP)ReceiveBuffer;
        CharacterAttribute->Level = Data->Level;
        CharacterAttribute->LevelUpPoint = Data->LevelUpPoint;
        CharacterAttribute->LifeMax = Data->MaxLife;
        CharacterAttribute->ManaMax = Data->MaxMana;
        CharacterAttribute->Life = Data->MaxLife;
        CharacterAttribute->Mana = Data->MaxMana;

        // Character level changed, invalidate skill requirements cache
        gSkillManager.InvalidateSkillAttributeRequirementsCache();
        CharacterAttribute->ShieldMax = Data->MaxShield;
        CharacterAttribute->SkillManaMax = Data->SkillManaMax;
        CharacterAttribute->AddPoint = Data->AddPoint;
        CharacterAttribute->MaxAddPoint = Data->MaxAddPoint;
        CharacterAttribute->wMinusPoint = Data->wMinusPoint;
        CharacterAttribute->wMaxMinusPoint = Data->wMaxMinusPoint;
    }

    CharacterMachine->CalculateNextExperince();

    OBJECT* o = &Hero->Object;

    if (gCharacterManager.IsMasterLevel(Hero->Class) == true)
    {
        CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 45, o, 80, 2);
        for (int i = 0; i < 19; ++i)
        {
            CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 46, o, 80, 2);
        }
    }
    else
    {
        for (int i = 0; i < 15; ++i)
        {
            CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 0, o, 40, 2);
        }
        CreateEffect(BITMAP_MAGIC + 1, o->Position, o->Angle, o->Light, 0, o);
    }
    PlayBuffer(SOUND_LEVEL_UP);

    App::Control::Events::RecordLevelUp(CharacterAttribute->Level);

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x05 [ReceiveLevelUp]");
}

void ReceiveAddPoint(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_ADD_POINT)ReceiveBuffer;
    if (Data->Result >> 4)
    {
        CharacterAttribute->LevelUpPoint--;
        switch (Data->Result & 0xf)
        {
        case 0:
            CharacterAttribute->Strength++;
            break;
        case 1:
            CharacterAttribute->Dexterity++;
            break;
        case 2:
            CharacterAttribute->Vitality++;
            CharacterAttribute->LifeMax = Data->Max;
            break;
        case 3:
            CharacterAttribute->Energy++;
            CharacterAttribute->ManaMax = Data->Max;
            break;
        case 4:
            CharacterAttribute->Charisma++;
            break;
        }
        CharacterAttribute->SkillManaMax = Data->SkillManaMax;
        CharacterAttribute->ShieldMax = Data->ShieldMax;
    }
    CharacterMachine->CalculateAll();
}

void ReceiveAddPointExtended(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_ADD_POINT_EXTENDED)ReceiveBuffer;
    if (Data->AddedAmount == 0)
    {
        return;
    }

    CharacterAttribute->LevelUpPoint -= Data->AddedAmount;
    switch (Data->StatType)
    {
    case 0:
        CharacterAttribute->Strength += Data->AddedAmount;
        break;
    case 1:
        CharacterAttribute->Dexterity += Data->AddedAmount;
        break;
    case 2:
        CharacterAttribute->Vitality += Data->AddedAmount;
        break;
    case 3:
        CharacterAttribute->Energy += Data->AddedAmount;
        break;
    case 4:
        CharacterAttribute->Charisma += Data->AddedAmount;
        break;
    }

    CharacterAttribute->LifeMax = Data->MaxHealth;
    CharacterAttribute->ManaMax = Data->MaxMana;
    CharacterAttribute->SkillManaMax = Data->SkillManaMax;
    CharacterAttribute->ShieldMax = Data->ShieldMax;

    CharacterMachine->CalculateAll();
}

void ReceiveSetPointsExtended(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_SET_POINTS_EXTENDED)ReceiveBuffer;
    CharacterAttribute->Strength = Data->Strength;
    CharacterAttribute->Dexterity = Data->Dexterity;
    CharacterAttribute->Vitality = Data->Vitality;
    CharacterAttribute->Energy = Data->Energy;
    CharacterAttribute->Charisma = Data->Charisma;

    CharacterMachine->CalculateAll();

    // Character stats changed, invalidate skill requirements cache
    // it is called in `CalculatedAll` already, but for future changes and understandability also kept here because it
    // does not have a huge impact.
    gSkillManager.InvalidateSkillAttributeRequirementsCache();
}

void ReceiveStatsExtended(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_STATS_EXTENDED)ReceiveBuffer;
    switch (Data->Index)
    {
    case 0xff:
        CharacterAttribute->Life = Data->Life;
        CharacterAttribute->Shield = Data->Shield;
        CharacterAttribute->Mana = Data->Mana;
        CharacterAttribute->SkillMana = Data->BP;
        CharacterAttribute->AttackSpeed = Data->AttackSpeed;
        CharacterAttribute->MagicSpeed = Data->MagicSpeed;
        break;
    case 0xfe:
        CharacterAttribute->LifeMax = Data->Life;
        CharacterAttribute->ShieldMax = Data->Shield;
        CharacterAttribute->ManaMax = Data->Mana;
        CharacterAttribute->SkillManaMax = Data->BP;
        if (gCharacterManager.IsMasterLevel(Hero->Class) == true)
        {
            Master_Level_Data.wMaxLife = Data->Life;
            Master_Level_Data.wMaxShield = Data->Shield;
            Master_Level_Data.wMaxMana = Data->Mana;
            Master_Level_Data.wMaxBP = Data->BP;
        }

        break;
    case 0xfd:
        // The server refused the use of an item (ItemConsumptionFailed). It answers the uses in the order they were
        // sent, so the refusal is the oldest one which waits for an answer.
        EnableUse = 0;
        UI::Inventory::RefusePickedItemUse(GameLogic::Items::HeroPendingItemUses().TakeOldest());
        break;
    default:
        // todo: is that ever used?
        if (ITEM* pItem = UI::Inventory::FindMainInventoryItem(Data->Index))
        {
            if (pItem->Durability > 0)
                pItem->Durability--;
            if (pItem->Durability <= 0)
                UI::Inventory::DeleteMainInventoryItem(Data->Index);
        }

        break;
    }

    App::Control::Events::RecordHeroStats();
}

void ReceivePK(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_PK)ReceiveBuffer;
    int Key = ((int)(Data->KeyH) << 8) + Data->KeyL;
    CHARACTER* c = &CharactersClient[FindCharacterIndex(Key)];
    c->PK = Data->PK;

#ifdef PK_ATTACK_TESTSERVER_LOG
    PrintPKLog(c);
#endif // PK_ATTACK_TESTSERVER_LOG

    if (c->PK >= PVP_MURDERER2)
        c->Level = 1;
    else
        c->Level = 0;

    wchar_t message[256]{};
    wcscpy(message, c->ID);
    wcscat(message, L" : ");
    switch (Data->PK)
    {
    case 1:
    case 2:
    {
        wcscat(message, I18N::Game::Hero);
        UI::Chat::PostSystem(message, mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }
    break;
    case 3:
    {
        wcscat(message, I18N::Game::Commoner);
        UI::Chat::PostSystem(message, mu::ui::window::TYPE_ERROR_MESSAGE);
    }
    break;
    case 4:
    {
        wcscat(message, I18N::Game::OutlawWarning);
        UI::Chat::PostSystem(message, mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }
    break;
    case 5:
    {
        wcscat(message, I18N::Game::_1stStageOutlaw);
        UI::Chat::PostSystem(message, mu::ui::window::TYPE_ERROR_MESSAGE);
    }
    break;
    case 6:
    {
        wcscat(message, I18N::Game::_2ndStageOutlaw);
        UI::Chat::PostSystem(message, mu::ui::window::TYPE_ERROR_MESSAGE);
    }
    break;
    }
}

void ReceiveDurability(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT_VALUE_KEY)ReceiveBuffer;

    if (Data->Value < MAX_EQUIPMENT)
    {
        CharacterMachine->Equipment[Data->Value].Durability = Data->KeyH;
    }
    else
    {
        ITEM* pItem = UI::Inventory::FindMainInventoryItem(Data->Value);
        if (pItem == nullptr && IsInventoryExtensionSlot(Data->Value))
        {
            pItem = UI::Inventory::FindPlayerItem(Data->Value);
        }

        if (pItem)
        {
            pItem->Durability = Data->KeyH;
        }
    }

    if (Data->KeyL)
    {
        // The answer to a use: the used item lost durability.
        EnableUse = 0;
        GameLogic::Items::HeroPendingItemUses().Answered(Data->Value);
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x2A [ReceiveDurability(%d %d)]", Data->Value, Data->KeyL);
}

BOOL ReceiveHelperItem(const BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    auto Data = (LPPRECEIVE_HELPER_ITEM)ReceiveBuffer;
    CharacterAttribute->AbilityTime[Data->Index] = Data->Time * REFERENCE_FPS;
    switch (Data->Index)
    {
    case 0:
        CharacterAttribute->Ability |= ABILITY_FAST_ATTACK_SPEED;
        break;
    case 1:
        CharacterAttribute->Ability |= ABILITY_PLUS_DAMAGE;
        CharacterMachine->CalculateDamage();
        CharacterMachine->CalculateMagicDamage();
        break;
    case 2:
        CharacterAttribute->Ability |= ABILITY_FAST_ATTACK_SPEED2;
        break;
    }
    EnableUse = 0;

    return (TRUE);
}

void ReceiveWeather(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    int Weather = (Data->Value >> 4);
    if (Weather == 0)
        RainTarget = 0;
    else if (Weather == 1)
        RainTarget = (Data->Value & 15) * 6;
}

void ReceiveEvent(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_EVENT)ReceiveBuffer;

    switch (Data->m_byNumber)
    {
    case 1:
        if (Data->m_byValue)
            EnableEvent = 1;
        else
            EnableEvent = 0;
        break;
    case 3:
        if (Data->m_byValue)
            EnableEvent = 3;
        else
            EnableEvent = 0;
        break;
    }
    DeleteBoids();
}

void ReceiveSummonLife(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
    SummonLife = Data->Value;
}
BOOL ReceiveTrade(const BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    auto Data = (LPPCHATING)ReceiveBuffer;
    wchar_t requester[MAX_USERNAME_SIZE + 1]{};
    CMultiLanguage::ConvertFromUtf8(requester, Data->ID);
    const bool asked = UI::Trade::RequestReceived(requester);
    App::Control::Events::RecordTradeRequested(Data->ID, asked);

    return (TRUE);
}

void ReceiveTradeResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPTRADE)ReceiveBuffer;
    wchar_t partnerName[MAX_USERNAME_SIZE + 1]{};
    CMultiLanguage::ConvertFromUtf8(partnerName, Data->ID, MAX_USERNAME_SIZE);
    // The server sends TradePartnerLevel big-endian.
    const UI::Trade::Partner partner{ partnerName, ntoh16(Data->Level), Data->GuildKey };
    switch (Data->SubCode)
    {
    case 0: UI::Trade::RequestAnswered(UI::Trade::RequestReply::Declined, partner); break;
    case 1: UI::Trade::RequestAnswered(UI::Trade::RequestReply::Accepted, partner); break;
    case 2: UI::Trade::RequestAnswered(UI::Trade::RequestReply::Unavailable, partner); break;
    default: break;
    }
    App::Control::Events::RecordTradeAnswer(Data->SubCode, Data->ID);
}

void ReceiveTradeYourInventoryDelete(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    UI::Trade::PartnerItemRemoved(Data->Value);
}

/*
void ReceiveTradeYourInventory(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT_ITEM)ReceiveBuffer;
    UI::Trade::PartnerItemAdded(Data->Index, Data->Item, Old);
}*/

void ReceiveTradeMyGold(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    UI::Trade::OwnGoldAnswered(Data->Value != 0);
}

void ReceiveTradeYourGold(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT_DWORD)ReceiveBuffer;
    UI::Trade::PartnerGoldChanged(int(Data->Value));
}

void ReceiveTradeYourResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    switch (Data->Value)
    {
    case 0: UI::Trade::PartnerConfirmChanged(UI::Trade::PartnerConfirm::Cleared); break;
    case 1: UI::Trade::PartnerConfirmChanged(UI::Trade::PartnerConfirm::Confirmed); break;
    case 2: UI::Trade::PartnerConfirmChanged(UI::Trade::PartnerConfirm::BothReset); break;
    default: UI::Trade::PartnerConfirmChanged(UI::Trade::PartnerConfirm::Unchanged); break;
    }
    App::Control::Events::RecordTradePartnerConfirm(Data->Value);
}

void ReceiveTradeExit(const BYTE* ReceiveBuffer)
{
    if (EquipmentItem)
    {
        if (!g_bPacketAfter_EquipmentItem)
        {
            memcpy(g_byPacketAfter_EquipmentItem, ReceiveBuffer, sizeof(PHEADER_DEFAULT));
            g_bPacketAfter_EquipmentItem = TRUE;
        }
        return;
    }

    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    switch (Data->Value)
    {
    case 0: UI::Trade::Closed(UI::Trade::CloseReason::Cancelled); break;
    case 2: UI::Trade::Closed(UI::Trade::CloseReason::InventoryFull); break;
    case 3: UI::Trade::Closed(UI::Trade::CloseReason::RequestCancelled); break;
    case 4: UI::Trade::Closed(UI::Trade::CloseReason::ReinforcedItem); break;
    default: UI::Trade::Closed(UI::Trade::CloseReason::Completed); break;
    }
    App::Control::Events::RecordTradeClosed(Data->Value);
}

void ReceivePing(const BYTE* ReceiveBuffer)
{
    SocketClient->ToGameServer()->SendPingResponse();
}

void ReceiveStorageGold(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_STORAGE_GOLD)ReceiveBuffer;
    if (Data->Result)
    {
        CharacterMachine->StorageGold = Data->StorageGold;
        CharacterMachine->Gold = Data->Gold;
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x81 [ReceiveStorageGold(%d %d %d)]", Data->Result, Data->StorageGold,
                          Data->Gold);
}

void ReceiveStorageExit(const BYTE* ReceiveBuffer)
{
    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x82 [ReceiveStorageExit]");
}

void ReceiveStorageStatus(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;

    switch (Data->Value)
    {
    case 0: UI::Storage::VaultStatusChanged(UI::Storage::VaultStatus::Unlocked); break;
    case 1: UI::Storage::VaultStatusChanged(UI::Storage::VaultStatus::Locked); break;
    case 10: UI::Storage::VaultStatusChanged(UI::Storage::VaultStatus::WrongPassword); break;
    case 11: UI::Storage::VaultStatusChanged(UI::Storage::VaultStatus::AlreadyLocked); break;
    case 12: UI::Storage::VaultStatusChanged(UI::Storage::VaultStatus::PasswordAccepted); break;
    case 13: UI::Storage::VaultStatusChanged(UI::Storage::VaultStatus::PasswordRejected); break;
    default: break;
    }
}

void ReceiveParty(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT_KEY)ReceiveBuffer;
    PartyKey = ((int)(Data->KeyH) << 8) + Data->KeyL;

    UI::Dialogs::ConfirmRequest cfg;
    cfg.cancellable = true;
    cfg.lines = {
        { CharactersClient[FindCharacterIndex(PartyKey)].ID, false },
        { I18N::Game::SomeoneRequestsYouToJoinTheirAParty, false },
    };
    cfg.onAccept = [] { SocketClient->ToGameServer()->SendPartyInviteResponse(true, PartyKey); };
    cfg.onCancel = [] { SocketClient->ToGameServer()->SendPartyInviteResponse(false, PartyKey); };
    cfg.tag = "party-invite";
    UI::Dialogs::ShowConfirm(std::move(cfg));
    App::Control::Events::RecordPartyInvited(PartyKey);
}

void ReceivePartyResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    switch (Data->Value)
    {
    case 0:
        UI::Chat::PostSystem(I18N::Game::CreatingAPartyHasFailed, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 1:
        UI::Chat::PostSystem(I18N::Game::YourRequestHasBeenDenied, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 2:
        UI::Chat::PostSystem(I18N::Game::PartyIsFull, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 3:
        UI::Chat::PostSystem(I18N::Game::TheUserHasLeftTheGame, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 4:
        UI::Chat::PostSystem(I18N::Game::TheUserIsAlreadyInAnotherParty, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 5:
        UI::Chat::PostSystem(I18N::Game::YouHaveJustLeftTheParty, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 6:
        UI::Chat::PostSystem(I18N::Game::YouCannotFormAPartyWithAMemberOfTheOpposingGens,
                                 mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 7:
        UI::Chat::PostSystem(I18N::Game::YouCannotFormAPartyWithinABattleZone, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 8:
        UI::Chat::PostSystem(I18N::Game::PartiesAreNotActivatedWithinABattleZone, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    }
    App::Control::Events::RecordPartyAnswer(Data->Value);
}

void ReceivePartyList(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_PARTY_LISTS)ReceiveBuffer;
    if (Data->Count > MAX_PARTYS)
    {
        Data->Count = MAX_PARTYS;
    }
    int Offset = sizeof(PRECEIVE_PARTY_LISTS);
    PartyNumber = Data->Count;
    for (int i = 0; i < Data->Count; i++)
    {
        auto Data2 = (LPPRECEIVE_PARTY_LIST)(ReceiveBuffer + Offset);
        PARTY_t* p = &Party[i];
        CMultiLanguage::ConvertFromUtf8(p->Name, Data2->ID, MAX_USERNAME_SIZE);
        p->Name[MAX_USERNAME_SIZE] = 0;
        p->Number = Data2->Number;
        p->Map = Data2->Map;
        p->x = Data2->x;
        p->y = Data2->y;
        p->currHP = Data2->currHP;
        p->maxHP = Data2->maxHP;
        Offset += sizeof(PRECEIVE_PARTY_LIST);
    }

    for (int i = Data->Count; i < MAX_PARTYS; i++)
    {
        memset(&Party[i], 0, sizeof(PARTY_t));
        Party[i].index = -1;
    }

    App::Control::Events::RecordPartyChange("list", Party[0].Name);

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x42 [ReceivePartyList(partynum : %d)]", Data->Count);
}

void ReceivePartyInfo(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_PARTY_INFOS)ReceiveBuffer;
    int Offset = sizeof(PRECEIVE_PARTY_INFOS);
    for (int i = 0; i < Data->Count; i++)
    {
        auto Data2 = (LPPRECEIVE_PARTY_INFO)(ReceiveBuffer + Offset);
        wchar_t stepHP = Data2->value & 0xf;

        PARTY_t* p = &Party[i];

        p->stepHP = std::min<int>(10, std::max<int>(0, stepHP));

        Offset += sizeof(PRECEIVE_PARTY_INFO);
    }
}

void ReceivePartyLeave(const BYTE* ReceiveBuffer)
{
    App::Control::Events::RecordPartyChange("left", L"");

    PartyNumber = 0;
    memset(Party, 0, sizeof(Party));
    for (int i = 0; i < MAX_PARTYS; i++)
    {
        Party[i].index = -1;
    }
    UI::Chat::PostSystem(I18N::Game::YouHaveJustLeftTheParty, mu::ui::window::TYPE_ERROR_MESSAGE);

    if (g_iFollowCharacter >= 0)
    {
        bool IsParty = false;
        CHARACTER* c = &CharactersClient[g_iFollowCharacter];
        for (int i = 0; i < PartyNumber; ++i)
        {
            if (wcscmp(Party[i].Name, c->ID) == 0 && wcslen(Party[i].Name) == wcslen(c->ID))
            {
                IsParty = true;
            }
        }

        if (IsParty == false)
        {
            g_iFollowCharacter = -1;
        }
    }
}

void ReceivePartyGetItem(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_GETITEMINFO_FOR_PARTY)ReceiveBuffer;
    int Key = ((int)(Data->KeyH) << 8) + Data->KeyL;
    int Index = FindCharacterIndex(Key);
    CHARACTER* c = &CharactersClient[Index];
    if (Hero == c)
        return;

    int itemType = Data->ItemInfo & 0x01fff;
    wchar_t itemName[100] = {
        0,
    };
    wchar_t Text[200] = {
        0,
    };

    if ((Data->ItemInfo & 0x10000))
        mu_swprintf(itemName, L"%ls ", I18N::Game::Excellent);
    else if ((Data->ItemInfo & 0x20000))
        mu_swprintf(itemName, L"%ls ", I18N::Game::Set);

    int itemLevel = Data->ItemLevel;
    GetItemName(itemType, itemLevel, Text);
    wcscat(itemName, Text);
    if ((Data->ItemInfo & 0x02000))
        wcscat(itemName, I18N::Game::Skill);
    if ((Data->ItemInfo & 0x08000))
        wcscat(itemName, I18N::Game::Option);
    if ((Data->ItemInfo & 0x04000))
        wcscat(itemName, I18N::Game::Luck);

    mu_swprintf(Text, L"%ls : %ls %ls", c->ID, itemName, I18N::Game::Obtained);

    UI::Chat::PostSystem(Text, mu::ui::window::TYPE_SYSTEM_MESSAGE);
}

extern int ErrorMessage;

void ReceiveGuild(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT_KEY)ReceiveBuffer;
    GuildPlayerKey = ((int)(Data->KeyH) << 8) + Data->KeyL;

    // Captures GuildPlayerKey by value rather than reading the mutable global again at click time,
    // since a second guild-related packet could otherwise change it before the player responds.
    const int guildPlayerKey = GuildPlayerKey;
    UI::Dialogs::ConfirmRequest cfg;
    cfg.cancellable = true;
    cfg.lines.push_back({ CharactersClient[FindCharacterIndex(guildPlayerKey)].ID, false });
    cfg.lines.push_back({ I18N::Game::YouHaveReceivedAnOfferToJoinAGuild, false });
    cfg.onAccept = [guildPlayerKey]() { SocketClient->ToGameServer()->SendGuildJoinResponse(true, guildPlayerKey); };
    cfg.onCancel = [guildPlayerKey]() { SocketClient->ToGameServer()->SendGuildJoinResponse(false, guildPlayerKey); };
    UI::Dialogs::ShowConfirm(std::move(cfg));
}

void ReceiveGuildResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    switch (Data->Value)
    {
    case 0:
        UI::Chat::PostSystem(I18N::Game::GuildMasterHasRefusedYourRequestToJoinTheGuild,
                                 mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 1:
        UI::Chat::PostSystem(I18N::Game::YouHaveJustJoinedTheGuild, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 2:
        UI::Chat::PostSystem(I18N::Game::TheGuildIsFull, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 3:
        UI::Chat::PostSystem(I18N::Game::TheUserHasLeftTheGame, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 4:
        UI::Chat::PostSystem(I18N::Game::TheUserIsNotAGuildMaster, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 5:
        UI::Chat::PostSystem(I18N::Game::YouCannotJoinMoreThanOneGuild, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 6:
        UI::Chat::PostSystem(I18N::Game::TheGuildMasterIsTooBusyToApproveYourRequestToJoinTheGuild,
                                 mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 7:
        UI::Chat::PostSystem(I18N::Game::ChractersOverLevel6CanJoinAGuild, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 0xA1:
        UI::Chat::PostSystem(I18N::Game::TheGuildMasterHasNotJoinedTheGens, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 0xA2:
        UI::Chat::PostSystem(I18N::Game::TheGuildMasterIsWithADifferentGens, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 0xA3:
        UI::Chat::PostSystem(I18N::Game::YouMustBelongToTheSame, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    }
}

void ReceiveGuildList(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_GUILD_LISTS)ReceiveBuffer;
    int Offset = sizeof(PRECEIVE_GUILD_LISTS);

    g_nGuildMemberCount = Data->Count;
    GuildTotalScore = Data->TotalScore;
    GuildTotalScore = std::max<int>(0, GuildTotalScore);

    wchar_t rivalGuildName[sizeof Data->szRivalGuildName + 1]{};
    CMultiLanguage::ConvertFromUtf8(rivalGuildName, Data->szRivalGuildName, sizeof Data->szRivalGuildName);
    UI::Guild::ResetMembers(rivalGuildName);
    for (int i = 0; i < Data->Count; i++)
    {
        auto Data2 = (LPPRECEIVE_GUILD_LIST)(ReceiveBuffer + Offset);
        GUILD_LIST_t* p = &GuildList[i];
        CMultiLanguage::ConvertFromUtf8(p->Name, Data2->ID, MAX_USERNAME_SIZE);
        p->Number = Data2->Number;
        p->Server = (0x80 & Data2->CurrentServer) ? (0x7F & Data2->CurrentServer) : -1;
        p->GuildStatus = Data2->GuildStatus;
        Offset += sizeof(PRECEIVE_GUILD_LIST);
        UI::Guild::AddMember(i);
    }
}

void ReceiveGuildLeave(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    switch (Data->Value)
    {
    case 0:
        UI::Chat::PostSystem(I18N::Game::ThePasswordYouHaveEnteredIsIncorrect, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 1:
        UI::Chat::PostSystem(I18N::Game::YouHaveLeftTheGuild, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 2:
        UI::Chat::PostSystem(I18N::Game::OnlyAGuildMasterCanDisbandAGuild, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 3:
        UI::Chat::PostSystem(I18N::Game::YouHaveFailedFromTheGuild, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 4:
        UI::Chat::PostSystem(I18N::Game::TheGuildHasBeenDissolved, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 5:
        UI::Chat::PostSystem(I18N::Game::GuildMemberHasBeenWithdrawn, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    }
    if (Data->Value == 1 || Data->Value == 4)
    {
        if (Data->Value == 4 && Hero->GuildMarkIndex != -1)
        {
            GuildMark[Hero->GuildMarkIndex].Key = -1;
            GuildMark[Hero->GuildMarkIndex].UnionName[0] = 0;
            GuildMark[Hero->GuildMarkIndex].GuildName[0] = 0;
            Hero->GuildMarkIndex = -1;
        }

        EnableGuildWar = false;

        g_nGuildMemberCount = -1;
        Hero->GuildStatus = G_NONE;
        Hero->GuildRelationShip = GR_NONE;
        UI::Windows::Hide(mu::ui::window::INTERFACE_GUILDINFO);
    }
    else if (Data->Value == 5)
    {
        SocketClient->ToGameServer()->SendGuildListRequest();
    }
}

void ReceiveCreateGuildInterface(const BYTE* ReceiveBuffer)
{
    UI::Windows::Show(mu::ui::window::INTERFACE_NPCGUILDMASTER);
}

void ReceiveCreateGuildMasterInterface(const BYTE* ReceiveBuffer) {}

void ReceiveDeleteGuildViewport(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT_KEY)ReceiveBuffer;
    int Key = ((int)(Data->KeyH & 0x7f) << 8) + Data->KeyL;
    int Index = FindCharacterIndex(Key);
    CHARACTER* c = &CharactersClient[Index];

    c->GuildStatus = -1;
    c->GuildType = 0;
    c->ProtectGuildMarkWorldTime = 0.0f;
    c->GuildRelationShip = 0;
    c->GuildMarkIndex = -1;

    g_nGuildMemberCount = -1;

    UI::Windows::Hide(mu::ui::window::INTERFACE_GUILDINFO);
}

void ReceiveCreateGuildResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_GUILD_CREATE_RESULT)ReceiveBuffer;
    switch (Data->Value)
    {
    case 0:
        UI::Chat::PostSystem(I18N::Game::TheGuildNameAlreadyExists, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 2:
        UI::Chat::PostSystem(I18N::Game::GuildNameMustBeAtLeast4Characters, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 3:
        UI::Chat::PostSystem(I18N::Game::YouAreAlreadyInAGuild518, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 4:
        UI::Chat::PostSystem(I18N::Game::NoSpaceAllowedInGuildNames, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 5:
        UI::Chat::PostSystem(I18N::Game::NoSymbolsAllowedInGuildNames, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 6:
        UI::Chat::PostSystem(I18N::Game::ReservedName, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 1:
        memset(InputText[0], 0, MAX_USERNAME_SIZE);
        InputLength[0] = 0;
        InputTextMax[0] = MAX_USERNAME_SIZE;

        UI::Windows::Hide(mu::ui::window::INTERFACE_NPCGUILDMASTER);

        MouseUpdateTime = 0;
        MouseUpdateTimeMax = 6;
        break;
    }
}

bool EnableGuildWar = false;
int GuildWarIndex = -1;
wchar_t GuildWarName[8 + 1];
int GuildWarScore[2];

bool EnableSoccer = false;
BYTE HeroSoccerTeam = 0;
int SoccerTime;
wchar_t SoccerTeamName[2][8 + 1];
bool SoccerObserver = false;

void ReceiveDeclareWar(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_WAR)ReceiveBuffer;
    memset(GuildWarName, 0, sizeof GuildWarName);
    CMultiLanguage::ConvertFromUtf8(GuildWarName, Data->Name, 8);

    wchar_t szChallengeText[128];
    mu_swprintf(szChallengeText, I18N::Game::SGuildChallengesYou, GuildWarName);

    UI::Dialogs::ConfirmRequest cfg;
    cfg.cancellable = true;
    if (Data->Type == 1)
    {
        cfg.lines = {
            { szChallengeText, false },
            { I18N::Game::YouHaveBeenChallengedToBattleSoccer, false },
        };
        cfg.onAccept = [] { SocketClient->ToGameServer()->SendGuildWarResponse(true); };
        cfg.onCancel = [] { SocketClient->ToGameServer()->SendGuildWarResponse(false); InitGuildWar(); };
    }
    else
    {
        cfg.lines = {
            { szChallengeText, false },
            { I18N::Game::ToAGuildWar, false },
        };
        cfg.onAccept = [] { SocketClient->ToGameServer()->SendGuildWarResponse(true); };
        cfg.onCancel = [] { SocketClient->ToGameServer()->SendGuildWarResponse(false); InitGuildWar(); };
    }
    UI::Dialogs::ShowConfirm(std::move(cfg));
}

void ReceiveDeclareWarResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    switch (Data->Value)
    {
    case 0:
        UI::Chat::PostSystem(I18N::Game::ThatGuildDoesNotExist, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 1:
        UI::Chat::PostSystem(I18N::Game::YouHaveDeclaredAGuildWar, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 2:
        UI::Chat::PostSystem(I18N::Game::TheOpposingGuildMasterIsNotInTheGame, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 3:
        UI::Chat::PostSystem(I18N::Game::ThatGuildDoesNotExist, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 4:
        UI::Chat::PostSystem(I18N::Game::YouCanNotDeclareAGuildWarNow, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 5:
        UI::Chat::PostSystem(I18N::Game::OnlyGuildMastersCanDeclareAGuildWar, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    case 6:
        UI::Chat::PostSystem(I18N::Game::YourRequestForAGuildWarIsRefused, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    }
    if (Data->Value != 1 && !EnableGuildWar)
    {
        InitGuildWar();
    }
}

void ReceiveGuildBeginWar(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_WAR)ReceiveBuffer;
    EnableGuildWar = true;

    wchar_t Text[100];
    memset(GuildWarName, 0, sizeof GuildWarName);
    CMultiLanguage::ConvertFromUtf8(GuildWarName, Data->Name, 8);

    if (Data->Type == 0)
    {
        mu_swprintf(Text, I18N::Game::AGuildWarAgainstSGuildHasStarted, GuildWarName);
    }
    else
    {
        mu_swprintf(Text, I18N::Game::ABattleSoccerHasStartedWithSGuild, GuildWarName);
        EnableSoccer = true;
    }

    UI::Notices::Create(Text, 1);
    HeroSoccerTeam = Data->Team;

    for (int i = 0; i < MARK_EDIT; i++)
    {
        MARK_t* p = &GuildMark[i];
        if (wcscmp(p->GuildName, GuildWarName) == 0)
        {
            GuildWarIndex = i;
            break;
        }
    }
    if (GuildWarIndex >= 0)
    {
        for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
        {
            CHARACTER* c = &CharactersClient[i];
            GuildTeam(c);
        }
    }
    SetActionClass(Hero, &Hero->Object, PLAYER_RUSH1, AT_RUSH1);

    UI::Windows::Show(mu::ui::window::INTERFACE_BATTLE_SOCCER_SCORE);

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x62 [ReceiveGuildBeginWar(%d)]", Data->Team);
}

void ReceiveGuildEndWar(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    wchar_t Text[100];
    int Win = 0;
    switch (Data->Value)
    {
    case 0:
        wprintf(Text, I18N::Game::YouHaveLostTheGuildWar);
        break;
    case 1:
        wprintf(Text, I18N::Game::YouHaveWonTheGuildWar);
        Win = 2;
        break;
    case 2:
        wprintf(Text, I18N::Game::YouHaveWonTheGuildWarOpposingGuildMasterLeft);
        Win = 2;
        break;
    case 3:
        wprintf(Text, I18N::Game::YouHaveLostTheGuildWarGuildMasterLeft);
        break;
    case 4:
        wprintf(Text, I18N::Game::YouHaveWonTheGuildWarOpposingGuildDisbanded);
        Win = 2;
        break;
    case 5:
        wprintf(Text, I18N::Game::YouHaveLostTheGuildWarGuildDisbanded);
        break;
    case 6:
        wprintf(Text, I18N::Game::Tied);
        Win = 1;
        break;
    default:
        mu_swprintf(Text, L"");
        break;
    }

    g_wtMatchTimeLeft.m_Time = 0;

#ifndef GUILD_WAR_EVENT
    UI::Notices::Create(Text, 1);
#endif

    EnableGuildWar = false;
    EnableSoccer = false;

    GuildWarIndex = -1;
    GuildWarName[0] = 0;
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        GuildTeam(c);
    }
    switch (Win)
    {
    case 2:
        SetActionClass(Hero, &Hero->Object, PLAYER_WIN1, AT_WIN1);
        break;
    case 0:
        SetActionClass(Hero, &Hero->Object, PLAYER_CRY1, AT_CRY1);
        break;
    }

    UI::Windows::Hide(mu::ui::window::INTERFACE_BATTLE_SOCCER_SCORE);
}

void ReceiveGuildWarScore(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_WAR_SCORE)ReceiveBuffer;
    EnableGuildWar = true;

#ifdef GUILD_WAR_EVENT
    int t1 = Data->Score1 - GuildWarScore[0];
    int t2 = Data->Score2 - GuildWarScore[1];
    if (t1 == 20 || t2 == 20)
    {
        if (t1 > t2)
            g_iGoalEffect = 1;
        else
            g_iGoalEffect = 2;
    }
#endif

    GuildWarScore[0] = Data->Score1;
    GuildWarScore[1] = Data->Score2;
}

void ReceiveGuildIDViewport(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPWHEADER_DEFAULT_WORD)ReceiveBuffer;
    int Offset = sizeof(PWHEADER_DEFAULT_WORD);
    for (int i = 0; i < Data->Value; ++i)
    {
        auto Data2 = (LPPRECEIVE_GUILD_ID)(ReceiveBuffer + Offset);
        int GuildKey = Data2->GuildKey;
        int Key = ((int)(Data2->KeyH & 0x7f) << 8) + Data2->KeyL;
        int Index = FindCharacterIndex(Key);
        CHARACTER* c = &CharactersClient[Index];

        c->GuildStatus = Data2->GuildStatus;
        c->GuildType = Data2->GuildType;
        c->GuildRelationShip = Data2->GuildRelationShip;

        if (g_GuildCache.IsExistGuildMark(GuildKey))
            c->GuildMarkIndex = g_GuildCache.GetGuildMarkIndex(GuildKey);
        else
        {
            SocketClient->ToGameServer()->SendGuildInfoRequest(GuildKey);
            c->GuildMarkIndex = g_GuildCache.MakeGuildMarkIndex(GuildKey);
        }

        GuildTeam(c);

        if (gMapManager.WorldActive == WD_30BATTLECASTLE)
        {
            UI::Siege::EnsureLocalPlayerMiniMap();
        }

        Offset += sizeof(PRECEIVE_GUILD_ID);
    }
}

void ReceiveGuildInfo(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPPRECEIVE_GUILDINFO)ReceiveBuffer;
    int Index = g_GuildCache.SetGuildMark(Data->GuildKey, Data->UnionName, Data->GuildName, Data->Mark);
}

// 길드직책을 임명/변경/해제 결과
void ReceiveGuildAssign(const BYTE* ReceiveBuffer)
{
    wchar_t szTemp[MAX_GLOBAL_TEXT_STRING] = L"Invalid GuildAssign";
    auto pData = (LPPRECEIVE_GUILD_ASSIGN)ReceiveBuffer;
    if (pData->byResult == 0x01)
    {
        switch (pData->byType)
        {
        case 0x01:
            wcscpy(szTemp, I18N::Game::Appointed);
            break;
        case 0x02:
            wcscpy(szTemp, I18N::Game::Changed);
            break;
        case 0x03:
            wcscpy(szTemp, I18N::Game::Cancelled);
            break;
        default:
            assert(!"Packet(0xE1)");
            break;
        }
    }
    else
    {
        switch (pData->byResult)
        {
        case GUILD_ANS_NOTEXIST_GUILD:
            wcscpy(szTemp, I18N::Game::ThatGuildDoesNotExist);
            break;
        case GUILD_ANS_NOTEXIST_PERMISSION:
            wcscpy(szTemp, I18N::Game::NoAuthorization);
            break;
        case GUILD_ANS_NOTEXIST_EXTRA_STATUS:
            wcscpy(szTemp, I18N::Game::CanNoLongerBeAppointed);
            break;
        case GUILD_ANS_NOTEXIST_EXTRA_TYPE:
            wcscpy(szTemp, I18N::Game::WrongAppointment);
            break;
        default:
            assert(!"Packet(0xE1)");
            break;
        }
    }
    UI::Chat::PostSystem(szTemp, mu::ui::window::TYPE_SYSTEM_MESSAGE);
}

void ReceiveGuildRelationShip(std::span<const BYTE> ReceiveBuffer)
{
    const auto request = Network::Packets::ParseGuildRelationshipRequest(ReceiveBuffer);
    if (!request)
    {
        mu::log::Get("network")->warn("NET: Invalid E5 guild relationship request packet dropped ({} bytes)",
                                      ReceiveBuffer.size());
        return;
    }

    UI::Guild::ShowRelationshipRequest(request->relationshipType, request->requestType, request->requesterKey);
}

void ReceiveGuildRelationShipResult(std::span<const BYTE> ReceiveBuffer)
{
    const auto change = Network::Packets::ParseGuildRelationshipResult(ReceiveBuffer);
    if (!change)
    {
        mu::log::Get("network")->warn("NET: Invalid E6 guild relationship result packet dropped ({} bytes)",
                                      ReceiveBuffer.size());
        return;
    }

    const wchar_t* text = UI::Guild::RelationshipResultText(*change);
    if (text == nullptr)
    {
        mu::log::Get("network")->warn("NET: E6 guild relationship result with unknown codes ignored (type {}, request "
                                      "{}, result 0x{:02X})",
                                      change->relationshipType, change->requestType, change->result);
        return;
    }
    UI::Chat::PostSystem(text, mu::ui::window::TYPE_SYSTEM_MESSAGE);

    namespace GR = Network::Packets::GuildRelationship;

    if (change->characterKey == HeroKey && change->result == GR::Success && change->relationshipType == GR::Alliance &&
        change->requestType == GR::Leave && Hero->GuildMarkIndex != -1)
    {
        GuildMark[Hero->GuildMarkIndex].UnionName[0] = 0;
    }
}

void ReceiveBanUnionGuildResult(std::span<const BYTE> ReceiveBuffer)
{
    const auto removal = Network::Packets::ParseRemoveAllianceGuildResult(ReceiveBuffer);
    if (!removal)
    {
        mu::log::Get("network")->warn("NET: Invalid EB 01 remove-alliance-guild result packet dropped ({} bytes)",
                                      ReceiveBuffer.size());
        return;
    }

    if (removal->succeeded)
    {
        if (UI::Guild::AllianceGuildCount() > 2)
        {
            SocketClient->ToGameServer()->SendRequestAllianceList();
        }
        UI::Guild::ClearAllianceGuilds();
    }
    else
    {
        UI::Chat::PostSystem(I18N::Game::Failed, mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }
}

void ReceiveUnionViewportNotify(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_UNION_VIEWPORT_NOTIFY_COUNT)ReceiveBuffer;
    int Offset = sizeof(PMSG_UNION_VIEWPORT_NOTIFY_COUNT);
    for (int i = 0; i < pData->byCount; ++i)
    {
        auto pData2 = (LPPMSG_UNION_VIEWPORT_NOTIFY)(ReceiveBuffer + Offset);
        int nGuildMarkIndex = g_GuildCache.GetGuildMarkIndex(pData2->nGuildKey);
        CMultiLanguage::ConvertFromUtf8(GuildMark[nGuildMarkIndex].UnionName, pData2->szUnionName, MAX_GUILDNAME);

        int nCharKey = MAKEWORD(pData2->byKeyL, pData2->byKeyH);

        int nCharIndex = FindCharacterIndex(nCharKey);
        CharactersClient[nCharIndex].GuildRelationShip = pData2->byGuildRelationShip;

        Offset += sizeof(PMSG_UNION_VIEWPORT_NOTIFY);
    }
}

void ReceiveUnionList(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_UNIONLIST_COUNT)ReceiveBuffer;
    UI::Guild::ClearAllianceGuilds();
    if (pData->byResult == 1)
    {
        int Offset = sizeof(PMSG_UNIONLIST_COUNT);
        for (int i = 0; i < pData->byCount; ++i)
        {
            auto pData2 = (LPPMSG_UNIONLIST)(ReceiveBuffer + Offset);

            BYTE tmp[64];
            for (int j = 0; j < 64; ++j)
            {
                if (j % 2 == 0)
                    tmp[j] = (pData2->GuildMark[j / 2] >> 4) & 0x0f;
                else
                    tmp[j] = pData2->GuildMark[j / 2] & 0x0f;
            }

            wchar_t guildName[MAX_GUILDNAME + 1];
            CMultiLanguage::ConvertFromUtf8(guildName, pData2->szGuildName, MAX_GUILDNAME);

            UI::Guild::AddAllianceGuild(std::span<const std::uint8_t, 64>(tmp), guildName, pData2->byMemberCount);

            Offset += sizeof(PMSG_UNIONLIST);
        }
    }
}

void ReceiveSoccerTime(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_SOCCER_TIME)ReceiveBuffer;
    SoccerTime = Data->Time;
}

void ReceiveSoccerScore(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_SOCCER_SCORE)ReceiveBuffer;
    CMultiLanguage::ConvertFromUtf8(SoccerTeamName[0], Data->Name1, MAX_GUILDNAME);
    CMultiLanguage::ConvertFromUtf8(SoccerTeamName[1], Data->Name2, MAX_GUILDNAME);
    GuildWarScore[0] = Data->Score1;
    GuildWarScore[1] = Data->Score2;

    if (GuildWarScore[0] != 255)
    {
        SoccerObserver = true;
        UI::Windows::Show(mu::ui::window::INTERFACE_BATTLE_SOCCER_SCORE);
    }
    else
    {
        SoccerObserver = false;
        UI::Windows::Hide(mu::ui::window::INTERFACE_BATTLE_SOCCER_SCORE);
    }

    vec3_t Position, Angle, Light;
    Position[0] = (float)(Hero->PositionX + 0.5f) * TERRAIN_SCALE;
    Position[1] = (float)(Hero->PositionY + 0.5f) * TERRAIN_SCALE;
    Position[2] = RequestTerrainHeight(Position[0], Position[1]);
    ZeroMemory(Angle, sizeof(Angle));
    Light[0] = Light[1] = Light[2] = 1.0f;
    CreateEffect(BITMAP_FIRECRACKERRISE, Position, Angle, Light);
}

void ReceiveSoccerGoal(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    wchar_t Text[100];
    if (Data->Value == HeroSoccerTeam)
        mu_swprintf(Text, I18N::Game::SGuildWinsAPoint, GuildMark[Hero->GuildMarkIndex].GuildName);
    else
        mu_swprintf(Text, I18N::Game::SGuildWinsAPoint, GuildWarName);
    UI::Chat::PostSystem(Text, mu::ui::window::TYPE_SYSTEM_MESSAGE);
}

void Receive_Master_LevelUp(const BYTE* ReceiveBuffer, int Size)
{
    auto Data = (LPPMSG_MASTERLEVEL_UP)ReceiveBuffer;
    Master_Level_Data.nMLevel = Data->nMLevel;
    Master_Level_Data.nAddMPoint = Data->nAddMPoint;
    Master_Level_Data.nMLevelUpMPoint = Data->nMLevelUpMPoint;
    //	Master_Level_Data.nTotalMPoint		= Data->nTotalMPoint;
    Master_Level_Data.nMaxPoint = Data->nMaxPoint;

    if (Size >= sizeof(PMSG_MASTERLEVEL_UP_EXTENDED))
    {
        auto ExtData = (LPPMSG_MASTERLEVEL_UP_EXTENDED)ReceiveBuffer;
        Master_Level_Data.wMaxLife = ExtData->wMaxLife;
        Master_Level_Data.wMaxMana = ExtData->wMaxMana;
        Master_Level_Data.wMaxShield = ExtData->wMaxShield;
        Master_Level_Data.wMaxBP = ExtData->wMaxBP;
    }
    else
    {
        Master_Level_Data.wMaxLife = Data->wMaxLife;
        Master_Level_Data.wMaxMana = Data->wMaxMana;
        Master_Level_Data.wMaxShield = Data->wMaxShield;
        Master_Level_Data.wMaxBP = Data->wMaxBP;
    }

    wchar_t szText[256] = {};
    DWORD iExp = Master_Level_Data.lNext_MasterLevel_Experince - Master_Level_Data.lMasterLevel_Experince;
    if (iExp > 0)
    {
        mu_swprintf(szText, I18N::Game::MasterEXPAchievementD, iExp);
        UI::Chat::PostSystem(szText, mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }

    CharacterMachine->CalulateMasterLevelNextExperience();

    OBJECT* o = &Hero->Object;

    if (gCharacterManager.IsMasterLevel(Hero->Class) == true)
    {
        CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 45, o, 80, 2);
        for (int i = 0; i < 19; ++i)
        {
            CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 46, o, 80, 2);
        }
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x51 [Receive_Master_LevelUp]");
}

void Receive_Master_Level_Exp(const BYTE* ReceiveBuffer, int Size)
{
    auto Data = (LPPMSG_MASTERLEVEL_INFO)ReceiveBuffer;
    Master_Level_Data.nMLevel = Data->nMLevel;
    Master_Level_Data.lMasterLevel_Experince = 0x0000000000000000;
    Master_Level_Data.lMasterLevel_Experince |= Data->btMExp1;
    Master_Level_Data.lMasterLevel_Experince <<= 8;
    Master_Level_Data.lMasterLevel_Experince |= Data->btMExp2;
    Master_Level_Data.lMasterLevel_Experince <<= 8;
    Master_Level_Data.lMasterLevel_Experince |= Data->btMExp3;
    Master_Level_Data.lMasterLevel_Experince <<= 8;
    Master_Level_Data.lMasterLevel_Experince |= Data->btMExp4;
    Master_Level_Data.lMasterLevel_Experince <<= 8;
    Master_Level_Data.lMasterLevel_Experince |= Data->btMExp5;
    Master_Level_Data.lMasterLevel_Experince <<= 8;
    Master_Level_Data.lMasterLevel_Experince |= Data->btMExp6;
    Master_Level_Data.lMasterLevel_Experince <<= 8;
    Master_Level_Data.lMasterLevel_Experince |= Data->btMExp7;
    Master_Level_Data.lMasterLevel_Experince <<= 8;
    Master_Level_Data.lMasterLevel_Experince |= Data->btMExp8;
    Master_Level_Data.lNext_MasterLevel_Experince = 0x0000000000000000;
    Master_Level_Data.lNext_MasterLevel_Experince |= Data->btMNextExp1;
    Master_Level_Data.lNext_MasterLevel_Experince <<= 8;
    Master_Level_Data.lNext_MasterLevel_Experince |= Data->btMNextExp2;
    Master_Level_Data.lNext_MasterLevel_Experince <<= 8;
    Master_Level_Data.lNext_MasterLevel_Experince |= Data->btMNextExp3;
    Master_Level_Data.lNext_MasterLevel_Experince <<= 8;
    Master_Level_Data.lNext_MasterLevel_Experince |= Data->btMNextExp4;
    Master_Level_Data.lNext_MasterLevel_Experince <<= 8;
    Master_Level_Data.lNext_MasterLevel_Experince |= Data->btMNextExp5;
    Master_Level_Data.lNext_MasterLevel_Experince <<= 8;
    Master_Level_Data.lNext_MasterLevel_Experince |= Data->btMNextExp6;
    Master_Level_Data.lNext_MasterLevel_Experince <<= 8;
    Master_Level_Data.lNext_MasterLevel_Experince |= Data->btMNextExp7;
    Master_Level_Data.lNext_MasterLevel_Experince <<= 8;
    Master_Level_Data.lNext_MasterLevel_Experince |= Data->btMNextExp8;
    Master_Level_Data.nMLevelUpMPoint = Data->nMLPoint;

    if (Size >= sizeof(PMSG_MASTERLEVEL_INFO_EXTENDED))
    {
        auto ExtData = (LPPMSG_MASTERLEVEL_INFO_EXTENDED)ReceiveBuffer;
        Master_Level_Data.wMaxLife = ExtData->wMaxLife;
        Master_Level_Data.wMaxMana = ExtData->wMaxMana;
        Master_Level_Data.wMaxShield = ExtData->wMaxShield;
        Master_Level_Data.wMaxBP = ExtData->wMaxSkillMana;
    }
    else
    {
        Master_Level_Data.wMaxLife = Data->wMaxLife;
        Master_Level_Data.wMaxMana = Data->wMaxMana;
        Master_Level_Data.wMaxShield = Data->wMaxShield;
        Master_Level_Data.wMaxBP = Data->wMaxSkillMana;
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x50 [Receive_Master_Level_Exp]");
}

void Receive_Master_LevelGetSkill(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_MASTERLEVEL_SKILL)ReceiveBuffer;

    if (Data->Result == 1 && Data->SkillNumber > -1)
    {
        const auto newSkill = (ActionSkillType)Data->SkillNumber;
        if (auto search = SKILL_REPLACEMENTS.find(newSkill); search != SKILL_REPLACEMENTS.end())
        {
            const auto replacedSkill = search->second;
            for (auto& i : CharacterAttribute->Skill)
            {
                if (i == replacedSkill)
                {
                    i = AT_SKILL_UNDEFINED;
                    break;
                }
            }
        }

        bool isSkillUpdated = false;

        for (int i = 0; i < MAX_SKILL_SLOTS; ++i)
        {
            if (CharacterAttribute->Skill[i] == Data->SkillNumber)
            {
                CharacterAttribute->SkillLevel[i] = Data->SkillLevel;
                isSkillUpdated = true;
                break;
            }
        }

        if (!isSkillUpdated)
        {
            // then we need to add it to the next free index
            for (int i = 0; i < MAX_MAGIC; ++i)
            {
                if (CharacterAttribute->Skill[i] == AT_SKILL_UNDEFINED)
                {
                    CharacterAttribute->Skill[i] = (ActionSkillType)Data->SkillNumber;
                    CharacterAttribute->SkillLevel[i] = Data->SkillLevel;
                    break;
                }
            }
        }

        UI::Hud::UpgradeMasterSkill(
            { Data->SkillIndex, static_cast<std::uint8_t>(Data->SkillLevel), Data->DisplayValue,
              Data->DisplayValueOfNextLevel });
    }
    Master_Level_Data.nMLevelUpMPoint = Data->MasterLevelUpPoints;

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x52 [Receive_Master_LevelGetSkill]");
}

void ReceiveServerCommand(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_SERVER_COMMAND)ReceiveBuffer;
    switch (Data->Cmd1)
    {
    case 2:
        PlayBuffer(SOUND_MEDAL);
        break;
    case 0:
    {
        vec3_t Position, Angle, Light;
        Position[0] = (float)(Data->Cmd2 + 0.5f) * TERRAIN_SCALE;
        Position[1] = (float)(Data->Cmd3 + 0.5f) * TERRAIN_SCALE;
        Position[2] = RequestTerrainHeight(Position[0], Position[1]);
        ZeroMemory(Angle, sizeof(Angle));
        Light[0] = Light[1] = Light[2] = 1.0f;
        CreateEffect(BITMAP_FIRECRACKER0001, Position, Angle, Light, 0);
    }
    break;
    case 1:
        mu::ui::window::CreateOkMessageBox(Network::ServerMessages::GetEventNpcLine(Data->Cmd2));
        break;

    case 3:
        mu::ui::window::CreateOkMessageBox(Network::ServerMessages::GetGoldenArcherLine(Data->Cmd2));
        break;
    case 4:
        mu::ui::window::CreateOkMessageBox(Network::ServerMessages::GetRenaLine(Data->Cmd2));
        break;
    case 5:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.acceptLabel = I18N::Game::ConversationIsOver;
        cfg.lines = {{GameLogic::Quests::Dialog::GetText(Data->Cmd2), false}};
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;

    case 6:
        mu::ui::window::CreateOkMessageBox(I18N::Game::DissolveOrLeaveYourGuild);
        break;
    case 13:
        mu::ui::window::CreateOkMessageBox(I18N::Game::YouCanNowStandAloneWithoutMySupport);
        break;
    case 14:
    {
        switch (Data->Cmd2)
        {
        case 0:
        {
            UI::Dialogs::ConfirmRequest cfg;
            cfg.cancellable = true;
            cfg.lines.push_back({ I18N::Game::WouldYouLikeToReceiveTheItem, false });
            cfg.onAccept = [] { SocketClient->ToGameServer()->SendWhiteAngelItemRequest(); };
            UI::Dialogs::ShowConfirm(std::move(cfg));
            break;
        }

        case 1:
            mu::ui::window::CreateOkMessageBox(I18N::Game::ThisIsNotAEventPrize);
            break;

        case 2:
            mu::ui::window::CreateOkMessageBox(I18N::Game::ItemHasAlreadyGiven);
            break;

        case 3:
            mu::ui::window::CreateOkMessageBox(I18N::Game::FailedToGetAnItemPleaseTryAgain);
            break;

        case 4:
            // ShowCustomMessageBox(I18N::Game::CongratulationsYouHaveSuccessfully);
            break;

        case 5:
            mu::ui::window::CreateOkMessageBox(I18N::Game::FailedToGetAnItemPleaseTryAgain);
            break;
        }
    }
    break;
    case 15:
    {
        switch (Data->Cmd2)
        {
        case 0:
            mu::ui::window::CreateOkMessageBox(I18N::Game::ItemHasAlreadyGiven);
            break;
        case 1:
        {
            UI::Dialogs::ConfirmRequest cfg;
            cfg.cancellable = true;
            cfg.lines.push_back({ I18N::Game::WouldYouLikeToReceiveTheItem, false });
            cfg.onAccept = [] { SocketClient->ToGameServer()->SendLeoHelperItemRequest(); };
            UI::Dialogs::ShowConfirm(std::move(cfg));
            break;
        }
        case 2:
            mu::ui::window::CreateOkMessageBox(I18N::Game::FailedToGetAnItemPleaseTryAgain);
            break;
        }
    }
    break;
    case 16:
    {
        switch (Data->Cmd2)
        {
        case 0:
        {
            UI::Dialogs::ConfirmRequest cfg;
            cfg.cancellable = true;
            cfg.lines.push_back({ I18N::Game::WelcomeToSantaSVillageHere, false });
            cfg.onAccept = [] { SocketClient->ToGameServer()->SendSantaClausItemRequest(); };
            UI::Dialogs::ShowConfirm(std::move(cfg));
            break;
        }
        case 1:
        {
            UI::Dialogs::ConfirmRequest cfg;
            cfg.cancellable = true;
            cfg.lines.push_back({ I18N::Game::WelcomeToSantaSVillagePleaseComeClaimYourGift, false });
            cfg.onAccept = [] { SocketClient->ToGameServer()->SendSantaClausItemRequest(); };
            UI::Dialogs::ShowConfirm(std::move(cfg));
            break;
        }
        case 2:
            mu::ui::window::CreateOkMessageBox(I18N::Game::YouCanClickOnlyOnce);
            break;
        case 3:
            mu::ui::window::CreateOkMessageBox(I18N::Game::FailedToGetAnItemPleaseTryAgain);
            break;
        }
    }
    break;
    case 17:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.cancellable = true;
        cfg.lines.push_back({ I18N::Game::WouldYouLikeToReturnToDevias, false });
        cfg.onAccept = [] { SocketClient->ToGameServer()->SendMoveToDeviasBySnowmanRequest(); };
        UI::Dialogs::ShowConfirm(std::move(cfg));
        break;
    }
    case 47:
        mu::ui::window::CreateOkMessageBox(I18N::Game::ThankYouFinallyYouGotItBack);
        break;
    case 48:
        mu::ui::window::CreateOkMessageBox(I18N::Game::YouAreBackSafely);
        break;
    case 49:
        mu::ui::window::CreateOkMessageBox(I18N::Game::ThankYouForYourHelp);
        break;
    case 55:
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::KillersAreRestrictedToEnterS, I18N::Game::DevilSquare);
        mu::ui::window::CreateOkMessageBox(strText);
    }
    break;
    case 56:
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::KillersAreRestrictedToEnterS, I18N::Game::BloodCastle);
        mu::ui::window::CreateOkMessageBox(strText);
    }
    break;
    case 57:
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::KillersAreRestrictedToEnterS, I18N::Game::ChaosCastle);
        mu::ui::window::CreateOkMessageBox(strText);
    }
    break;
    case 58:
    {
        WORD Key = ((WORD)(Data->Cmd2) << 8) + Data->Cmd3;
        Key &= 0x7FFF;
        int Index = FindCharacterIndex(Key);
        if (Index >= 0 && Index != MAX_CHARACTERS_CLIENT)
        {
            OBJECT* to = &CharactersClient[Index].Object;
            if (to != nullptr)
            {
                CreateEffect(MODEL_EFFECT_SKURA_ITEM, to->Position, to->Angle, to->Light, 0, to);
                PlayBuffer(SOUND_CHERRYBLOSSOM_EFFECT0, to);
            }
        }
    }
    break;
    case 59:
    {
        vec3_t Position, Angle, Light;
        Position[0] = (float)(Data->Cmd2 + 0.5f) * TERRAIN_SCALE;
        Position[1] = (float)(Data->Cmd3 + 0.5f) * TERRAIN_SCALE;
        Position[2] = RequestTerrainHeight(Position[0], Position[1]);
        ZeroMemory(Angle, sizeof(Angle));
        Light[0] = Light[1] = Light[2] = 1.0f;
        CreateEffect(BITMAP_FIRECRACKER0001, Position, Angle, Light, 1);
    }
    break;
    case 60:
        g_PortalMgr.ResetRevivePosition();
        break;
    case 61:
        g_PortalMgr.ResetPortalPosition();
        break;
    }
}

void ReceiveMixExit(const BYTE* ReceiveBuffer)
{
    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x87 [ReceiveMixExit]");
}

void ReceiveGemMixResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_JEWEL_MIX)ReceiveBuffer;
    switch (Data->m_iResult)
    {
    case 0:
    case 2:
    case 3:
    {
        UI::Chat::PostSystem(I18N::Game::JewelCombinationFailed, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        COMGEM::GetBack();
    }
    break;
    case 1:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines.push_back({ I18N::Game::JewelCombinationSucceeded, true });
        cfg.onAccept = [] { COMGEM::Exit(); };
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    case 4:
    {
        UI::Chat::PostSystem(I18N::Game::ItemsForCombinationSystemIsLacking, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        COMGEM::GetBack();
    }
    break;
    case 5:
    {
        UI::Chat::PostSystem(I18N::Game::ZenIsInsufficient, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        COMGEM::GetBack();
    }
    break;
    }
}

void ReceiveGemUnMixResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_JEWEL_UNMIX)ReceiveBuffer;

    switch (Data->m_iResult)
    {
    case 0:
    case 5:
    {
        UI::Chat::PostSystem(I18N::Game::JewelDismantlingFailed, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        COMGEM::GetBack();
    }
    break;
    case 1:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines.push_back({ I18N::Game::JewelDismantlingSucceeded, true });
        cfg.onAccept = [] { COMGEM::Exit(); };
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    case 2:
    case 3:
    case 4:
    case 6:
    {
        UI::Chat::PostSystem(I18N::Game::CorrespondingItemIsInappropriate, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        COMGEM::GetBack();
    }
    break;
    case 7:
    {
        UI::Chat::PostSystem(I18N::Game::InventorySpaceIsInsufficient, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        COMGEM::GetBack();
    }
    break;
    case 8:
    {
        UI::Chat::PostSystem(I18N::Game::ZenIsInsufficient, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        COMGEM::GetBack();
    }
    break;
    }
}

void ReceiveMoveToDevilSquareResult(const BYTE* ReceiveBuffer)
{
    UI::Windows::Hide(mu::ui::window::INTERFACE_DEVILSQUARE);

    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    switch (Data->Value)
    {
    case 0:
        break;
    case 1:
        mu::ui::window::CreateOkMessageBox(I18N::Game::BringTheDevilSInvitationToEnter);
        break;

    case 2:
        mu::ui::window::CreateOkMessageBox(I18N::Game::YouVeComeTooLateToEnterTheDevilSquare);
        break;

    case 3:
        mu::ui::window::CreateOkMessageBox(I18N::Game::YouReUnderestimatingYourselfChooseAnotherSquare);
        break;

    case 4:
        mu::ui::window::CreateOkMessageBox(I18N::Game::IfYouWishToStayAliveChooseAnotherSquare);
        break;

    case 5:
        mu::ui::window::CreateOkMessageBox(I18N::Game::DevilSquareIsFull);
        break;

    case 6:
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::KillersAreRestrictedToEnterS, I18N::Game::DevilSquare);
        mu::ui::window::CreateOkMessageBox(strText);
    }
    break;
    }
}

void ReceiveDevilSquareOpenTime(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    if (0 == Data->Value)
    {
        mu::ui::window::CreateOkMessageBox(I18N::Game::YouCanEnterDevilSquareNow);
    }
    else
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::DevilSquareWillOpenInDMinutes, (int)Data->Value);
        mu::ui::window::CreateOkMessageBox(strText);
    }
}

void ReceiveDevilSquareCountDown(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;

    if (gMapManager.IsCursedTemple())
    {
        if (Data->Value == TYPE_MATCH_CURSEDTEMPLE_ENTER_CLOSE || Data->Value == TYPE_MATCH_CURSEDTEMPLE_GAME_START)
        {
            g_CursedTemple->SetInterfaceState(false, 0);
            matchEvent::StartMatchCountDown(Data->Value + 1);
        }
    }
    else if (gMapManager.WorldActive >= WD_65DOPPLEGANGER1 && gMapManager.WorldActive <= WD_68DOPPLEGANGER4)
    {
        if (((BYTE)(Data->Value + 1) >= TYPE_MATCH_DOPPELGANGER_ENTER_CLOSE &&
             (BYTE)(Data->Value + 1) <= TYPE_MATCH_DOPPELGANGER_CLOSE) ||
            (BYTE)(Data->Value + 1) == TYPE_MATCH_NONE)
        {
            matchEvent::StartMatchCountDown((BYTE)(Data->Value + 1));
        }
    }
    else
    {
        matchEvent::StartMatchCountDown(Data->Value + 1);
    }
}

void ReceiveDevilSquareRank(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPDEVILRANK)ReceiveBuffer;
    matchEvent::SetMatchResult(Data->m_Count, Data->m_MyRank, (MatchResult*)&Data->m_byRank, Data->m_MyRank);
}

void ReceiveMoveToEventMatchResult(const BYTE* ReceiveBuffer)
{
    UI::Windows::HideAll();

    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;
    switch (Data->Value)
    {
    case 0:
        break;
    case 1:
        mu::ui::window::CreateOkMessageBox(I18N::Game::TheLevelOfTheCloakOfInvisibilityIsIncorrect);
        break;

    case 2:
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::TheTimeToEnterSHasPassed, I18N::Game::BloodCastle);
        mu::ui::window::CreateOkMessageBox(strText);
    }
    break;

    case 3:
        mu::ui::window::CreateOkMessageBox(I18N::Game::YouReUnderestimatingYourselfChooseAnotherSquare);
        break;

    case 4:
        mu::ui::window::CreateOkMessageBox(I18N::Game::IfYouWishToStayAliveChooseAnotherSquare);
        break;

    case 5:
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::TheMaximumCapacityOfSHasBeenReachedTheMaxNumberAllowedIsD,
                    I18N::Game::BloodCastle, MAX_BLOOD_CASTLE_MEN);
        mu::ui::window::CreateOkMessageBox(strText);
    }
    break;

    case 6:
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::YouAreNotAllowedToEnterMoreThanDTimesInOneDay, 6);
        mu::ui::window::CreateOkMessageBox(strText);
    }
    break;
    case 7:
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::KillersAreRestrictedToEnterS, I18N::Game::BloodCastle);
        mu::ui::window::CreateOkMessageBox(strText);
    }
    break;
    case 8:
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::TheTimeToEnterSHasPassed, I18N::Game::ChaosCastle);
        mu::ui::window::CreateOkMessageBox(strText);
    }
    break;

    case 9:
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::TheMaximumCapacityOfSHasBeenReachedTheMaxNumberAllowedIsD,
                    I18N::Game::ChaosCastle, MAX_CHAOS_CASTLE_MEN);
        mu::ui::window::CreateOkMessageBox(strText);
    }
    break;
    }
}

void ReceiveEventZoneOpenTime(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_MATCH_OPEN_VALUE)ReceiveBuffer;
    if (Data->Value == 1)
    {
        if (0 == Data->KeyH)
        {
            mu::ui::window::CreateOkMessageBox(I18N::Game::YouCanEnterDevilSquareNow);
        }
        else
        {
            wchar_t strText[128];
            mu_swprintf(strText, I18N::Game::DevilSquareWillOpenInDMinutes, (int)Data->KeyH);
            mu::ui::window::CreateOkMessageBox(strText);
        }
    }
    else if (Data->Value == 2)
    {
        wchar_t strText[256];
        if (0 == Data->KeyH)
        {
            mu_swprintf(strText, I18N::Game::YouCanEnterSNow, I18N::Game::BloodCastle);
        }
        else
        {
            mu_swprintf(strText, I18N::Game::AfterDMinutesYouMayEnterS, (int)Data->KeyH, I18N::Game::BloodCastle);
        }
        mu::ui::window::CreateOkMessageBox(strText);
    }
    else if (Data->Value == 4)
    {
        WORD time = MAKEWORD(Data->KeyL, Data->KeyH);

        if (0 == time)
        {
            wchar_t szOpenTime1[256] = {
                0,
            };
            wchar_t szOpenTime2[256] = {
                0,
            };

            mu_swprintf(szOpenTime1, I18N::Game::YouCanEnterSNow, I18N::Game::ChaosCastle);
            mu_swprintf(szOpenTime2, I18N::Game::InSCurrentlyDDEntered, I18N::Game::ChaosCastle, Data->KeyM, 100);

            UI::Dialogs::ConfirmRequest cfg;
            cfg.cancellable = true;
            cfg.lines = {
                { szOpenTime1, false },
                { szOpenTime2, false },
            };
            cfg.onAccept = []
            {
                if (ITEM* pItem = UI::Inventory::StandbyItem())
                {
                    int iSrcIndex = UI::Inventory::StandbyItemIndex();
                    SocketClient->ToGameServer()->SendChaosCastleEnterRequest(pItem->Level, iSrcIndex);
                }
            };
            UI::Dialogs::ShowConfirm(std::move(cfg));
        }
        else
        {
            wchar_t Text[256];
            auto Hour = (int)(time / 60);
            int Mini = (int)(time) - (Hour * 60);

            wchar_t szOpenTime[256] = {
                0,
            };

            mu_swprintf(szOpenTime, I18N::Game::WhenD, Hour);
            mu_swprintf(Text, I18N::Game::AfterDMinutesYouMayEnterS, Mini, I18N::Game::ChaosCastle);
            wcscat(szOpenTime, Text);

            UI::Dialogs::ConfirmRequest cfg;
            cfg.cancellable = true;
            cfg.lines.push_back({ szOpenTime, false });
            cfg.onAccept = []
            {
                if (ITEM* pItem = UI::Inventory::StandbyItem())
                {
                    int iSrcIndex = UI::Inventory::StandbyItemIndex();
                    SocketClient->ToGameServer()->SendChaosCastleEnterRequest(pItem->Level, iSrcIndex);
                }
            };
            UI::Dialogs::ShowConfirm(std::move(cfg));
        }
    }
    else if (Data->Value == 5)
    {
        wchar_t strText[256];
        if (0 == Data->KeyH)
        {
            mu_swprintf(strText, I18N::Game::YouCanEnterSNow, I18N::Game::IllusionTemple);
        }
        else
        {
            mu_swprintf(strText, I18N::Game::AfterDMinutesYouMayEnterS, (int)Data->KeyH, I18N::Game::IllusionTemple);
        }
        mu::ui::window::CreateOkMessageBox(strText);
    }
}

void ReceiveMoveToEventMatchResult2(const BYTE* ReceiveBuffer)
{
    UI::Windows::HideAll();

    auto Data = (LPPWHEADER_DEFAULT_WORD)ReceiveBuffer;
    switch (Data->Value)
    {
    case 0:
        break;
    case 1:
        mu::ui::window::CreateOkMessageBox(I18N::Game::TheLevelOfTheCloakOfInvisibilityIsIncorrect);
        break;

    case 2:
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::TheTimeToEnterSHasPassed, I18N::Game::ChaosCastle);
        mu::ui::window::CreateOkMessageBox(strText);
    }
    break;

    case 3:
        mu::ui::window::CreateOkMessageBox(I18N::Game::YouReUnderestimatingYourselfChooseAnotherSquare);
        break;

    case 4:
        mu::ui::window::CreateOkMessageBox(I18N::Game::IfYouWishToStayAliveChooseAnotherSquare);
        break;

    case 5:
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::TheMaximumCapacityOfSHasBeenReachedTheMaxNumberAllowedIsD,
                    I18N::Game::ChaosCastle, MAX_CHAOS_CASTLE_MEN);
        mu::ui::window::CreateOkMessageBox(strText);
    }
    break;

    case 6:
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::YouAreNotAllowedToEnterMoreThanDTimesInOneDay, 6);
        mu::ui::window::CreateOkMessageBox(strText);
    }
    break;

    case 7:
        mu::ui::window::CreateOkMessageBox(I18N::Game::YouAreShortOfZen);
        break;

    case 8:
    {
        wchar_t strText[128];
        mu_swprintf(strText, I18N::Game::KillersAreRestrictedToEnterS, I18N::Game::ChaosCastle);
        mu::ui::window::CreateOkMessageBox(strText);
    }
    break;
    }
}

void ReceiveSetAttribute(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_SET_MAPATTRIBUTE)ReceiveBuffer;

    g_ErrorReport.Write(L"Type:%d \r\n", Data->m_byType);

    switch (Data->m_byType)
    {
    case 0:
    {
        if (gMapManager.InBloodCastle() && Data->m_byMapAttr == TW_NOGROUND)
        {
            SetActionObject(gMapManager.WorldActive, 36, 0, 1.f);
        }

        for (int k = 0; k < Data->m_byCount; k++)
        {
            int dx = Data->m_vAttribute[(k * 2) + 1].m_byX - Data->m_vAttribute[(k * 2)].m_byX + 1;
            int dy = Data->m_vAttribute[(k * 2) + 1].m_byY - Data->m_vAttribute[(k * 2)].m_byY + 1;

            g_ErrorReport.Write(L"count:%d, x:%d, y:%d \r\n", Data->m_byCount, dx, dy);

            AddTerrainAttributeRange(Data->m_vAttribute[(k * 2)].m_byX, Data->m_vAttribute[(k * 2)].m_byY, dx, dy,
                                     Data->m_byMapAttr, 1 - Data->m_byMapSetType);
        }
    }
    break;

    case 1:
        for (int i = 0; i < Data->m_byCount; ++i)
        {
            if (Data->m_byMapSetType)
            {
                g_ErrorReport.Write(L"SubTerrainAttribute - count:%d, x:%d, y:%d \r\n", Data->m_byCount,
                                    Data->m_vAttribute[i].m_byX, Data->m_vAttribute[i].m_byY);
                SubTerrainAttribute(Data->m_vAttribute[i].m_byX, Data->m_vAttribute[i].m_byY, Data->m_byMapAttr);
            }
            else
            {
                g_ErrorReport.Write(L"AddTerrainAttribute - count:%d, x:%d, y:%d \r\n", Data->m_byCount,
                                    Data->m_vAttribute[i].m_byX, Data->m_vAttribute[i].m_byY);
                AddTerrainAttribute(Data->m_vAttribute[i].m_byX, Data->m_vAttribute[i].m_byY, Data->m_byMapAttr);
            }
        }
        break;
    }
}

void ReceiveMatchGameCommand(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_MATCH_GAME_STATE)ReceiveBuffer;

    matchEvent::SetMatchGameCommand(Data);
}

void ReceiveDuelRequest(const BYTE* ReceiveBuffer)
{
    if (UI::Dialogs::IsMessageBoxOpen())
    {
        return;
    }

    auto Data = (LPPMSG_REQ_DUEL_ANSWER)ReceiveBuffer;
    wchar_t playerName[MAX_USERNAME_SIZE + 1]{};
    CMultiLanguage::ConvertFromUtf8(playerName, Data->szID, MAX_USERNAME_SIZE);

    auto enemyCharacter = FindCharacterByID(playerName);
    short enemyKey = enemyCharacter->Key;

    g_DuelMgr.SetDuelPlayer(DUEL_ENEMY, enemyKey, playerName);

    if (UI::Dialogs::IsDuelRequestBlocked())
    {
        g_DuelMgr.SendDuelRequestAnswer(DUEL_ENEMY, FALSE);
        return;
    }

    // The duel art with the challenger's bracketed name over it, as the original's L"[%ls]".
    UI::Dialogs::ConfirmRequest cfg;
    cfg.cancellable = true;
    cfg.duelCaption = std::wstring(L"[") + g_DuelMgr.GetDuelPlayerID(DUEL_ENEMY) + L"]";
    cfg.lines = {
        { I18N::Game::YouAreChallengedToADuel, false },
        { I18N::Game::WouldYouLikeToAcceptTheChallenge, false },
    };
    cfg.onAccept = [] { g_DuelMgr.SendDuelRequestAnswer(DUEL_ENEMY, TRUE); };
    cfg.onCancel = [] { g_DuelMgr.SendDuelRequestAnswer(DUEL_ENEMY, FALSE); };
    UI::Dialogs::ShowConfirm(std::move(cfg));
    PlayBuffer(SOUND_OPEN_DUELWINDOW);
}

void ReceiveDuelStart(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_DUEL_INVITE)ReceiveBuffer;
    wchar_t szMessage[256];
    wchar_t playerName[MAX_USERNAME_SIZE + 1]{};
    CMultiLanguage::ConvertFromUtf8(playerName, Data->szID, MAX_USERNAME_SIZE);
    if (Data->nResult == 0)
    {
        g_DuelMgr.EnableDuel(TRUE);
        g_DuelMgr.SetDuelFinished(FALSE);
        g_DuelMgr.SetHeroAsDuelPlayer(DUEL_HERO);
        g_DuelMgr.SetDuelPlayer(DUEL_ENEMY, MAKEWORD(Data->bIndexL, Data->bIndexH), playerName);
        mu_swprintf(szMessage, I18N::Game::SHasAcceptedYourChallenge, g_DuelMgr.GetDuelPlayerID(DUEL_ENEMY));
        UI::Chat::PostSystem(szMessage, mu::ui::window::TYPE_ERROR_MESSAGE);

        UI::Windows::Show(mu::ui::window::INTERFACE_DUEL_WINDOW);
        PlayBuffer(SOUND_START_DUEL);
    }
    else if (Data->nResult == 15)
    {
        g_DuelMgr.SetDuelPlayer(DUEL_ENEMY, MAKEWORD(Data->bIndexL, Data->bIndexH), playerName);
        mu_swprintf(szMessage, I18N::Game::SHasDeclinedYourChallenge, g_DuelMgr.GetDuelPlayerID(DUEL_ENEMY));
        UI::Chat::PostSystem(szMessage, mu::ui::window::TYPE_ERROR_MESSAGE);
    }
    else if (Data->nResult == 16)
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines = {
            { I18N::Game::ColosseumIsOccupied, false },
            { I18N::Game::TryItAgainLater, false },
        };
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    else if (Data->nResult == 28)
    {
        g_DuelMgr.SetDuelPlayer(DUEL_ENEMY, MAKEWORD(Data->bIndexL, Data->bIndexH), playerName);
        mu_swprintf(szMessage, I18N::Game::OpenOnlyForLevelDOrHigher, 30);
        UI::Chat::PostSystem(szMessage, mu::ui::window::TYPE_ERROR_MESSAGE);
    }
    else if (Data->nResult == 30)
    {
        g_DuelMgr.SetDuelPlayer(DUEL_ENEMY, MAKEWORD(Data->bIndexL, Data->bIndexH), playerName);
        mu_swprintf(szMessage, I18N::Game::ZenIsInsufficient);
        UI::Chat::PostSystem(szMessage, mu::ui::window::TYPE_ERROR_MESSAGE);
    }
}

void ReceiveDuelEnd(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_DUEL_EXIT)ReceiveBuffer;

    if (Data->nResult != 0)
    {
        return;
    }

    wchar_t playerName[MAX_USERNAME_SIZE + 1]{};
    CMultiLanguage::ConvertFromUtf8(playerName, Data->szID, MAX_USERNAME_SIZE);
    UI::Windows::Hide(mu::ui::window::INTERFACE_DUEL_WINDOW);
    g_DuelMgr.EnableDuel(FALSE);
    g_DuelMgr.SetDuelPlayer(DUEL_ENEMY, MAKEWORD(Data->bIndexL, Data->bIndexH), playerName);

    // After a won duel the winner was already announced (ReceiveDuelResult), so the duel end only closes the duel.
    if (!g_DuelMgr.IsDuelFinished())
    {
        UI::Chat::PostSystem(I18N::Game::TheDuelHasBeenCanceled, mu::ui::window::TYPE_ERROR_MESSAGE);
    }

    g_DuelMgr.SetDuelFinished(FALSE);

    if (g_wtMatchTimeLeft.m_Type == 2)
        g_wtMatchTimeLeft.m_Time = 0;
    g_DuelMgr.EnablePetDuel(FALSE);
}

void ReceiveDuelScore(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_DUEL_SCORE_BROADCAST)ReceiveBuffer;

    if (g_DuelMgr.IsDuelPlayer(MAKEWORD(Data->bIndexL1, Data->bIndexH1), DUEL_HERO))
    {
        g_DuelMgr.SetScore(DUEL_HERO, Data->btDuelScore1);
        g_DuelMgr.SetScore(DUEL_ENEMY, Data->btDuelScore2);
    }
    else if (g_DuelMgr.IsDuelPlayer(MAKEWORD(Data->bIndexL2, Data->bIndexH2), DUEL_HERO))
    {
        g_DuelMgr.SetScore(DUEL_HERO, Data->btDuelScore2);
        g_DuelMgr.SetScore(DUEL_ENEMY, Data->btDuelScore1);
    }
}

void ReceiveDuelHP(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_DUEL_HP_BROADCAST)ReceiveBuffer;

    if (g_DuelMgr.IsDuelPlayer(MAKEWORD(Data->bIndexL1, Data->bIndexH1), DUEL_HERO))
    {
        g_DuelMgr.SetHP(DUEL_HERO, Data->btHP1);
        g_DuelMgr.SetHP(DUEL_ENEMY, Data->btHP2);
        g_DuelMgr.SetSD(DUEL_HERO, Data->btShield1);
        g_DuelMgr.SetSD(DUEL_ENEMY, Data->btShield2);
    }
    else if (g_DuelMgr.IsDuelPlayer(MAKEWORD(Data->bIndexL2, Data->bIndexH2), DUEL_HERO))
    {
        g_DuelMgr.SetHP(DUEL_HERO, Data->btHP2);
        g_DuelMgr.SetHP(DUEL_ENEMY, Data->btHP1);
        g_DuelMgr.SetSD(DUEL_HERO, Data->btShield2);
        g_DuelMgr.SetSD(DUEL_ENEMY, Data->btShield1);
    }
}

void ReceiveDuelChannelList(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_DUEL_CHANNELLIST)ReceiveBuffer;
    for (int i = 0; i < 4; ++i)
    {
        wchar_t name1[MAX_USERNAME_SIZE + 1]{};
        wchar_t name2[MAX_USERNAME_SIZE + 1]{};

        CMultiLanguage::ConvertFromUtf8(name1, Data->channel[i].szID1, MAX_USERNAME_SIZE);
        CMultiLanguage::ConvertFromUtf8(name2, Data->channel[i].szID2, MAX_USERNAME_SIZE);
        g_DuelMgr.SetDuelChannel(i, Data->channel[i].bStart, Data->channel[i].bWatch, name1, name2);
    }
}

void ReceiveDuelWatchRequestReply(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_DUEL_JOINCNANNEL)ReceiveBuffer;
    if (Data->nResult == 0)
    {
        wchar_t name1[MAX_USERNAME_SIZE + 1]{};
        wchar_t name2[MAX_USERNAME_SIZE + 1]{};

        CMultiLanguage::ConvertFromUtf8(name1, Data->szID1, MAX_USERNAME_SIZE);
        CMultiLanguage::ConvertFromUtf8(name2, Data->szID2, MAX_USERNAME_SIZE);

        UI::Windows::Hide(mu::ui::window::INTERFACE_DUELWATCH);

        g_DuelMgr.SetCurrentChannel(Data->nChannelId);
        g_DuelMgr.SetDuelPlayer(DUEL_HERO, MAKEWORD(Data->bIndexL1, Data->bIndexH1), name1);
        g_DuelMgr.SetDuelPlayer(DUEL_ENEMY, MAKEWORD(Data->bIndexL2, Data->bIndexH2), name2);
    }
    else if (Data->nResult == 16)
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines = {
            { I18N::Game::ColosseumIsOccupied, false },
            { I18N::Game::TryItAgainLater, false },
        };
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    else if (Data->nResult == 27)
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines = {
            { I18N::Game::NotAvailable, true },
            { I18N::Game::TooManyPeopleInTheColossum, false },
        };
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    else
    {
    }
}

void ReceiveDuelWatcherJoin(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_DUEL_JOINCNANNEL_BROADCAST)ReceiveBuffer;

    wchar_t name[MAX_USERNAME_SIZE + 1]{};
    CMultiLanguage::ConvertFromUtf8(name, Data->szID, MAX_USERNAME_SIZE);
    g_DuelMgr.AddDuelWatchUser(name);
}

void ReceiveDuelWatchEnd(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_DUEL_LEAVECNANNEL)ReceiveBuffer;
    if (Data->nResult == 0)
    {
        g_DuelMgr.RemoveAllDuelWatchUser();
    }
    else
    {
    }
}

void ReceiveDuelWatcherQuit(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_DUEL_LEAVECNANNEL_BROADCAST)ReceiveBuffer;
    wchar_t name[MAX_USERNAME_SIZE + 1]{};
    CMultiLanguage::ConvertFromUtf8(name, Data->szID, MAX_USERNAME_SIZE);
    g_DuelMgr.RemoveDuelWatchUser(name);
}

void ReceiveDuelWatcherList(const BYTE* ReceiveBuffer)
{
    g_DuelMgr.RemoveAllDuelWatchUser();

    auto Data = (LPPMSG_DUEL_OBSERVERLIST_BROADCAST)ReceiveBuffer;
    for (int i = 0; i < Data->nCount; ++i)
    {
        wchar_t name[MAX_USERNAME_SIZE + 1]{};
        CMultiLanguage::ConvertFromUtf8(name, Data->user[i].szID, MAX_USERNAME_SIZE);
        g_DuelMgr.AddDuelWatchUser(name);
    }
}

void ReceiveDuelResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_DUEL_RESULT_BROADCAST)ReceiveBuffer;
    g_DuelMgr.SetDuelFinished(TRUE);

    wchar_t szMessage[256];
    mu_swprintf(szMessage, I18N::Game::DuelFinishedYouWillBeWarpedBackToTheViallageInDSeconds, 10);
    UI::Chat::PostSystem(szMessage, mu::ui::window::TYPE_SYSTEM_MESSAGE);

    // The duel art as in the invitation, with "Duel Finished" over it where the original put the
    // challenger's name. No accept action: the original's OK only closed the box.
    wchar_t winnerName[MAX_USERNAME_SIZE + 1]{};
    wchar_t loserName[MAX_USERNAME_SIZE + 1]{};
    CMultiLanguage::ConvertFromUtf8(winnerName, Data->szWinner, MAX_USERNAME_SIZE);
    CMultiLanguage::ConvertFromUtf8(loserName, Data->szLoser, MAX_USERNAME_SIZE);

    wchar_t strLine1[256];
    mu_swprintf(strLine1, I18N::Game::SHasJustWon, winnerName);
    wchar_t strLine2[256];
    mu_swprintf(strLine2, I18N::Game::TheDuelWithS, loserName);

    UI::Dialogs::ConfirmRequest cfg;
    cfg.duelCaption = I18N::Game::DuelFinished;
    cfg.lines = {
        {strLine1, false},
        {strLine2, false},
        {L"", false},
    };
    UI::Dialogs::ShowConfirm(std::move(cfg));
    PlayBuffer(SOUND_OPEN_DUELWINDOW);
}

void ReceiveDuelRound(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_DUEL_ROUNDSTART_BROADCAST)ReceiveBuffer;

    if (Data->nFlag == 0)
    {
        g_DuelMgr.SetHP(DUEL_HERO, 100);
        g_DuelMgr.SetHP(DUEL_ENEMY, 100);
        g_DuelMgr.SetSD(DUEL_HERO, 100);
        g_DuelMgr.SetSD(DUEL_ENEMY, 100);
        g_DuelMgr.SetFighterRegenerated(TRUE);
    }
    else if (Data->nFlag == 1)
    {
    }
}

void ReceiveCreateShopTitleViewport(const BYTE* ReceiveBuffer)
{
    auto Header = (LPPSHOPTITLE_HEADERINFO)ReceiveBuffer;

    const auto* pShopTitle =
        reinterpret_cast<const PSHOPTITLE_DATAINFO*>(ReceiveBuffer + sizeof(PSHOPTITLE_HEADERINFO));
    for (int i = 0; i < Header->byCount; i++, pShopTitle++)
    {
        int key = MAKEWORD(pShopTitle->byIndexL, pShopTitle->byIndexH);
        int index = FindCharacterIndex(key);
        if (index >= 0 && index < MAX_CHARACTERS_CLIENT)
        {
            CHARACTER* pPlayer = &CharactersClient[index];

            wchar_t szShopTitle[MAX_SHOPTITLE + 1]{};
            CMultiLanguage::ConvertFromUtf8(szShopTitle, pShopTitle->szTitle, MAX_SHOPTITLE);

            if (pPlayer == Hero)
            {
                wcscpy(g_szPersonalShopTitle, szShopTitle);
                UI::Shop::ShowOwnShopTitle(szShopTitle);
            }

            AddShopTitle(key, pPlayer, szShopTitle);
        }
    }
}

void ReceiveShopTitleChange(const BYTE* ReceiveBuffer)
{
    auto Header = (LPPSHOPTITLE_CHANGEINFO)ReceiveBuffer;

    int key = MAKEWORD(Header->byIndexL, Header->byIndexH);
    int index = FindCharacterIndex(key);
    if (index >= 0 && index < MAX_CHARACTERS_CLIENT)
    {
        CHARACTER* pPlayer = &CharactersClient[index];
        wchar_t szShopTitle[40]{};
        CMultiLanguage::ConvertFromUtf8(szShopTitle, Header->szTitle, MAX_SHOPTITLE);

        wchar_t szID[MAX_USERNAME_SIZE + 1]{};
        CMultiLanguage::ConvertFromUtf8(szID, Header->szId, MAX_USERNAME_SIZE);

        if (wcsncmp(pPlayer->ID, szID, MAX_USERNAME_SIZE) == 0)
            AddShopTitle(key, pPlayer, (const wchar_t*)szShopTitle);
    }
}

void ReceiveSetPriceResult(const BYTE* ReceiveBuffer)
{
    auto Header = (LPPSHOPSETPRICE_RESULTINFO)ReceiveBuffer;

    if (g_IsPurchaseShop != PSHOPWNDTYPE_SALE)
    {
        return;
    }

    if (Header->byResult == 0x01)
    {
        UI::Shop::ForgetReplacedOwnShopPrice(Header->byItemPos);
        return;
    }

    // The server refused the price (Header->byResult == 0x06).
    if (UI::Inventory::HasPickedItem())
    {
        UI::Inventory::DiscardPickedItem();
    }

    if (!UI::Shop::RestoreReplacedOwnShopPrice(Header->byItemPos))
    {
        RemovePersonalItemPrice(UI::Shop::OwnShopPriceTargetIndex(), PSHOPWNDTYPE_SALE);
    }

    SocketClient->ToGameServer()->SendInventoryRequest();

    g_ErrorReport.Write(L"@ [Fault] ReceiveSetPriceResult (result : %d)\n", Header->byResult);
}

void ReceiveCreatePersonalShop(const BYTE* ReceiveBuffer)
{
    auto Header = (LPCREATEPSHOP_RESULSTINFO)ReceiveBuffer;
    if (Header->byResult == 0x01)
    {
        UI::Shop::SetOwnShopOpen(true);
        AddShopTitle(Hero->Key, Hero, g_szPersonalShopTitle);
    }
    else
    {
        // Header->btResult == 0x03
        g_ErrorReport.Write(L"@ [Fault] ReceiveCreatePersonalShop (result : %d)\n", Header->byResult);
    }
}
void ReceiveDestroyPersonalShop(const BYTE* ReceiveBuffer)
{
    auto Header = (LPDESTROYPSHOP_RESULTINFO)ReceiveBuffer;
    if (Header->byResult == 0x01)
    {
        int key = MAKEWORD(Header->byIndexL, Header->byIndexH);
        int index = FindCharacterIndex(key);
        if (index >= 0 && index < MAX_CHARACTERS_CLIENT)
        {
            CHARACTER* pPlayer = &CharactersClient[index];
            if (pPlayer == Hero)
            {
                UI::Shop::SetOwnShopOpen(false);
            }
            RemoveShopTitle(pPlayer);
        }
    }
    else
    {
        g_ErrorReport.Write(L"@ [Fault] ReceiveDestroyPersonalShop (result : %d)\n", Header->byResult);
    }
}

namespace
{
GameLogic::PersonalShop::ItemPrice DecodeShopItemPrice(const GETPSHOPITEM_DATAINFO& shopItem)
{
    return GameLogic::PersonalShop::DecodeExtendedPrice(static_cast<uint32_t>(shopItem.MoneyPrice),
                                                        shopItem.PriceItemType, shopItem.RequiredItemAmount);
}
} // namespace

void ReceivePersonalShopPriceTypes(std::span<const BYTE> ReceiveBuffer)
{
    auto Header = safe_cast<PSHOP_PRICETYPES_HEADERINFO>(ReceiveBuffer);
    if (Header == nullptr)
    {
        assert(false);
        return;
    }

    const auto priceTypesData = ReceiveBuffer.subspan(sizeof(PSHOP_PRICETYPES_HEADERINFO));
    const size_t count = std::min<size_t>(Header->Count, priceTypesData.size() / sizeof(WORD));
    std::vector<uint16_t> priceItemTypes(count);
    for (size_t i = 0; i < count; ++i)
    {
        priceItemTypes[i] =
            static_cast<uint16_t>(priceTypesData[i * sizeof(WORD)] | (priceTypesData[i * sizeof(WORD) + 1] << 8));
    }

    GameLogic::PersonalShop::SetAllowedPriceTypes(priceItemTypes);
}

void ReceivePersonalShopItemList(std::span<const BYTE> ReceiveBuffer)
{
    auto Header = safe_cast<GETPSHOPITEMLIST_HEADERINFO>(ReceiveBuffer);
    if (Header == nullptr)
    {
        assert(false);
        return;
    }

    if (Header->byResult == Success)
    {
        g_PersonalShopSeller.Initialize();

        wchar_t shopName[MAX_SHOPTITLE + 1]{};
        CMultiLanguage::ConvertFromUtf8(shopName, Header->szShopTitle, MAX_SHOPTITLE);
        UI::Shop::OpenBrowsedShop(shopName);

        RemoveAllPerosnalItemPrice(PSHOPWNDTYPE_PURCHASE); //. clear item price table
        int Offset = sizeof(GETPSHOPITEMLIST_HEADERINFO);
        for (int i = 0; i < Header->ItemCount; i++)
        {
            auto pShopItem = safe_cast<GETPSHOPITEM_DATAINFO>(ReceiveBuffer.subspan(Offset));
            if (pShopItem == nullptr)
            {
                assert(false);
                return;
            }

            Offset += 9;
            auto itemData = ReceiveBuffer.subspan(Offset);
            int length = CalcItemLength(itemData);
            itemData = itemData.subspan(0, length);

            const auto price = DecodeShopItemPrice(*pShopItem);
            if (price.Amount > 0)
            {
                UI::Shop::AddBrowsedShopItem({ pShopItem->ItemSlot, itemData });
                AddPersonalItemPrice(pShopItem->ItemSlot, price, PSHOPWNDTYPE_PURCHASE);
            }
            else
            {
                g_ConsoleDebug->Write(MCD_ERROR,
                                      L"[ReceivePersonalShopItemList]Item Count : %d, Item Index : %d, Item Price : %d",
                                      Header->ItemCount, i, pShopItem->MoneyPrice);

                g_ErrorReport.Write(L"@ ReceivePersonalShopItemList - item price less than zero(%d)\n",
                                    pShopItem->MoneyPrice);

                UI::Windows::Hide(mu::ui::window::INTERFACE_INVENTORY);
                UI::Windows::Hide(mu::ui::window::INTERFACE_MYSHOP_INVENTORY);
                UI::Windows::Hide(mu::ui::window::INTERFACE_PURCHASESHOP_INVENTORY);

                return;
            }

            Offset += length;
        }

        int key = MAKEWORD(Header->byIndexL, Header->byIndexH);
        int index = FindCharacterIndex(key);

        UI::Shop::SetBrowsedShopCharacterIndex(index);
    }
    else
    {
        switch (Header->byResult)
        {
        case Fail1:
        {
            UI::Chat::PostSystem(I18N::Game::StoreIsNotOpenAtTheMoment, mu::ui::window::TYPE_ERROR_MESSAGE);
        }
        break;
        case Fail2:
        default:
            g_ErrorReport.Write(L"@ [Fault] ReceivePersonalShopItemList (result : %d)\n", Header->byResult);
        }
    }

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x05 [ReceivePersonalShopItemList]");
}

void ReceiveRefreshItemList(std::span<const BYTE> ReceiveBuffer)
{
    auto Header = safe_cast<GETPSHOPITEMLIST_HEADERINFO>(ReceiveBuffer);
    if (Header == nullptr)
    {
        assert(false);
        return;
    }

    int Offset = sizeof(GETPSHOPITEMLIST_HEADERINFO);
    int key = MAKEWORD(Header->byIndexL, Header->byIndexH);
    if (Header->byResult == Success && Hero->Key == key)
    {
        std::vector<UI::Shop::ShopItem> items;
        for (int i = 0; i < Header->ItemCount; i++)
        {
            auto pShopItem = safe_cast<GETPSHOPITEM_DATAINFO>(ReceiveBuffer.subspan(Offset));
            if (pShopItem == nullptr)
            {
                assert(false);
                return;
            }

            Offset += 9;
            auto itemData = ReceiveBuffer.subspan(Offset);
            int length = CalcItemLength(itemData);
            itemData = itemData.subspan(0, length);

            items.push_back({ pShopItem->ItemSlot, itemData });
            AddPersonalItemPrice(pShopItem->ItemSlot, DecodeShopItemPrice(*pShopItem), PSHOPWNDTYPE_SALE);

            Offset += length;
        }

        g_bEnablePersonalShop = true;
        wchar_t shopName[MAX_SHOPTITLE + 1]{};
        CMultiLanguage::ConvertFromUtf8(shopName, Header->szShopTitle, MAX_SHOPTITLE);
        wcscpy(g_szPersonalShopTitle, shopName);
        AddShopTitle(key, Hero, shopName);
        UI::Shop::ReplaceOwnShopItems(items, shopName);
    }
    else if (Header->byResult == Success && g_IsPurchaseShop == PSHOPWNDTYPE_PURCHASE)
    {
        std::vector<UI::Shop::ShopItem> items;

        for (int i = 0; i < Header->ItemCount; i++)
        {
            auto pShopItem = safe_cast<GETPSHOPITEM_DATAINFO>(ReceiveBuffer.subspan(Offset));
            if (pShopItem == nullptr)
            {
                assert(false);
                return;
            }

            Offset += 9;
            auto itemData = ReceiveBuffer.subspan(Offset);
            int length = CalcItemLength(itemData);
            itemData = itemData.subspan(0, length);

            items.push_back({ pShopItem->ItemSlot, itemData });
            AddPersonalItemPrice(pShopItem->ItemSlot, DecodeShopItemPrice(*pShopItem), PSHOPWNDTYPE_PURCHASE);

            Offset += length;
        }
        UI::Shop::ReplaceBrowsedShopItems(items);
    }
    else
    {
        if (Header->byResult == 0x01)
        {
            const int uiCntInvenCtrl = UI::Shop::BrowsedShopItemCount();
            g_ErrorReport.Write(L"@ [Notice] ReceiveRefreshItemList (InventoryCtrl Count Items(%d))\n", uiCntInvenCtrl);
        }
        else
        {
            g_ErrorReport.Write(L"@ [Fault] ReceiveRefreshItemList (result : %d)\n", Header->byResult);
        }
    }
}

void ReceivePurchaseItem(std::span<const BYTE> ReceiveBuffer)
{
    auto Header = safe_cast<PURCHASEITEM_RESULTINFO>(ReceiveBuffer);
    if (Header == nullptr)
    {
        assert(false);
        return;
    }

    if (Header->Result == PURCHASEITEM_RESULTINFO::BoughtSuccessfully)
    {
        if (UI::Windows::IsVisible(mu::ui::window::INTERFACE_PURCHASESHOP_INVENTORY))
        {
            const int purchaseIndex = UI::Shop::BrowsedShopPurchaseIndex();
            RemovePersonalItemPrice(purchaseIndex, PSHOPWNDTYPE_PURCHASE);
            UI::Shop::RemoveBrowsedShopItem(purchaseIndex);
        }
        else
        {
            RemoveAllPerosnalItemPrice(PSHOPWNDTYPE_PURCHASE);
        }

        auto itemindex = Header->ItemSlot;
        auto offset = sizeof(PURCHASEITEM_RESULTINFO);
        auto itemData = ReceiveBuffer.subspan(offset);

        if (IsMainInventorySlot(itemindex) || IsInventoryExtensionSlot(itemindex))
        {
            UI::Inventory::InsertItem(itemindex, itemData);
        }
    }
    else if (Header->Result == PURCHASEITEM_RESULTINFO::NameMismatchOrPriceMissing)
    {
        UI::Chat::PostSystem(I18N::Game::FailedToPurchasePleaseTryAgain, mu::ui::window::TYPE_ERROR_MESSAGE);
        UI::Windows::Hide(mu::ui::window::INTERFACE_MYSHOP_INVENTORY);
        UI::Windows::Hide(mu::ui::window::INTERFACE_PURCHASESHOP_INVENTORY);
    }
    else
    {
        switch (Header->Result)
        {
        case PURCHASEITEM_RESULTINFO::LackOfMoney:
        {
            UI::Chat::PostSystem(I18N::Game::YouAreShortOfZen, mu::ui::window::TYPE_ERROR_MESSAGE);
        }
        break;
        case PURCHASEITEM_RESULTINFO::MoneyOverflowOrNotEnoughSpace:
        {
            UI::Chat::PostSystem(I18N::Game::InventoryIsFull, mu::ui::window::TYPE_ERROR_MESSAGE);
        }
        break;
        case PURCHASEITEM_RESULTINFO::LackOfPriceCurrency:
            // The server tells which amount of jewels or coins is missing in a message.
            break;
        case PURCHASEITEM_RESULTINFO::ItemBlock:
        default:
            g_ErrorReport.Write(L"@ [Fault] ReceivePurchaseItem (result : %d)\n", Header->Result);
        }
        UI::Inventory::RestorePickedItem();
    }
}

void NotifySoldItem(const BYTE* ReceiveBuffer)
{
    auto Header = (LPSOLDITEM_RESULTINFO)ReceiveBuffer;
    wchar_t szId[MAX_USERNAME_SIZE + 2] = {0};

    CMultiLanguage::ConvertFromUtf8(szId, Header->szId, MAX_USERNAME_SIZE);
    wchar_t Text[100];
    mu_swprintf(Text, I18N::Game::ItemWasSoldToS, szId);
    UI::Chat::PostSystem(Text, mu::ui::window::TYPE_SYSTEM_MESSAGE);
}

void NotifyClosePersonalShop(const BYTE* ReceiveBuffer)
{
    if (g_IsPurchaseShop == PSHOPWNDTYPE_PURCHASE)
    {
        UI::Windows::Hide(mu::ui::window::INTERFACE_MYSHOP_INVENTORY);
        UI::Windows::Hide(mu::ui::window::INTERFACE_PURCHASESHOP_INVENTORY);

        UI::Chat::PostSystem(I18N::Game::TheOtherCharacterHasClosedTheStore, mu::ui::window::TYPE_ERROR_MESSAGE);
    }
}

void ReceiveDisplayEffectViewport(const BYTE* ReceiveBuffer)
{
    auto Header = (LPDISPLAYEREFFECT_NOTIFYINFO)ReceiveBuffer;

    int key = MAKEWORD(Header->byIndexL, Header->byIndexH);
    int index = FindCharacterIndex(key);
    if (index >= 0 && index < MAX_CHARACTERS_CLIENT)
    {
        CHARACTER* pPlayer = &CharactersClient[index];
        OBJECT* o = &pPlayer->Object;
        if (o->Kind == KIND_PLAYER)
        {
            switch (Header->byType)
            {
            case 0x01: //. HP up
            {
#ifdef ENABLE_POTION_EFFECT
                CreateEffect(BITMAP_MAGIC + 1, o->Position, o->Angle, o->Light, 5, o);
#endif // ENABLE_POTION_EFFECT
            }
            break;
            case 0x02: //. MP up
            {
            }
            break;
            case 0x10: //. Level up
            {
                if (gCharacterManager.IsMasterLevel(pPlayer->Class) == true)
                {
                    CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 45, o, 80, 2);
                    for (int i = 0; i < 19; ++i)
                    {
                        CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 46, o, 80, 2);
                    }
                }
                else
                {
                    for (int i = 0; i < 15; ++i)
                    {
                        CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 0, o, 40, 2);
                    }
                    CreateEffect(BITMAP_MAGIC + 1, o->Position, o->Angle, o->Light, 0, o);
                }
                PlayBuffer(SOUND_LEVEL_UP);
            }
            break;
            case 0x03:
            {
                CreateEffect(BITMAP_MAGIC + 1, o->Position, o->Angle, o->Light, 5, o);
            }
            break;

            case 0x11:
            {
                if (!gMapManager.InChaosCastle())
                {
                    CreateEffect(MODEL_SHIELD_CRASH, o->Position, o->Angle, o->Light, 0, o);
                    PlayBuffer(SOUND_SHIELDCLASH);
                }
            }
            break;
            } //. end of switch
        } //. end of (o->Kind == KIND_PLAYER)
    }
}

int g_iMaxLetterCount = 0;

void ReceiveFriendList(const BYTE* ReceiveBuffer)
{
    auto Header = (LPFS_FRIEND_LIST_HEADER)ReceiveBuffer;
    int iMoveOffset = sizeof(FS_FRIEND_LIST_HEADER);
    std::vector<std::wstring> names;
    std::vector<UI::Social::FriendEntry> friends;
    names.reserve(Header->Count);
    friends.reserve(Header->Count);
    wchar_t szName[MAX_USERNAME_SIZE + 1] = {0};
    for (int i = 0; i < Header->Count; ++i)
    {
        auto Data = (LPFS_FRIEND_LIST_DATA)(ReceiveBuffer + iMoveOffset);
        CMultiLanguage::ConvertFromUtf8(szName, Data->Name, MAX_USERNAME_SIZE);
        szName[MAX_USERNAME_SIZE] = '\0';
        names.emplace_back(szName);
        friends.push_back({ {}, Data->Server });
        iMoveOffset += sizeof(FS_FRIEND_LIST_DATA);
    }
    for (size_t i = 0; i < friends.size(); ++i)
        friends[i].name = names[i];
    // The friend server is up, so sending is enabled again.
    UI::Social::ReplaceFriendList(friends);

    if (g_iChatInputType == 0)
    {
        SocketClient->ToGameServer()->SendSetFriendOnlineState(2);
    }

    g_iMaxLetterCount = Header->MaxMemo;

    if (Header->MemoCount > 0)
    {
        wchar_t temp[MAX_TEXT_LENGTH + 1];
        mu_swprintf(temp, I18N::Game::DLettersAreSavedInYourMailboxMaxD, Header->MemoCount, Header->MaxMemo);
        UI::Chat::PostSystem(temp, mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }
}

void ReceiveAddFriendResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPFS_FRIEND_RESULT)ReceiveBuffer;

    wchar_t szName[MAX_USERNAME_SIZE + 1] = {0};
    CMultiLanguage::ConvertFromUtf8(szName, Data->Name, MAX_USERNAME_SIZE);
    szName[MAX_USERNAME_SIZE] = '\0';

    wchar_t szText[MAX_TEXT_LENGTH + 1] = {0};
    CMultiLanguage::ConvertFromUtf8(szText, Data->Name, MAX_USERNAME_SIZE);
    szText[MAX_USERNAME_SIZE] = '\0';

    switch (Data->Result)
    {
    case 0x00:
        wcscat(szText, I18N::Game::IDDoesNotExist);
        UI::Social::ShowNotice(szText);
        break;
    case 0x01:
    {
        UI::Chat::PostSystem(I18N::Game::TheFriendSStatusWillBe, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        UI::Social::FriendAdded(szName, Data->Server);
    }
    break;
    case 0x03:
        wcscpy(szText, I18N::Game::YouCannotAddMorePleaseDeleteToAdd);
        UI::Social::ShowNotice(szText);
        break;
    case 0x04:
        wcscat(szText, I18N::Game::IsAlreadyRegistered);
        UI::Social::ShowNotice(szText);
        break;
    case 0x05:
        wcscpy(szText, I18N::Game::YouCannotRegisterYourOwnID);
        UI::Social::ShowNotice(szText);
        break;
    case 0x06:
        wcscpy(szText, I18N::Game::TheOtherCharacterMustBeOverLevel6);
        UI::Social::ShowNotice(szText);
        break;
    default:
        break;
    }
}

void ReceiveRequestAcceptAddFriend(const BYTE* ReceiveBuffer)
{
    auto Data = (LPFS_ACCEPT_ADD_FRIEND_RESULT)ReceiveBuffer;

    wchar_t szName[MAX_USERNAME_SIZE + 1] = {0};
    CMultiLanguage::ConvertFromUtf8(szName, Data->Name, MAX_USERNAME_SIZE);
    szName[MAX_USERNAME_SIZE] = '\0';

    wchar_t szText[MAX_TEXT_LENGTH + 1] = {0};
    CMultiLanguage::ConvertFromUtf8(szText, Data->Name, MAX_USERNAME_SIZE);
    szText[MAX_USERNAME_SIZE] = '\0';

    mu_swprintf(szText, L"%ls %ls", szText,
                I18N::Game::HasRequestedToListYouAsAFriend); // " has requested to list you as a friend."

    UI::Social::ShowFriendRequest(szText, szName);
    PlayBuffer(SOUND_FRIEND_LOGIN_ALERT);
}

void ReceiveDeleteFriendResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPFS_FRIEND_RESULT)ReceiveBuffer;

    wchar_t szName[MAX_USERNAME_SIZE + 1] = {0};
    CMultiLanguage::ConvertFromUtf8(szName, Data->Name, MAX_USERNAME_SIZE);
    szName[MAX_USERNAME_SIZE] = '\0';

    switch (Data->Result)
    {
    case 0x00:
        UI::Social::ShowNotice(I18N::Game::CouldnTDelete);
        break;
    case 0x01:
        UI::Social::FriendRemoved(szName);
        break;
    default:
        break;
    }
}

void ReceiveFriendStateChange(const BYTE* ReceiveBuffer)
{
    auto Data = (LPFS_FRIEND_STATE_CHANGE)ReceiveBuffer;

    wchar_t szName[MAX_USERNAME_SIZE + 1] = {0};
    CMultiLanguage::ConvertFromUtf8(szName, Data->Name, MAX_USERNAME_SIZE);
    szName[MAX_USERNAME_SIZE] = '\0';

    // 0xFC: the friend server itself is gone; 0xFD and up: this friend is offline.
    if (Data->Server == 0xFC)
    {
        UI::Social::FriendServerLost(Data->Server);
        return;
    }
    UI::Social::FriendStateChanged(szName, Data->Server, Data->Server >= 0xFD);
}

void ReceiveLetterSendResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPFS_SEND_LETTER_RESULT)ReceiveBuffer;
    switch (Data->Result)
    {
    case 0x00:
        UI::Social::LetterSendFailed(Data->WindowGuid, I18N::Game::TheLetterCouldNotBeSentPleaseTryAgain);
        break;
    case 0x01:
    {
        UI::Social::LetterSent(Data->WindowGuid);
        wchar_t temp[MAX_TEXT_LENGTH + 1];
        mu_swprintf(temp, I18N::Game::LetterHasBeenSentCostDZen, UI::Social::LetterCost);
        UI::Chat::PostSystem(temp, mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }
    break;
    case 0x02:
        UI::Social::LetterSendFailed(Data->WindowGuid, I18N::Game::TheLetterCanTBeSentBecauseTheReceiverSMailBoxIsFull);
        break;
    case 0x03:
        UI::Social::LetterSendFailed(Data->WindowGuid, I18N::Game::EitherTheReceiverDoesNotExistOrThereIsNoMailBox);
        break;
    case 0x04:
        UI::Social::LetterSendFailed(Data->WindowGuid, I18N::Game::YouCannotSendALetterToYourself);
        break;
    case 0x06:
        UI::Social::LetterSendFailed(Data->WindowGuid, I18N::Game::TheOtherCharacterMustBeOverLevel6);
        break;
    case 0x07:
        UI::Social::LetterSendFailed(Data->WindowGuid, I18N::Game::YouAreShortOfZen);
        break;
    default:
        break;
    };
}

void ReceiveLetter(const BYTE* ReceiveBuffer)
{
    auto Data = (LPFS_LETTER_ALERT)ReceiveBuffer;

    wchar_t szDate[MAX_LETTER_DATE_LENGTH + 1] = {};
    CMultiLanguage::ConvertFromUtf8(szDate, Data->Date, MAX_LETTER_DATE_LENGTH);

    wchar_t szTime[MAX_LETTER_TIME_LENGTH + 1] = {};
    CMultiLanguage::ConvertFromUtf8(szTime, Data->Time, MAX_LETTER_TIME_LENGTH);

    wchar_t szName[MAX_USERNAME_SIZE + 1] = {};
    CMultiLanguage::ConvertFromUtf8(szName, Data->Name, MAX_USERNAME_SIZE);
    szName[MAX_USERNAME_SIZE] = '\0';

    wchar_t szSubject[MAX_TEXT_LENGTH + 1] = {};
    CMultiLanguage::ConvertFromUtf8(szSubject, Data->Subject, MAX_USERNAME_SIZE);
    szSubject[MAX_USERNAME_SIZE] = '\0';

    const UI::Social::LetterSummary letter{ Data->Index, szName, szSubject, szDate, szTime };
    switch (Data->Read)
    {
    case 0x02: // just arrived
        PlayBuffer(SOUND_FRIEND_MAIL_ALERT);
        UI::Chat::PostSystem(I18N::Game::NewMailHasArrived, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        UI::Social::NewLetterArrived(letter);
        break;
    case 0x00:
    case 0x01:
        UI::Social::LetterListed(letter, Data->Read);
        break;
    default:
        break;
    };

    if (UI::Social::LetterCount() >= g_iMaxLetterCount)
    {
        UI::Chat::PostSystem(I18N::Game::YourMailboxIsFullYouMustDeleteLettersToReceiveNewOnes,
                                 mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }
}

void ReceiveLetterText(std::span<const BYTE> ReceiveBuffer)
{
    auto Data = safe_cast<FS_LETTER_TEXT_HEADER>(ReceiveBuffer);
    if (Data == nullptr)
    {
        assert(false);
        return;
    }

    UI::Social::LetterBody body;
    body.index = Data->Index;

    auto* pLetterText = (char*)ReceiveBuffer.subspan(sizeof(FS_LETTER_TEXT_HEADER)).data();
    wchar_t letterText[1000 + 1] = {};
    CMultiLanguage::ConvertFromUtf8(letterText, pLetterText, MAX_LETTERTEXT_LENGTH);
    letterText[MAX_LETTERTEXT_LENGTH] = '\0';
    body.text = letterText;

    // The sender's portrait: PhotoDir packs the angle in 6-degree steps (low 6 bits) and the zoom
    // in 10% steps from 80% (high 2 bits).
    static_assert(std::tuple_size_v<decltype(body.equipment)> == EQUIPMENT_LENGTH_EXTENDED);
    body.classType = gCharacterManager.ChangeServerClassTypeToClientClassType(Data->Class);
    std::copy(std::begin(Data->Equipment), std::end(Data->Equipment), body.equipment.begin());
    body.animation = Data->PhotoAction + AT_ATTACK1;
    const int iAngle = Data->PhotoDir & 0x3F;
    const int iZoom = (Data->PhotoDir & 0xC0) >> 6;
    body.angleDegrees = static_cast<float>(iAngle * 6);
    body.zoom = (iZoom * 10 + 80) / 100.0f;

    UI::Social::LetterBodyReceived(body);
}

void ReceiveLetterDeleteResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPFS_LETTER_RESULT)ReceiveBuffer;
    switch (Data->Result)
    {
    case 0x00:
        UI::Social::ShowNotice(I18N::Game::CouldnTDeleteLetter);
        break;
    case 0x01:
        UI::Social::LetterDeleted(Data->Index);
        break;
    default:
        break;
    };
}

void ReceiveCreateChatRoomResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPFS_CHAT_CREATE_RESULT)ReceiveBuffer;

    wchar_t szName[MAX_USERNAME_SIZE + 1] = {0};
    CMultiLanguage::ConvertFromUtf8(szName, Data->ID, MAX_USERNAME_SIZE);

    wchar_t szIP[sizeof(Data->IP) + 1]{};
    CMultiLanguage::ConvertFromUtf8(szIP, Data->IP, sizeof(Data->IP));

    switch (Data->Result)
    {
    case 0x00:
        UI::Social::ChatRoomRefused(szName, I18N::Game::TheConversationCannotContinue);
        break;
    case 0x01:
    {
        // Type: 0 the room this player asked for, 1 a friend's, 2 one this player was invited to.
        const UI::Social::ChatRoomTicket ticket{ szIP, Data->RoomNumber, Data->Ticket };
        switch (Data->Type)
        {
        case 0: UI::Social::ChatRoomOpened(szName, UI::Social::ChatRoomArrival::Requested, ticket); break;
        case 1: UI::Social::ChatRoomOpened(szName, UI::Social::ChatRoomArrival::FromFriend, ticket); break;
        case 2: UI::Social::ChatRoomOpened(szName, UI::Social::ChatRoomArrival::Invited, ticket); break;
        default: UI::Social::EndChatRoomRequest(szName); break;
        }
        break;
    }
    case 0x02:
        UI::Social::ChatRoomRefused(szName, I18N::Game::TheChatServerIsNowUnavailable);
        break;
    default:
        break;
    };
}

void ReceiveChatRoomInviteResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPFS_CHAT_INVITE_RESULT)ReceiveBuffer;

    switch (Data->Result)
    {
    case 0x00:
        UI::Social::ChatInviteAnswered(Data->WindowGuid, UI::Social::ChatInviteOutcome::Offline);
        break;
    case 0x01:
        UI::Social::ChatInviteAnswered(Data->WindowGuid, UI::Social::ChatInviteOutcome::Invited);
        break;
    case 0x03:
        UI::Social::ChatInviteAnswered(Data->WindowGuid, UI::Social::ChatInviteOutcome::ListFull);
        break;
    default:
        break;
    };
}

// Selects the skill on the first bound key from 1 to 5 (#1166). The skill at index 0 of the server's list,
// which stays selected otherwise, may sit on keys 6 to 0 and flip the HUD to that row on every login.
static void SelectFirstRowSkill()
{
    namespace Hotkeys = GameLogic::Skills::HotkeyConfiguration;
    std::array<int, Hotkeys::HotkeyCount> skillIndexOfHotkey{};
    for (int hotkey = 0; hotkey < Hotkeys::HotkeyCount; ++hotkey)
    {
        skillIndexOfHotkey[hotkey] = UI::Hud::GetSkillHotkey(hotkey);
    }

    const int skillIndex = Hotkeys::InitialSkillIndex(skillIndexOfHotkey);
    if (skillIndex != Hotkeys::NoSkillIndex)
    {
        Hero->CurrentSkill = static_cast<BYTE>(skillIndex);
    }
}

void ReceiveOption(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_OPTION)ReceiveBuffer;

    UI::Hud::ClearSkillHotkeys();

    namespace Hotkeys = GameLogic::Skills::HotkeyConfiguration;
    int iHotKey;
    for (int i = 0; i < Hotkeys::HotkeyCount; ++i)
    {
        int iIndex = i * Hotkeys::BytesPerHotkey;
        iHotKey = Hotkeys::SkillNumber(Data->HotKey[iIndex], Data->HotKey[iIndex + 1]);

        // Zeros (OpenMU's default) would bind the hotkey to the first empty skill slot, which then shows
        // the next learned skill.
        if (Hotkeys::IsAssigned(static_cast<uint16_t>(iHotKey)))
        {
            for (int j = 0; j < MAX_SKILL_SLOTS; ++j)
            {
                if (iHotKey == CharacterAttribute->Skill[j])
                {
                    UI::Hud::SetSkillHotkey(i, j);
                    break;
                }
            }
        }
    }
    SelectFirstRowSkill();

    UI::Options::ApplySaved((Data->GameOption & AUTOATTACK_ON) == AUTOATTACK_ON,
                            (Data->GameOption & WHISPER_SOUND_ON) == WHISPER_SOUND_ON,
                            (Data->GameOption & SLIDE_HELP_OFF) != SLIDE_HELP_OFF);

    BYTE byQLevel, byWLevel, byELevel, byRLevel;
    byQLevel = (Data->QWERLevel & 0xFF000000) >> 24;
    byWLevel = (Data->QWERLevel & 0x00FF0000) >> 16;
    byELevel = (Data->QWERLevel & 0x0000FF00) >> 8;
    byRLevel = Data->QWERLevel & 0x000000FF;

    UI::Hud::SetItemHotkey(UI::Hud::ItemHotkey::Q, Data->KeyQWE[0] + ITEM_POTION, byQLevel);
    UI::Hud::SetItemHotkey(UI::Hud::ItemHotkey::W, Data->KeyQWE[1] + ITEM_POTION, byWLevel);
    UI::Hud::SetItemHotkey(UI::Hud::ItemHotkey::E, Data->KeyQWE[2] + ITEM_POTION, byELevel);

    const bool chatBoxRestored = UI::Options::ApplySavedChatBox(Data->ChatLogBox);

    UI::Hud::SetItemHotkey(UI::Hud::ItemHotkey::R, Data->KeyR + ITEM_POTION, byRLevel);

    SetKeyConfigurationReceived(true, chatBoxRestored);
}

void ReceiveEventChipInfomation(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_EVENT_CHIP_INFO)ReceiveBuffer;

    UI::Windows::HideAll();
    g_bEventChipDialogEnable = Data->m_byType + 1;
    g_shEventChipCount = Data->m_nChipCount;

    if (g_bEventChipDialogEnable == EVENT_SCRATCH_TICKET)
    {
        UI::Windows::Show(mu::ui::window::INTERFACE_GOLD_BOWMAN);
        g_bEventChipDialogEnable = 0;
    }

    if (g_bEventChipDialogEnable == EVENT_LENA)
    {
        UI::Windows::Show(mu::ui::window::INTERFACE_GOLD_BOWMAN_LENA);
        g_bEventChipDialogEnable = 0;

        if (Data->m_shMutoNum[0] != -1 && Data->m_shMutoNum[1] != -1 && Data->m_shMutoNum[2] != -1)
        {
            memcpy(g_shMutoNumber, Data->m_shMutoNum, sizeof(short) * 3);
        }
    }

    if (g_bEventChipDialogEnable == EVENT_SCRATCH_TICKET)
    {
        ZeroMemory(g_strGiftName, sizeof(char) * 64);

        ClearInput(FALSE);
        InputTextMax[0] = 12;
        InputNumber = 1;
        InputEnable = false;
        GoldInputEnable = false;
        InputGold = 0;
        StorageGoldFlag = 0;
        g_bScratchTicket = true;
    }
}

void ReceiveEventChip(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_EVENT_CHIP)ReceiveBuffer;
    if (Data->m_unChipCount != 0xFFFFFFFF)
        g_shEventChipCount = Data->m_unChipCount;
}

void ReceiveBuffState(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ITEMEFFECTCANCEL)ReceiveBuffer;

    auto bufftype = static_cast<eBuffState>(Data->byBuffType);

    if (bufftype == eBuffNone || bufftype >= eBuff_Count)
        return;

    if (Data->byEffectOption == 0)
    {
        RegisterBuff(bufftype, (&Hero->Object), Data->wEffectTime);

        if (bufftype == eBuff_HelpNpc)
        {
            UI::Chat::PostSystem(I18N::Game::DamageAndDefenseIncreasedWithABlessing, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        }
    }
    else
    {
        UnRegisterBuff(bufftype, (&Hero->Object));
    }
}

void ReceiveMutoNumber(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_MUTONUMBER)ReceiveBuffer;

    if (Data->m_shMutoNum[0] != -1 && Data->m_shMutoNum[1] != -1 && Data->m_shMutoNum[2] != -1)
    {
        memcpy(g_shMutoNumber, Data->m_shMutoNum, sizeof(short) * 3);
    }
}

void ReceiveServerImmigration(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;

    switch (Data->Value)
    {
    case 0:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines.push_back({ I18N::Game::ThePasswordYouHaveEnteredIsIncorrect, false });
        UI::Dialogs::ShowConfirm(std::move(cfg));
        break;
    }
    case 1:
        mu::ui::window::CreateOkMessageBox(L"ReceiveServerImmigration");
        break;
    }
}

void ReceiveScratchResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_SCRATCH_TICKET_EVENT)ReceiveBuffer;

    switch (Data->m_byIsRegistered)
    {
    case 0:
        mu::ui::window::CreateOkMessageBox(I18N::Game::YouHaveSuccessfullyRegistered);
        break;
    case 1:
        mu::ui::window::CreateOkMessageBox(I18N::Game::ThisSerialNumberHasAlreadyBeenRegistered);
        break;
    case 2:
        mu::ui::window::CreateOkMessageBox(I18N::Game::YouHaveExceededTheMaxRegistrationNumber);
        break;
    case 3:
        mu::ui::window::CreateOkMessageBox(I18N::Game::WrongSerialNumber);
        break;
    case 4:
        mu::ui::window::CreateOkMessageBox(I18N::Game::UnknownError);
        break;

    case 5:
        mu::ui::window::CreateOkMessageBox(I18N::Game::YouHaveAlreadyRegistered);
        break;
    }

    CMultiLanguage::ConvertFromUtf8(g_strGiftName, Data->m_strGiftName, sizeof Data->m_strGiftName);
}

void ReceivePlaySoundEffect(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_PLAY_SOUND_EFFECT)ReceiveBuffer;

    switch (Data->wEffectNum)
    {
    case 0:
        PlayBuffer(SOUND_RING_EVENT_READY);
        break;
    case 1:
        PlayBuffer(SOUND_RING_EVENT_START);
        break;
    case 2:
        PlayBuffer(SOUND_RING_EVENT_END);
        break;
    default:
        break;
    }
}

void ReceiveEventCount(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_EVENT_COUNT)ReceiveBuffer;

    g_csQuest.SetEventCount(Data->m_wEventType, Data->m_wLeftEnterCount);
}

void ReceiveQuestHistory(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_QUEST_HISTORY)ReceiveBuffer;

    g_csQuest.setQuestLists(Data->m_byQuest, Data->m_byCount, Hero->Class);
}

void ReceiveQuestState(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_QUEST_STATE)ReceiveBuffer;

    g_csQuest.setQuestList(Data->m_byQuestIndex, Data->m_byState);
    UI::Windows::HideAll();
    UI::Windows::Show(mu::ui::window::INTERFACE_NPCQUEST);
    App::Control::Events::RecordQuestStateChanged(Data->m_byQuestIndex, g_csQuest.getQuestState2(Data->m_byQuestIndex));
}

void ReceiveQuestResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_QUEST_RESULT)ReceiveBuffer;

    if (Data->m_byResult == 0)
    {
        g_csQuest.setQuestList(Data->m_byQuestIndex, Data->m_byState);
        UI::Windows::HideAll();
        UI::Windows::Show(mu::ui::window::INTERFACE_NPCQUEST);
        App::Control::Events::RecordQuestStateChanged(Data->m_byQuestIndex,
                                                      g_csQuest.getQuestState2(Data->m_byQuestIndex));
    }
}

void ReceiveQuestPrize(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_QUEST_REPARATION)ReceiveBuffer;

    WORD Key = ((WORD)(Data->m_byKeyH) << 8) + Data->m_byKeyL;
    Key &= 0x7FFF;
    int Index = FindCharacterIndex(Key);

    switch (Data->m_byReparation)
    {
    case 200:
    {
        CHARACTER* c = &CharactersClient[Index];

        if (c == Hero)
        {
            CharacterAttribute->LevelUpPoint += Data->m_byNumber;
        }

        OBJECT* o = &c->Object;

        vec3_t Position;
        VectorCopy(o->Position, Position);
        for (int i = 0; i < 15; ++i)
        {
            CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 0, o, 40, 2);
        }
        CreateEffect(BITMAP_MAGIC + 1, o->Position, o->Angle, o->Light, 0, o);
        PlayBuffer(SOUND_CHANGE_UP);
    }
    break;

    case 201:
    {
        // Evolution from 1st to 2nd class
        CHARACTER* c = &CharactersClient[Index];
        OBJECT* o = &c->Object;
        vec3_t Position;

        auto byClass = gCharacterManager.ChangeServerClassTypeToClientClassType(
            static_cast<SERVER_CLASS_TYPE>((Data->m_byNumber >> 3)));
        if (2 != gCharacterManager.GetStepClass(byClass))
            break;

        c->Class = byClass;
        c->SkinIndex = gCharacterManager.GetSkinModelIndex(c->Class);

        if (Hero == c)
        {
            CharacterAttribute->Class = c->Class;
        }

        VectorCopy(o->Position, Position);
        Position[2] += 200.f;
        for (int i = 0; i < 15; ++i)
        {
            CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 0, o, 40, 2);
            CreateJoint(BITMAP_FLARE, Position, Position, o->Angle, 10, o, 40, 2);
        }
        CreateEffect(BITMAP_MAGIC + 1, o->Position, o->Angle, o->Light, 0, o);

        SetChangeClass(c);
        SetAction(o, PLAYER_SALUTE1);

        PlayBuffer(SOUND_CHANGE_UP);
    }
    break;

    case 202:
    {
        CHARACTER* c = &CharactersClient[Index];
        OBJECT* o = &c->Object;
        vec3_t Position;

        if (Hero == c)
        {
            CharacterAttribute->LevelUpPoint += Data->m_byNumber;
        }

        VectorCopy(o->Position, Position);
        Position[2] += 200.f;
        for (int i = 0; i < 15; ++i)
        {
            CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 0, o, 40, 2);
            CreateJoint(BITMAP_FLARE, Position, Position, o->Angle, 10, o, 40, 2);
        }
        CreateEffect(BITMAP_MAGIC + 1, o->Position, o->Angle, o->Light, 0, o);

        SetChangeClass(c);
        SetAction(o, PLAYER_SALUTE1);
        PlayBuffer(SOUND_CHANGE_UP);
    }
    break;

    case 203:
    {
        CHARACTER* c = &CharactersClient[Index];
        OBJECT* o = &c->Object;
        vec3_t Position;

        VectorCopy(o->Position, Position);
        Position[2] += 200.f;
        for (int i = 0; i < 15; ++i)
        {
            CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 0, o, 40, 2);
            CreateJoint(BITMAP_FLARE, Position, Position, o->Angle, 10, o, 40, 2);
        }
        CreateEffect(BITMAP_MAGIC + 1, o->Position, o->Angle, o->Light, 0, o);

        SetChangeClass(c);
        SetAction(o, PLAYER_SALUTE1);

        PlayBuffer(SOUND_CHANGE_UP);
    }
    break;

    case 204:
    {
        // Evolution from 2nd to 3rd class
        CHARACTER* c = &CharactersClient[Index];

        auto byClass = gCharacterManager.ChangeServerClassTypeToClientClassType(
            static_cast<SERVER_CLASS_TYPE>((Data->m_byNumber >> 3)));
        if (3 != gCharacterManager.GetStepClass(byClass))
            break;

        c->Class = byClass;
        c->SkinIndex = gCharacterManager.GetSkinModelIndex(c->Class);

        if (Hero == c)
        {
            CharacterAttribute->Class = c->Class;
        }

        CreateEffect(MODEL_CHANGE_UP_EFF, c->Object.Position, c->Object.Angle, c->Object.Light, 0, &c->Object);
        CreateEffect(MODEL_CHANGE_UP_NASA, c->Object.Position, c->Object.Angle, c->Object.Light, 0, &c->Object);
        CreateEffect(MODEL_CHANGE_UP_CYLINDER, c->Object.Position, c->Object.Angle, c->Object.Light, 0, &c->Object);
        CreateEffect(MODEL_INFINITY_ARROW3, c->Object.Position, c->Object.Angle, c->Object.Light, 1, &c->Object);

        SetChangeClass(c);
        SetAction(&c->Object, PLAYER_CHANGE_UP);
        PlayBuffer(SOUND_CHANGE_UP);
    }
    break;

    default:
        break;
    }
    App::Control::Events::RecordQuestPrize(Key, Data->m_byReparation, Data->m_byNumber);
}

void ReceiveQuestMonKillInfo(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_QUEST_MONKILL_INFO)ReceiveBuffer;

    g_csQuest.SetKillMobInfo(pData->anKillCountInfo);
}

#ifdef ASG_ADD_TIME_LIMIT_QUEST

void ReceiveQuestLimitResult(const BYTE* ReceiveBuffer)
{
    LPPMSG_ANS_QUESTEXP_RESULT pData = (LPPMSG_ANS_QUESTEXP_RESULT)ReceiveBuffer;

    UI::Windows::HideAll();

    switch (pData->m_byResult)
    {
    case QUEST_RESULT_CNT_LIMIT:
        UI::Quest::ShowQuestCountLimit();
        break;
    }
}

void ReceiveQuestByItemUseEP(const BYTE* ReceiveBuffer)
{
    DWORD* pdwQuestIndex = (DWORD*)(ReceiveBuffer + sizeof(PMSG_NPCTALK_QUESTLIST));
    SendQuestSelection(*pdwQuestIndex, 0);
}
#endif // ASG_ADD_TIME_LIMIT_QUEST

void ReceiveQuestByEtcEPList(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_NPCTALK_QUESTLIST)ReceiveBuffer;
    g_QuestMng.SetQuestIndexByEtcList(reinterpret_cast<const DWORD*>(ReceiveBuffer + sizeof(PMSG_NPCTALK_QUESTLIST)),
                                      pData->m_wQuestCount);
}

void ReceiveQuestByNPCEPList(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_NPCTALK_QUESTLIST)ReceiveBuffer;
    auto questIndices = reinterpret_cast<const std::uint32_t*>(ReceiveBuffer + sizeof(PMSG_NPCTALK_QUESTLIST));
    UI::Npc::ShowQuestList({ questIndices, pData->m_wQuestCount });
}

void ReceiveQuestQSSelSentence(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_QUEST_STEP_INFO)ReceiveBuffer;
    const DWORD dwQuestIndex = (static_cast<DWORD>(pData->m_wQuestGroup) << 16) | pData->m_wQuestStepNumber;

    g_QuestMng.SetCurQuestProgress(dwQuestIndex);
}

void ReceiveQuestQSRequestReward(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_NPC_QUESTEXP_INFO)ReceiveBuffer;
    g_QuestMng.SetQuestRequestReward(ReceiveBuffer);
    g_QuestMng.SetCurQuestProgress(pData->m_dwQuestIndex);
    g_QuestMng.SetEPRequestRewardState(pData->m_dwQuestIndex, true);
}

void ReceiveQuestCompleteResult(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_QUESTEXP_COMPLETE)ReceiveBuffer;

    switch (pData->m_byResult)
    {
    case 0:
        break;
    case 1:
        if (UI::Windows::IsVisible(mu::ui::window::INTERFACE_QUEST_PROGRESS))
            UI::Windows::Hide(mu::ui::window::INTERFACE_QUEST_PROGRESS);
        if (UI::Windows::IsVisible(mu::ui::window::INTERFACE_QUEST_PROGRESS_ETC))
            UI::Windows::Hide(mu::ui::window::INTERFACE_QUEST_PROGRESS_ETC);

        g_QuestMng.SetEPRequestRewardState(pData->m_dwQuestIndex, false);
        g_QuestMng.RemoveCurQuestIndexList(pData->m_dwQuestIndex);
        break;

    case 2:
        UI::Quest::DisableCompleteButton();
        UI::Chat::PostSystem(I18N::Game::YouHaveReachedYourZenLimit, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;

    case 3:
        UI::Quest::DisableCompleteButton();
        UI::Chat::PostSystem(I18N::Game::InventoryIsFull, mu::ui::window::TYPE_ERROR_MESSAGE);
        UI::Chat::PostSystem(I18N::Game::TheSameItemThatYouWantToTrade, mu::ui::window::TYPE_ERROR_MESSAGE);
        break;
    }
}

void ReceiveQuestGiveUp(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_QUESTEXP_GIVEUP)ReceiveBuffer;
    g_QuestMng.RemoveCurQuestIndexList(pData->m_dwQuestGiveUpIndex);
}

void ReceiveProgressQuestList(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_QUESTEXP_PROGRESS_LIST)ReceiveBuffer;
    g_QuestMng.SetCurQuestIndexList(
        reinterpret_cast<const DWORD*>(ReceiveBuffer + sizeof(PMSG_ANS_QUESTEXP_PROGRESS_LIST)),
        int(pData->m_byQuestCount));
}

void ReceiveProgressQuestRequestReward(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_NPC_QUESTEXP_INFO)ReceiveBuffer;
    g_QuestMng.SetQuestRequestReward(ReceiveBuffer);
    g_QuestMng.SetEPRequestRewardState(pData->m_dwQuestIndex, true);
    UI::Quest::RefreshSelectedQuestReward();
}

void ReceiveProgressQuestListReady(const BYTE* ReceiveBuffer)
{
    g_QuestMng.SetQuestIndexByEtcList(nullptr, 0);
    SocketClient->ToGameServer()->SendActiveQuestListRequest();
    SocketClient->ToGameServer()->SendEventQuestStateListRequest();
}

void ReceiveGensJoining(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_REG_GENS_MEMBER)ReceiveBuffer;
    using UI::Npc::GensJoinResult;
    GensJoinResult result;
    switch (pData->m_byResult)
    {
    case 0: result = GensJoinResult::Joined; break;
    case 1: result = GensJoinResult::AlreadyMember; break;
    case 2: result = GensJoinResult::LeftTooRecently; break;
    case 3: result = GensJoinResult::LevelTooLow; break;
    case 4: result = GensJoinResult::GuildMasterInOtherGens; break;
    case 5: result = GensJoinResult::GuildMasterNotMember; break;
    case 6: result = GensJoinResult::InParty; break;
    case 7: result = GensJoinResult::AllianceMaster; break;
    default: return;
    }
    UI::Npc::GensJoinAnswered(result, pData->m_byInfluence);
}

void ReceiveGensSecession(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_SECEDE_GENS_MEMBER)ReceiveBuffer;
    using UI::Npc::GensLeaveResult;
    GensLeaveResult result;
    switch (pData->m_byResult)
    {
    case 0: result = GensLeaveResult::Left; break;
    case 1: result = GensLeaveResult::NotMember; break;
    case 2: result = GensLeaveResult::GuildMasterCannotLeave; break;
    case 3: result = GensLeaveResult::WrongNpc; break;
    default: return;
    }
    UI::Npc::GensLeaveAnswered(result);
}

void ReceivePlayerGensInfluence(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_MSG_SEND_GENS_INFO)ReceiveBuffer;
    Hero->m_byGensInfluence = pData->m_byInfluence;
    Hero->GensRanking = pData->m_nGensClass;
    UI::Hud::SetGensStanding(pData->m_nContributionPoint, pData->m_nRanking, pData->m_nNextContributionPoint);
}

void ReceiveOtherPlayerGensInfluenceViewport(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_SEND_GENS_MEMBER_VIEWPORT)ReceiveBuffer;
    int nOffset = sizeof(PMSG_SEND_GENS_MEMBER_VIEWPORT);
    int i;
    for (i = 0; i < Data->m_byCount; ++i)
    {
        auto Data2 = (LPPMSG_GENS_MEMBER_VIEWPORT_INFO)(ReceiveBuffer + nOffset);
        int nKey = ((int)(Data2->m_byNumberH & 0x7f) << 8) + Data2->m_byNumberL;
        int nIndex = FindCharacterIndex(nKey);
        CHARACTER* c = &CharactersClient[nIndex];

        c->m_byGensInfluence = Data2->m_byInfluence;
        c->GensRanking = Data2->m_nGensClass;
        c->GensContributionPoints = Data2->m_nContributionPoint;
        if (::IsStrifeMap(gMapManager.WorldActive))
        {
            vec3_t vTemp = {0.f, 0.f, 0.f};
            if (Hero->m_byGensInfluence == c->m_byGensInfluence)
                CreateEffect(BITMAP_OUR_INFLUENCE_GROUND, c->Object.Position, vTemp, vTemp, 0, &c->Object);
            else
                CreateEffect(BITMAP_ENEMY_INFLUENCE_GROUND, c->Object.Position, vTemp, vTemp, 0, &c->Object);
        }
        nOffset += sizeof(PMSG_GENS_MEMBER_VIEWPORT_INFO);
    }
}

void ReceiveNPCDlgUIStart(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_NPC_CLICK)ReceiveBuffer;
    if (!UI::Npc::IsDialogueOpen())
    {
        g_QuestMng.SetNPC(pData->m_wNPCIndex);
        UI::Npc::OpenDialogue(pData->m_dwContributePoint);
    }
}

#ifdef PBG_ADD_GENSRANKING
void ReceiveReward(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_GENS_REWARD_CODE)ReceiveBuffer;
    using UI::Npc::GensRewardResult;
    GensRewardResult result;
    switch (pData->m_byRewardResult)
    {
    case 0: result = GensRewardResult::Granted; break;
    case 1: result = GensRewardResult::OutsidePeriod; break;
    case 2: result = GensRewardResult::NotEligible; break;
    case 3: result = GensRewardResult::InventoryFull; break;
    case 4: result = GensRewardResult::AlreadyClaimed; break;
    case 5: result = GensRewardResult::WrongNpc; break;
    case 6: result = GensRewardResult::NotMember; break;
    default: return;
    }
    UI::Npc::GensRewardAnswered(result);
}
#endif // PBG_ADD_GENSRANKING

namespace
{
// The stat a fruit changes and the text which names it.
struct FruitStat
{
    WORD* Value;
    const wchar_t* const* Name;
};

FruitStat GetFruitStat(BYTE fruit)
{
    switch (fruit)
    {
    case 0:
        return {&CharacterAttribute->Energy, &I18N::Game::ENG};
    case 1:
        return {&CharacterAttribute->Vitality, &I18N::Game::STA};
    case 2:
        return {&CharacterAttribute->Dexterity, &I18N::Game::AGI};
    case 3:
        return {&CharacterAttribute->Strength, &I18N::Game::STR};
    case 4:
        return {&CharacterAttribute->Charisma, &I18N::Game::Command};
    default:
        return {nullptr, nullptr};
    }
}

void ShowFruitStatMessage(const wchar_t* format, const FruitStat& stat, WORD point)
{
    wchar_t text[MAX_GLOBAL_TEXT_STRING];
    mu_swprintf(text, format, *stat.Name, point);
    mu::ui::window::CreateOkMessageBox(text);
}
} // namespace

void ReceiveUseStateItem(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_USE_STAT_FRUIT)ReceiveBuffer;

    BYTE result = Data->result;
    WORD point = Data->btStatValue;
    const FruitStat stat = GetFruitStat(Data->btFruitType);

    switch (result)
    {
    case 0x00:
        if (stat.Value != nullptr)
        {
            *stat.Value += point;
            CharacterAttribute->AddPoint += point;
            ShowFruitStatMessage(I18N::Game::FruitStatIncreased, stat, point);
        }
        break;

    case 0x01:
        mu::ui::window::CreateOkMessageBox(I18N::Game::StatCreationFailedFromFruitCombination);
        break;

    case 0x02:
        mu::ui::window::CreateOkMessageBox(I18N::Game::FruitStatCannotIncrease);
        break;
    case 0x03:
        if (stat.Value != nullptr)
        {
            *stat.Value -= point;
            CharacterAttribute->LevelUpPoint += point;
            CharacterAttribute->wMinusPoint += point;
            ShowFruitStatMessage(I18N::Game::FruitStatDecreased, stat, point);
        }
        break;

    case 0x04:
        mu::ui::window::CreateOkMessageBox(I18N::Game::FruitDecreaseIsFailed);
        break;

    case 0x05:
        mu::ui::window::CreateOkMessageBox(I18N::Game::FruitStatCannotDecrease);
        break;
    case 0x06:
        if (stat.Value != nullptr)
        {
            *stat.Value -= point;
            CharacterAttribute->LevelUpPoint += point;
            ShowFruitStatMessage(I18N::Game::FruitStatDecreased, stat, point);
        }
        break;
    case 0x07:
        mu::ui::window::CreateOkMessageBox(I18N::Game::FruitDecreaseIsFailed);
        break;
    case 0x08:
        mu::ui::window::CreateOkMessageBox(I18N::Game::FruitStatCannotDecrease);
        break;
    case 0x10:
    {
        mu::ui::window::CreateOkMessageBox(I18N::Game::ToDecreaseTheFruitWeaponsArmorsAndOthersMustBeRemoved);
    }
    break;

    case 0x21:
        mu::ui::window::CreateOkMessageBox(I18N::Game::ImpossibleSinceTheUsableFruitPointsAreAtMaximum);
        break;

    case 0x25:
        mu::ui::window::CreateOkMessageBox(I18N::Game::ImpossibleSinceTheUsableFruitPointsAreAtMaximum);
        break;

    case 0x26:
        mu::ui::window::CreateOkMessageBox(I18N::Game::CannotBeDecreasedUnderTheDefaultStatValue);
        break;
    }

    EnableUse = 0;
}

void ReceivePetCommand(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_PET_COMMAND)ReceiveBuffer;
    WORD Key = ((WORD)(Data->m_byKeyH) << 8) + Data->m_byKeyL;

    giPetManager::SetPetCommand(Hero, Key, Data->m_byCommand);
}

void ReceivePetAttack(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_PET_ATTACK)ReceiveBuffer;
    WORD Key = ((WORD)(Data->m_byKeyH) << 8) + Data->m_byKeyL;
    int index = FindCharacterIndex(Key);
    CHARACTER* sc = &CharactersClient[index];

    Key = ((WORD)(Data->m_byTKeyH) << 8) + Data->m_byTKeyL;

    giPetManager::SetAttack(sc, Key, Data->m_bySkillType);
}

void ReceivePetInfo(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_PET_INFO)ReceiveBuffer;

    PET_INFO Petinfo;
    ZeroMemory(&Petinfo, sizeof(PET_INFO));

    Petinfo.m_dwPetType = Data->m_byPetType;
    Petinfo.m_wLevel = Data->m_byLevel;
    Petinfo.m_wLife = Data->m_byLife;
    Petinfo.m_dwExp1 = Data->m_iExp;

    giPetManager::SetPetInfo(Data->m_byInvType, Data->m_byPos, &Petinfo);
}

void ReceiveWTTimeLeft(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_MATCH_TIMEVIEW)ReceiveBuffer;
    g_wtMatchTimeLeft.m_Time = Data->m_Time;
    g_wtMatchTimeLeft.m_Type = Data->m_Type;
}

void ReceiveWTMatchResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_MATCH_RESULT)ReceiveBuffer;
    if (Data->m_Type >= 0 && Data->m_Type < 3)
    {
        g_wtMatchResult.m_Type = Data->m_Type;
        g_wtMatchResult.m_Score1 = Data->m_Score1;
        g_wtMatchResult.m_Score2 = Data->m_Score2;
        CMultiLanguage::ConvertFromUtf8(g_wtMatchResult.m_MatchTeamName1, Data->m_MatchTeamName1, MAX_USERNAME_SIZE);
        CMultiLanguage::ConvertFromUtf8(g_wtMatchResult.m_MatchTeamName2, Data->m_MatchTeamName2, MAX_USERNAME_SIZE);
    }
}

void ReceiveWTBattleSoccerGoalIn(const BYTE* ReceiveBuffer)
{
    /*	LPPMSG_SOCCER_GOALIN Data = (LPPMSG_SOCCER_GOALIN)ReceiveBuffer;

      vec3_t Position, Angle, Light;
      Position[0]  = (float)(Data->m_x+0.5f)*TERRAIN_SCALE;
      Position[1]  = (float)(Data->m_y+0.5f)*TERRAIN_SCALE;
      Position[2] = RequestTerrainHeight(Position[0],Position[1]);
      ZeroMemory( Angle, sizeof ( Angle));
      Light[0] = Light[1] = Light[2] = 1.0f;
        CreateEffect(BITMAP_FIRECRACKERRISE,Position,Angle,Light);*/
}

void ReceiveChangeMapServerInfo(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_MAP_CHANGESERVER_INFO)ReceiveBuffer;

    if (0 == Data->m_vSvrInfo.m_wMapSvrPort)
    {
        LoadingWorld = 0;
        return;
    }

    g_PortalMgr.Reset();

    g_csMapServer.ConnectChangeMapServer(Data->m_vSvrInfo);
}

void ReceiveChangeMapServerResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT)ReceiveBuffer;

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0xB1 [ReceiveChangeMapServerResult]");
}

void ReceiveBCStatus(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_CASTLESIEGESTATE)ReceiveBuffer;

    switch (Data->btResult)
    {
    case 0x00:
        UI::Chat::PostSystem(I18N::Game::CastleInformationFailed, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x01:
    case 0x02:
    {
        wchar_t ownerGuild[MAX_GUILDNAME + 1]{};
        wchar_t ownerGuildMaster[MAX_USERNAME_SIZE + 1]{};
        CMultiLanguage::ConvertFromUtf8(ownerGuild, Data->cOwnerGuild, MAX_GUILDNAME);
        CMultiLanguage::ConvertFromUtf8(ownerGuildMaster, Data->cOwnerGuildMaster, MAX_USERNAME_SIZE);
        UI::Siege::GuardStatus status{
            static_cast<CASTLESIEGE_STATE>(Data->cCastleSiegeState),
            ownerGuild,
            ownerGuildMaster,
            {MAKEWORD(Data->btStartYearL, Data->btStartYearH), Data->btStartMonth, Data->btStartDay, Data->btStartHour,
             Data->btStartMinute},
            {MAKEWORD(Data->btEndYearL, Data->btEndYearH), Data->btEndMonth, Data->btEndDay, Data->btEndHour,
             Data->btEndMinute},
            {MAKEWORD(Data->btSiegeStartYearL, Data->btSiegeStartYearH), Data->btSiegeStartMonth, Data->btSiegeStartDay,
             Data->btSiegeStartHour, Data->btSiegeStartMinute},
            static_cast<std::uint32_t>(MAKELONG(MAKEWORD(Data->btStateLeftSec4, Data->btStateLeftSec3),
                                                MAKEWORD(Data->btStateLeftSec2, Data->btStateLeftSec1)))};
        UI::Siege::ShowGuardStatus(status);
    }
    break;
    case 0x03:
        UI::Chat::PostSystem(I18N::Game::UnusualCastleInformation, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x04:
        UI::Chat::PostSystem(I18N::Game::CastleGuildIsDisappeared, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    }
}

void ReceiveBCReg(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_REGCASTLESIEGE)ReceiveBuffer;

    switch (Data->btResult)
    {
    case 0x00:
        UI::Chat::PostSystem(I18N::Game::FailedToRegisterForCastleSiege, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x01:
        g_SiegeRegistration.SetRegistered(true);
        UI::Chat::PostSystem(I18N::Game::CastleSiegeRegistrationIsSuccessful, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x02:
        UI::Chat::PostSystem(I18N::Game::AlreadyRegisteredInCastleSiege, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x03:
        UI::Chat::PostSystem(I18N::Game::YouBelongToTheGuildOfTheDefendingTeam, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x04:
        UI::Chat::PostSystem(I18N::Game::IncorrectGuild, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x05:
        UI::Chat::PostSystem(I18N::Game::GuildMasterSLevelIsInsufficient, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x06:
        UI::Chat::PostSystem(I18N::Game::NoAffiliatedGuild, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x07:
        UI::Chat::PostSystem(I18N::Game::ItSNotARegistrationPeriodForCastleSiege, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x08:
        UI::Chat::PostSystem(I18N::Game::NumberOfGuildMembersIsLacking, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    default:
        assert(!"ReceiveBCReg(0xB2, 0x01)");
        break;
    }
}

void ReceiveBCGiveUp(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_GIVEUPCASTLESIEGE)ReceiveBuffer;

    switch (Data->btResult)
    {
    case 0x00:
        UI::Chat::PostSystem(I18N::Game::SurrenderingCastleSiegeHasFailed, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x01:
        SocketClient->ToGameServer()->SendCastleSiegeRegistrationStateRequest();
        SocketClient->ToGameServer()->SendCastleSiegeRegisteredGuildsListRequest();
        g_SiegeRegistration.SetRegistered(false);
        UI::Chat::PostSystem(I18N::Game::SurrenderingCastleSiegeIsSuccessful, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x02:
        UI::Chat::PostSystem(I18N::Game::ThisGuildIsNotRegisteredInCastleSiege, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x03:
        UI::Chat::PostSystem(I18N::Game::ItSNotASurrenderingPeriodForCastleSiege, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    default:
        assert(!"ReceiveBCGiveUp(0xB2,0x02)");
        break;
    }
}

void ReceiveBCRegInfo(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_GUILDREGINFO)ReceiveBuffer;

    switch (Data->btResult)
    {
    case 0x00:
        g_SiegeRegistration.SetRegistered(false);
        break;
    case 0x01:
    {
        g_SiegeRegistration.SetRegistered(!Data->btIsGiveUp);
        DWORD dwMarkCount;
        auto* pMarkCount = (BYTE*)&dwMarkCount;
        *pMarkCount++ = Data->btGuildMark4;
        *pMarkCount++ = Data->btGuildMark3;
        *pMarkCount++ = Data->btGuildMark2;
        *pMarkCount++ = Data->btGuildMark1;
        g_SiegeRegistration.SetMarkCount(dwMarkCount);
    }
    break;
    case 0x02:
        g_SiegeRegistration.SetRegistered(false);
        break;
    }
}

void ReceiveBCRegMark(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_REGGUILDMARK)ReceiveBuffer;

    switch (Data->btResult)
    {
    case 0x00:
        UI::Chat::PostSystem(I18N::Game::RegistrationOfSignHasFailed, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x01:
    {
        DWORD dwMarkCount;
        auto* pMarkCount = (BYTE*)&dwMarkCount;
        *pMarkCount++ = Data->btGuildMark4;
        *pMarkCount++ = Data->btGuildMark3;
        *pMarkCount++ = Data->btGuildMark2;
        *pMarkCount++ = Data->btGuildMark1;
        g_SiegeRegistration.SetMarkCount(dwMarkCount);
    }
    break;
    case 0x02:
        UI::Chat::PostSystem(I18N::Game::ThisGuildHasNotParticipatedInCastleSiege, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 0x03:
        UI::Chat::PostSystem(I18N::Game::IncorrectItemWasRegistered, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    }
}

void ReceiveBCNPCBuy(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_NPCBUY)ReceiveBuffer;
    switch (Data->btResult)
    {
    case 0:
        UI::Chat::PostSystem(I18N::Game::FailedToPurchase, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 1:
        g_SenatusInfo.BuyNewNPC(Data->iNpcNumber, Data->iNpcIndex);
        break;
    case 2:
        UI::Chat::PostSystem(I18N::Game::NoAuthorization, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 3:
        UI::Chat::PostSystem(I18N::Game::PurchasingCostIsInsufficient, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 4:
        UI::Chat::PostSystem(I18N::Game::AlreadyExists, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    }
}

void ReceiveBCNPCRepair(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_NPCREPAIR)ReceiveBuffer;
    switch (Data->btResult)
    {
    case 0:
    {
        UI::Chat::PostSystem(I18N::Game::FailedToPurchase, mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }

    break;
    case 1:
    {
        LPPMSG_NPCDBLIST pNPCInfo = nullptr;
        pNPCInfo = g_SenatusInfo.GetNPCInfo(Data->iNpcNumber, Data->iNpcIndex);
        pNPCInfo->iNpcHp = Data->iNpcHP;
        pNPCInfo->iNpcMaxHp = Data->iNpcMaxHP;
    }
    break;
    case 2:
        UI::Chat::PostSystem(I18N::Game::NoAuthorization, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 3:
        UI::Chat::PostSystem(I18N::Game::PurchasingCostIsInsufficient, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    }
}

void ReceiveBCNPCUpgrade(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_NPCUPGRADE)ReceiveBuffer;
    switch (Data->btResult)
    {
    case 0:
        UI::Chat::PostSystem(I18N::Game::FailedToPurchase, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 1:
    {
        LPPMSG_NPCDBLIST pNPCInfo = nullptr;
        pNPCInfo = g_SenatusInfo.GetNPCInfo(Data->iNpcNumber, Data->iNpcIndex);
        if (Data->iNpcUpType == 1)
            pNPCInfo->iNpcDfLevel = Data->iNpcUpValue;
        else if (Data->iNpcUpType == 2)
            pNPCInfo->iNpcRgLevel = Data->iNpcUpValue;
        else if (Data->iNpcUpType == 3)
            pNPCInfo->iNpcHp = pNPCInfo->iNpcMaxHp = Data->iNpcUpValue;
    }
    break;
    case 2:
        UI::Chat::PostSystem(I18N::Game::NoAuthorization, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 3:
        UI::Chat::PostSystem(I18N::Game::PurchasingCostIsInsufficient, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 4:
        UI::Chat::PostSystem(I18N::Game::JewelIsLacking, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 5:
        UI::Chat::PostSystem(I18N::Game::IncorrectType, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 6:
        UI::Chat::PostSystem(I18N::Game::IncorrectRequestedValue, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 7:
        UI::Chat::PostSystem(I18N::Game::NPCDoesNotExist, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    }
}

void ReceiveBCGetTaxInfo(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_TAXMONEYINFO)ReceiveBuffer;
    switch (Data->btResult)
    {
    case 0:
        UI::Chat::PostSystem(I18N::Game::AcquiringTaxRateInformationHasFailed, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 1:
        g_SenatusInfo.SetTaxInfo(Data);
        break;
    case 2:
        UI::Chat::PostSystem(I18N::Game::NoAuthorization, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    }
}

void ReceiveBCChangeTaxRate(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_TAXRATECHANGE)ReceiveBuffer;
    switch (Data->btResult)
    {
    case 0:
        UI::Chat::PostSystem(I18N::Game::ChangingTaxRateInformationHasFailed, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 1:
        if (Data->btTaxType == 3)
        {
            UI::Siege::SetHuntZoneEntranceFee((Data->btTaxRate1 << 24) | (Data->btTaxRate2 << 16) |
                                         (Data->btTaxRate3 << 8) | (Data->btTaxRate4));
        }
        else
        {
            g_SenatusInfo.ChangeTaxInfo(Data);
        }
        break;
    case 2:
        UI::Chat::PostSystem(I18N::Game::NoAuthorization, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    }
}

void ReceiveBCWithdraw(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_MONEYDRAWOUT)ReceiveBuffer;
    switch (Data->btResult)
    {
    case 0:
        UI::Chat::PostSystem(I18N::Game::WithdrawalFailed, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 1:
        g_SenatusInfo.ChangeCastleMoney(Data);
        break;
    case 2:
        UI::Chat::PostSystem(I18N::Game::NoAuthorization, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    }
}

void ReceiveTaxInfo(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_MAPSVRTAXINFO)ReceiveBuffer;

    if (Data->btTaxType == 1)
    {
        g_nChaosTaxRate = Data->btTaxRate;
    }
    else if (Data->btTaxType == 2)
    {
        UI::Shop::SetNpcTaxRate(Data->btTaxRate);
        g_nTaxRate = Data->btTaxRate;
    }
    else
    {
        assert(!"Packet Recv(0xB2(0x1A))");
    }
}

void ReceiveHuntZoneEnter(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_CSHUNTZONEENTER)ReceiveBuffer;

    switch (pData->m_byResult)
    {
    case 0:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines = { { I18N::Game::RequestHasFailed, false } };
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;

    case 1:
        UI::Siege::SetHuntZonePublic(pData->m_byHuntZoneEnter);
        break;

    case 2:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines = { { I18N::Game::NoAuthorization, false } };
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    }
}

void ReceiveBCNPCList(const BYTE* ReceiveBuffer, int Size)
{
    auto Data = (LPPMSG_ANS_NPCDBLIST)ReceiveBuffer;
    int Offset = sizeof(PMSG_ANS_NPCDBLIST);

    switch (Data->btResult)
    {
    case 0:
        UI::Chat::PostSystem(I18N::Game::RequestHasFailed, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 1:
    {
        // The count is the server's; never read past the packet.
        for (int i = 0; i < Data->iCount && Offset + static_cast<int>(sizeof(PMSG_NPCDBLIST)) <= Size; ++i)
        {
            auto pNpcInfo = (LPPMSG_NPCDBLIST)(ReceiveBuffer + Offset);
            g_SenatusInfo.SetNPCInfo(pNpcInfo);
            Offset += sizeof(PMSG_NPCDBLIST);
        }
    }
    break;
    case 2:
        UI::Chat::PostSystem(I18N::Game::NoAuthorization, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    }
}

void ReceiveBCDeclareGuildList(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_CSREGGUILDLIST)ReceiveBuffer;
    int Offset = sizeof(PMSG_ANS_CSREGGUILDLIST);

    switch (Data->btResult)
    {
    case 0:
        UI::Chat::PostSystem(I18N::Game::RequestHasFailed, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 1:
    {
        std::vector<UI::Siege::DeclarationGuild> guilds;
        for (int i = 0; i < Data->iCount; ++i)
        {
            auto pData2 = (LPPMSG_CSREGGUILDLIST)(ReceiveBuffer + Offset);

            // WTF - why not just use an int?
            DWORD dwMarkCount;
            auto* pMarkCount = (BYTE*)&dwMarkCount;
            *pMarkCount++ = pData2->btRegMarks4;
            *pMarkCount++ = pData2->btRegMarks3;
            *pMarkCount++ = pData2->btRegMarks2;
            *pMarkCount++ = pData2->btRegMarks1;

            wchar_t guildName[MAX_GUILDNAME + 1]{};
            CMultiLanguage::ConvertFromUtf8(guildName, pData2->szGuildName, MAX_GUILDNAME);
            guilds.push_back({guildName, static_cast<int>(dwMarkCount),
                              pData2->btIsGiveUp != 0, pData2->btSeqNum});

            Offset += sizeof(PMSG_CSREGGUILDLIST);
        }
        UI::Siege::ReplaceDeclarations(guilds);
    }
    break;
    }
}

void ReceiveBCGuildList(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_CSATTKGUILDLIST)ReceiveBuffer;
    int Offset = sizeof(PMSG_ANS_CSATTKGUILDLIST);

    switch (Data->btResult)
    {
    case 0:
        UI::Chat::PostSystem(I18N::Game::RequestHasFailed, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 1:
    {
        std::vector<UI::Siege::AttackingGuild> guilds;
        for (int i = 0; i < Data->iCount; ++i)
        {
            auto pData2 = (LPPMSG_CSATTKGUILDLIST)(ReceiveBuffer + Offset);
            wchar_t guildName[MAX_GUILDNAME + 1]{};
            CMultiLanguage::ConvertFromUtf8(guildName, pData2->szGuildName, MAX_GUILDNAME);

            guilds.push_back({guildName, pData2->btCsJoinSide,
                              pData2->btGuildInvolved, pData2->iGuildScore});

            Offset += sizeof(PMSG_CSATTKGUILDLIST);
        }
        UI::Siege::ReplaceAttackingGuilds(guilds);
    }
    break;
    case 2:
        UI::Chat::PostSystem(I18N::Game::HasNotBeenConfirmedYet, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    case 3:
        UI::Chat::PostSystem(I18N::Game::HasNotBeenConfirmedYet, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        break;
    }
}

void ReceiveGateState(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_GATE_STATE)ReceiveBuffer;
    int Key = ((int)(Data->m_byKeyH) << 8) + Data->m_byKeyL;

    switch (Data->m_byResult)
    {
    case 0:
        break;

    case 1:
        npcGateSwitch::DoInterfaceOpen(Key);
        UI::Windows::Show(mu::ui::window::INTERFACE_GATESWITCH);
        break;

    case 2:
        break;

    case 3:
        break;

    case 4:
        break;
    }
}

void ReceiveGateOperator(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_GATE_OPERATOR)ReceiveBuffer;
    int Key = ((int)(Data->m_byKeyH) << 8) + Data->m_byKeyL;

    npcGateSwitch::ProcessState(Key, Data->m_byOperator, Data->m_byResult);
}

void ReceiveGateCurrentState(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_GATE_CURRENT_STATE)ReceiveBuffer;
    int Key = ((int)(Data->m_byKeyH) << 8) + Data->m_byKeyL;
    int Index = FindCharacterIndex(Key);

    CHARACTER* c = &CharactersClient[Index];
    OBJECT* o = &c->Object;

    if (Data->m_byOperator)
    {
        if (Attacking != -1 && SelectedCharacter == Index)
        {
            Attacking = -1;
        }
        npcGateSwitch::GateOpen(c, o);
    }
    else
    {
        npcGateSwitch::GateClose(c, o);
    }
}

enum class CrownSwitchState : std::uint8_t
{
    Released = 0,
    Activated = 1,
    ActivatedByOther = 2,
};

enum class CrownRegistrationState : std::uint8_t
{
    Started = 0,
    Succeeded = 1,
    Failed = 2,
    OtherPlayer = 3,
    OtherCamp = 4,
};

enum class CrownDefenseState : std::uint8_t
{
    Removed = 0,
    Activated = 1,
    RegistrationSucceeded = 2,
};

void ReceiveCrownSwitchState(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_SWITCH_PROC)ReceiveBuffer;

    int iKey = ((int)(pData->m_byIndexH) << 8) + pData->m_byIndexL;
    int iIndex = FindCharacterIndex(iKey);

    CHARACTER* CrownSwitch = &CharactersClient[iIndex];

    if (CrownSwitch == nullptr)
        return;

    switch (static_cast<CrownSwitchState>(pData->m_byState))
    {
    case CrownSwitchState::Released:
    {
        int iSwitchIndex = ((int)(pData->m_byIndexH) << 8) + pData->m_byIndexL;
        if (iSwitchIndex == FIRST_CROWN_SWITCH_NUMBER)
            Switch_Info[0].Reset();
        else
            Switch_Info[1].Reset();

        UI::Siege::ShowCrownNotice(UI::Siege::CrownNotice::SwitchReleased);
        break;
    }
    case CrownSwitchState::Activated:
        UI::Siege::ShowCrownNotice(UI::Siege::CrownNotice::SwitchActivated);
        break;
    case CrownSwitchState::ActivatedByOther:
    {
        int otherKey = ((int)(pData->m_byKeyH) << 8) + pData->m_byKeyL;
        int otherIndex = FindCharacterIndex(otherKey);
        CHARACTER* other = &CharactersClient[otherIndex];
        UI::Siege::ShowCrownNotice(UI::Siege::CrownNotice::SwitchActivatedByOther, other->ID, CrownSwitch->ID);
        break;
    }
    }
}

void ReceiveCrownRegist(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_CROWN_STATE)ReceiveBuffer;

    UI::Siege::ClearCrownNotices();

    switch (static_cast<CrownRegistrationState>(pData->m_byCrownState))
    {
    case CrownRegistrationState::Started:
        UI::Siege::ShowCrownNotice(UI::Siege::CrownNotice::RegistrationStarted,
                                    {}, {}, pData->m_dwCrownAccessTime);
        break;
    case CrownRegistrationState::Succeeded:
        UI::Siege::ShowCrownNotice(UI::Siege::CrownNotice::RegistrationSucceeded);
        break;
    case CrownRegistrationState::Failed:
        UI::Siege::ShowCrownNotice(UI::Siege::CrownNotice::RegistrationFailed,
                                    {}, {}, pData->m_dwCrownAccessTime);
        break;
    case CrownRegistrationState::OtherPlayer:
        UI::Siege::ShowCrownNotice(UI::Siege::CrownNotice::RegistrationByOther);
        break;
    case CrownRegistrationState::OtherCamp:
        UI::Siege::ShowCrownNotice(UI::Siege::CrownNotice::RegistrationByOtherCamp);
        break;
    }
}

void ReceiveCrownState(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_CROWN_STATE)ReceiveBuffer;

    switch (static_cast<CrownDefenseState>(pData->m_byCrownState))
    {
    case CrownDefenseState::Removed:
    {
        UI::Siege::ShowCrownNotice(UI::Siege::CrownNotice::DefenseRemoved);
        int Index = FindCharacterIndexByMonsterIndex(216);
        OBJECT* o = &CharactersClient[Index].Object;
        g_CharacterRegisterBuff(o, eBuff_CastleCrown);
        break;
    }
    case CrownDefenseState::Activated:
    {
        UI::Siege::ShowCrownNotice(UI::Siege::CrownNotice::DefenseActivated);
        int Index = FindCharacterIndexByMonsterIndex(216);
        OBJECT* o = &CharactersClient[Index].Object;
        g_CharacterClearBuff(o);
        break;
    }
    case CrownDefenseState::RegistrationSucceeded:
        UI::Siege::ShowCrownNotice(UI::Siege::CrownNotice::RegistrationSucceeded);
        break;
    }
}

void ReceiveBattleCastleRegiment(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_CROWN_STATE)ReceiveBuffer;

    switch (pData->m_byCrownState)
    {
    case 0:
        battleCastle::SettingBattleFormation(Hero, static_cast<eBuffState>(0));
        return;
    case 1:
        battleCastle::SettingBattleFormation(Hero, eBuff_CastleRegimentDefense);
        break;
    case 2:
        battleCastle::SettingBattleFormation(Hero, eBuff_CastleRegimentAttack1);
        break;
    case 3:
        battleCastle::SettingBattleFormation(Hero, eBuff_CastleRegimentAttack2);
        break;
    case 4:
        battleCastle::SettingBattleFormation(Hero, eBuff_CastleRegimentAttack3);
        break;
    }
}

void ReceiveBattleCasleSwitchInfo(const BYTE* ReceiveBuffer)
{
    auto pData = (LPRECEIVE_CROWN_SWITCH_INFO)ReceiveBuffer;
    Check_Switch(pData);
}

bool Check_Switch(PRECEIVE_CROWN_SWITCH_INFO* Data)
{
    if (Switch_Info == nullptr)
    {
        Switch_Info = new CROWN_SWITCH_INFO[2];

        WORD Key = ((WORD)(Data->m_byIndex1) << 8) + Data->m_byIndex2;

        if (Key == FIRST_CROWN_SWITCH_NUMBER)
        {
            Switch_Info[0].m_bySwitchState = Data->m_bySwitchState;
            Switch_Info[0].m_JoinSide = Data->m_JoinSide;
        }
        else
        {
            Switch_Info[1].m_bySwitchState = Data->m_bySwitchState;
            Switch_Info[1].m_JoinSide = Data->m_JoinSide;
        }
    }
    else
    {
        WORD Key = ((WORD)(Data->m_byIndex1) << 8) + Data->m_byIndex2;

        if (Key == FIRST_CROWN_SWITCH_NUMBER)
        {
            Switch_Info[0].m_bySwitchState = Data->m_bySwitchState;
            Switch_Info[0].m_JoinSide = Data->m_JoinSide;
            CMultiLanguage::ConvertFromUtf8(Switch_Info[0].m_szGuildName, Data->m_szGuildName, MAX_GUILDNAME);
            CMultiLanguage::ConvertFromUtf8(Switch_Info[0].m_szUserName, Data->m_szUserName, MAX_USERNAME_SIZE);
        }
        else
        {
            Switch_Info[1].m_bySwitchState = Data->m_bySwitchState;
            Switch_Info[1].m_JoinSide = Data->m_JoinSide;
            CMultiLanguage::ConvertFromUtf8(Switch_Info[1].m_szGuildName, Data->m_szGuildName, MAX_GUILDNAME);
            CMultiLanguage::ConvertFromUtf8(Switch_Info[1].m_szUserName, Data->m_szUserName, MAX_USERNAME_SIZE);
        }
    }
    return true;
}

bool Delete_Switch()
{
    if (Switch_Info != nullptr)
    {
        delete[] Switch_Info;
        Switch_Info = nullptr;
    }
    return true;
}

void ReceiveBattleCastleStart(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_CROWN_STATE)ReceiveBuffer;

    auto bStartBattleCastle = (bool)(pData->m_byCrownState);

    battleCastle::SetBattleCastleStart(bStartBattleCastle);

    UI::Siege::SetBattleSkillsActive(bStartBattleCastle);
}

void ReceiveBattleCastleProcess(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_BC_PROCESS)ReceiveBuffer;

    wchar_t guildName[MAX_GUILDNAME + 1];
    CMultiLanguage::ConvertFromUtf8(guildName, pData->m_szGuildName, MAX_GUILDNAME);

    switch (pData->m_byBasttleCastleState)
    {
    case 0:
    {
        wchar_t Text[100];
        mu_swprintf(Text, I18N::Game::SAllianceIsTryingToRegisterTheOfficialSealNow, guildName);
        UI::Notices::Create(Text, 1);
    }
    break;

    case 1:
    {
        ChangeBattleFormation(guildName, true);
        wchar_t Text2[100];
        mu_swprintf(Text2, I18N::Game::SGuildHasRegisteredTheOfficialSealSuccessfully, guildName);
        UI::Notices::Create(Text2, 1);
    }
    break;
    }
}

void ReceiveKillCount(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPWHEADER_DEFAULT_WORD)ReceiveBuffer;
    if (pData->Value == 0)
    {
        if (Hero->BackupCurrentSkill != 255)
        {
            Hero->CurrentSkill = Hero->BackupCurrentSkill;
        }
        Hero->BackupCurrentSkill = 255;
        Hero->GuildMasterKillCount = 0;
    }
    else
    {
        Hero->GuildMasterKillCount = pData->Value;
    }
}

void ReceiveBuildTime(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_MONSTER_BUILD_TIME)ReceiveBuffer;
    int Key = ((int)(pData->m_byKeyH) << 8) + pData->m_byKeyL;
    int Index = FindCharacterIndex(Key);

    CHARACTER* c = &CharactersClient[Index];
    OBJECT* o = &c->Object;

    o->m_byBuildTime = pData->m_byBuildTime;
}

void ReceiveCastleGuildMark(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_CASTLE_FLAG)ReceiveBuffer;

    BYTE GuildMark[64];
    for (int i = 0; i < 64; i++)
    {
        if (i % 2 == 0)
            GuildMark[i] = (pData->m_byGuildMark[i / 2] >> 4) & 0x0f;
        else
            GuildMark[i] = pData->m_byGuildMark[i / 2] & 0x0f;
    }
    CreateCastleMark(BITMAP_INTERFACE_MAP, GuildMark);
}

void ReceiveCastleHuntZoneInfo(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_CASTLE_HUNTZONE_INFO)ReceiveBuffer;

    if (pData->m_byResult == 0)
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines.push_back({ I18N::Game::RequestHasFailed, false });
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    else
    {
        UI::Siege::OpenHuntZone(pData->m_byResult, pData->m_byEnable != 0, pData->m_iCurrPrice,
                                pData->m_iUnitPrice, pData->m_iMaxPrice);
    }
}

void ReceiveCastleHuntZoneResult(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEVIE_CASTLE_HUNTZONE_RESULT)ReceiveBuffer;

    if (pData->m_byResult == 0)
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines.push_back({ I18N::Game::RequestHasFailed, false });
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
}

void ReceiveCatapultState(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_CATAPULT_STATE)ReceiveBuffer;

    if (pData->m_byResult == 1)
    {
        int Key = ((int)(pData->m_byKeyH) << 8) + pData->m_byKeyL;

        UI::Siege::OpenCatapult(Key, pData->m_byWeaponType);
    }
    else if (pData->m_byResult == 0)
    {
        UI::Chat::PostSystem(L"ReceiveCatapultState", mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }
}

void ReceiveCatapultFire(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_WEAPON_FIRE)ReceiveBuffer;

    if (pData->m_byResult)
    {
        int Key = ((int)(pData->m_byKeyH) << 8) + pData->m_byKeyL;

        UI::Siege::CatapultFired(Key, pData->m_byResult, pData->m_byWeaponType, pData->m_byTargetX,
                                 pData->m_byTargetY);
    }
    else if (pData->m_byResult == 0)
    {
        UI::Chat::PostSystem(L"ReceiveCatapultFire", mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }
}

void ReceiveCatapultFireToMe(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_BOMBING_ALERT)ReceiveBuffer;

    UI::Siege::CatapultFiredAtPlayer(pData->m_byWeaponType, pData->m_byTargetX, pData->m_byTargetY);
}

void ReceivePreviewPort(std::span<const BYTE> ReceiveBuffer)
{
    auto pData = safe_cast<PWHEADER_DEFAULT_WORD>(ReceiveBuffer);
    if (pData == nullptr)
    {
        assert(false);
        return;
    }

    int Offset = sizeof(PWHEADER_DEFAULT_WORD);

    for (int i = 0; i < pData->Value; i++)
    {
        auto pData2 = safe_cast<PRECEIVE_PREVIEW_PORT_EXTENDED>(ReceiveBuffer.subspan(Offset));
        if (pData2 == nullptr)
        {
            assert(false);
            return;
        }

        WORD Key = ((WORD)(pData2->m_byKeyH) << 8) + pData2->m_byKeyL;
        Key &= 0x7FFF;

        switch (pData2->m_byObjType)
        {
        case 1:
        {
            CHARACTER* c = CreateCharacter(Key, MODEL_PLAYER, pData2->m_byPosX, pData2->m_byPosY, 0);
            OBJECT* o = &c->Object;

            c->Class = gCharacterManager.ChangeServerClassTypeToClientClassType((SERVER_CLASS_TYPE)pData2->m_byTypeH);
            c->SkinIndex = gCharacterManager.GetSkinModelIndex(c->Class);
            c->Skin = 0;
            c->PK = 0;
            o->Kind = KIND_TMP;

            for (int j = 0; j < pData2->s_BuffCount; ++j)
            {
                RegisterBuff(static_cast<eBuffState>(pData2->s_BuffEffectState[j]), o);
            }

            c->PositionX = pData2->m_byPosX;
            c->PositionY = pData2->m_byPosY;
            c->TargetX = pData2->m_byPosX;
            c->TargetY = pData2->m_byPosY;
            c->Object.Angle[2] = Random::Rand() % 360;

            c->m_iDeleteTime = 150;

            ChangeCharacterExt(FindCharacterIndex(Key), pData2->m_byEquipment);

            wcscpy(c->ID, L"   ");
            c->ID[MAX_USERNAME_SIZE] = 0;
        }
        break;

        case 2:
        case 3: //   NPC
        {
            auto Type = (EMonsterType)(((WORD)(pData2->m_byTypeH) << 8) + pData2->m_byTypeL);
            CHARACTER* c = CreateMonster(Type, pData2->m_byPosX, pData2->m_byPosY, Key);
            if (c == nullptr)
                break;
            OBJECT* o = &c->Object;

            for (int j = 0; j < pData2->s_BuffCount; ++j)
            {
                RegisterBuff(static_cast<eBuffState>(pData2->s_BuffEffectState[j]), o);
            }

            c->Object.Angle[2] = Random::Rand() % 360;

            c->m_iDeleteTime = 150;

            // A castle gate shows what its buff says (Q-MN38c); the preview
            // closes only one without buffs.
            if (gMapManager.InBattleCastle())
            {
                if (const std::optional<battleCastle::GateLooks> gate = battleCastle::GateLooksOf(*c))
                    battleCastle::ShowGateOnArrival(*c, *gate, pData2->m_byPosX, pData2->m_byPosY, true);
            }
        }
        break;
        }

        Offset +=
            (sizeof(PRECEIVE_PREVIEW_PORT_EXTENDED) - (sizeof(BYTE) * (MAX_BUFF_SLOT_INDEX - pData2->s_BuffCount)));
    }
}

void ReceiveMapInfoResult(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_MAP_INFO_RESULT)ReceiveBuffer;
}

void ReceiveGuildCommand(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_GUILD_COMMAND)ReceiveBuffer;
    UI::Siege::SetCommanderMapInfo(pData->m_byTeam, pData->m_byX, pData->m_byY, pData->m_byCmd);
}

void ReceiveGuildMemberLocation(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPWHEADER_DEFAULT_WORD2)ReceiveBuffer;
    int Offset = sizeof(PWHEADER_DEFAULT_WORD2);
    std::vector<UI::Siege::MapLocation> locations;
    locations.reserve(pData->Value);

    for (int i = 0; i < pData->Value; i++)
    {
        auto pData2 = (LPPRECEIVE_MEMBER_LOCATION)(ReceiveBuffer + Offset);
        locations.push_back({0, pData2->m_byX, pData2->m_byY});
        Offset += sizeof(PRECEIVE_MEMBER_LOCATION);
    }

    UI::Siege::ReplaceMemberLocations(locations);
}

void ReceiveGuildNpcLocation(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPWHEADER_DEFAULT_WORD)ReceiveBuffer;
    int Offset = sizeof(PWHEADER_DEFAULT_WORD);
    std::vector<UI::Siege::MapLocation> locations;
    locations.reserve(pData->Value);

    for (int i = 0; i < pData->Value; i++)
    {
        auto pData2 = (LPPRECEIVE_NPC_LOCATION)(ReceiveBuffer + Offset);
        locations.push_back({pData2->m_byType, pData2->m_byX, pData2->m_byY});
        Offset += sizeof(PRECEIVE_NPC_LOCATION);
    }

    UI::Siege::AddNpcLocations(locations);
}

void ReceiveMatchTimer(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPRECEIVE_MATCH_TIMER)ReceiveBuffer;

    UI::Siege::SetMatchTime(pData->m_byHour, pData->m_byMinute);
}

void ReceiveCrywolfInfo(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_CRYWOLF_INFO)ReceiveBuffer;

    M34CryWolf1st::CheckCryWolf1stMVP(pData->btOccupationState, pData->btCrywolfState);
    g_Direction.m_CMVP.GetCryWolfState(pData->btCrywolfState);
}

void ReceiveCrywolStateAltarfInfo(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_CRYWOLF_STATE_ALTAR_INFO)ReceiveBuffer;

    M34CryWolf1st::CheckCryWolf1stMVPAltarfInfo(pData->iCrywolfStatueHP, pData->btAltarState1, pData->btAltarState2,
                                                pData->btAltarState3, pData->btAltarState4, pData->btAltarState5);
}

void ReceiveCrywolfAltarContract(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPPMSG_ANS_CRYWOLF_ALTAR_CONTRACT)ReceiveBuffer;

    int Key = ((int)(pData->btObjIndexH) << 8) + pData->btObjIndexL;

    if (pData->bResult == 0)
    {
        g_CharacterUnRegisterBuff((&Hero->Object), eBuff_CrywolfHeroContracted);

        int level = CharacterAttribute->Level;
        if (level < 260)
        {
            UI::Dialogs::ConfirmRequest cfg;
            cfg.lines = {
                { I18N::Game::DisqualifiedForTheContractRequirement, false },
                { I18N::Game::OnlyLevelAbove350IsAllowedToMakeAContract, false },
            };
            UI::Dialogs::ShowConfirm(std::move(cfg));
            //			M34CryWolf1st::Set_Message_Box(54,0,0);
            //			M34CryWolf1st::Set_Message_Box(55,1,0);
        }
        else
        {
            //			M34CryWolf1st::Set_Message_Box(58,0,0);
            UI::Dialogs::ConfirmRequest cfg;
            cfg.lines.push_back({ I18N::Game::PleaseTryAgainInAWhile, false });
            UI::Dialogs::ShowConfirm(std::move(cfg));
        }
    }
    else if (pData->bResult == 1)
    {
        //		M34CryWolf1st::Set_Message_Box(3,0,0);
        //		M34CryWolf1st::Set_Message_Box(4,1,0);
        {
            extern int Button_Down;
            extern int BackUp_Key;
            BackUp_Key = CharactersClient[TargetNpc].Key;

            UI::Dialogs::ConfirmRequest cfg;
            cfg.lines = {
                { I18N::Game::YouHaveBeenRegisteredToBeAGuardianToProtectTheWolf, false },
                { I18N::Game::YourRoleAsAGuardianWillBeCancelledWhenYouWarp, false },
            };
            // Matches the original's own wiring: this dialog's OK button was registered to
            // CCry_Wolf_Get_Temple::OkBtnDown, not its own handler -- preserved here verbatim.
            cfg.onAccept = []
            {
                if (GameLogic::Items::IsHornMountModel(Hero->Helper.Type))
                {
                    UI::Dialogs::ConfirmRequest dontCfg;
                    dontCfg.lines.push_back({ I18N::Game::ContractCanTBeMadeWhenYouAreOnAMount, false });
                    UI::Dialogs::ShowConfirm(std::move(dontCfg));
                }
                else
                {
                    Button_Down = 2;
                    SocketClient->ToGameServer()->SendCrywolfContractRequest(BackUp_Key);
                }
            };
            UI::Dialogs::ShowConfirm(std::move(cfg));
        }

        M34CryWolf1st::Check_AltarState(Key - 316, pData->btAltarState);

        g_CharacterRegisterBuff((&Hero->Object), eBuff_CrywolfHeroContracted);

        SetAction(&Hero->Object, PLAYER_HEALING_FEMALE1);
        SendRequestAction(Hero->Object, AT_HEALING1);
    }
}

void ReceiveCrywolfLifeTime(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPPMSG_ANS_CRYWOLF_LEFTTIME)ReceiveBuffer;

    M34CryWolf1st::SetTime(pData->btHour, pData->btMinute);
    UI::CryWolf::SetCountdown(pData->btHour, pData->btMinute);
}

void ReceiveCrywolfTankerHit(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_NOTIFY_REGION_MONSTER_ATTACK)ReceiveBuffer;

    M34CryWolf1st::DoTankerFireFixStartPosition(pData->btSourceX, pData->btSourceY, pData->btPointX, pData->btPointY);
}

void ReceiveCrywolfBenefitPlusChaosRate(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_CRYWOLF_BENEFIT_PLUS_CHAOSRATE)ReceiveBuffer;

    g_MixRecipeMgr.SetPlusChaosRate(pData->btPlusChaosRate);
}

void ReceiveCrywolfBossMonsterInfo(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_CRYWOLF_BOSSMONSTER_INFO)ReceiveBuffer;

    M34CryWolf1st::Set_BossMonster(pData->btBossHP, pData->btMonster2);
}

void ReceiveCrywolfPersonalRank(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_CRYWOLF_PERSONAL_RANK)ReceiveBuffer;

    M34CryWolf1st::Set_MyRank(pData->btRank, pData->iGettingExp);
}

void ReceiveCrywolfHeroList(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_CRYWOLF_HERO_LIST_INFO_COUNT)ReceiveBuffer;
    int Offset = sizeof(PMSG_ANS_CRYWOLF_HERO_LIST_INFO_COUNT);
    for (int i = 0; i < pData->btCount; i++)
    {
        auto pData2 = (LPPMSG_ANS_CRYWOLF_HERO_LIST_INFO)(ReceiveBuffer + Offset);
        Offset += sizeof(PMSG_ANS_CRYWOLF_HERO_LIST_INFO);

        wchar_t playerName[MAX_USERNAME_SIZE + 1];
        CMultiLanguage::ConvertFromUtf8(playerName, pData2->szHeroName, MAX_USERNAME_SIZE);
        auto heroClass = gCharacterManager.ChangeServerClassTypeToClientClassType(pData2->btHeroClass);
        M34CryWolf1st::Set_WorldRank(pData2->iRank, heroClass, pData2->iHeroScore, playerName);
    }
}

void ReceiveKanturu3rdStateInfo(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_KANTURU_STATE_INFO)ReceiveBuffer;

    UI::Kanturu::ShowEntryInfo(static_cast<UI::Kanturu::Stage>(pData->btState),
                               static_cast<UI::Kanturu::Detail>(pData->btDetailState),
                               pData->btEnter == 1, pData->btUserCount, pData->iRemainTime);
}

void ReceiveKanturu3rdEnterBossMap(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_ENTER_KANTURU_BOSS_MAP)ReceiveBuffer;
    UI::Kanturu::CompleteEntry(static_cast<UI::Kanturu::EntryResult>(pData->btResult));
}

void ReceiveKanturu3rdCurrentState(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_KANTURU_CURRENT_STATE)ReceiveBuffer;
    M39Kanturu3rd::Kanturu3rdState(pData->btCurrentState, pData->btCurrentDetailState);
    M39Kanturu3rd::CheckSuccessBattle(pData->btCurrentState, pData->btCurrentDetailState);
}

void ReceiveKanturu3rdState(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_KANTURU_STATE_CHANGE)ReceiveBuffer;

    if (M39Kanturu3rd::IsInKanturu3rd())
    {
        if ((pData->btState == KANTURU_STATE_MAYA_BATTLE && (pData->btDetailState == KANTURU_MAYA_DIRECTION_MONSTER1 ||
                                                             pData->btDetailState == KANTURU_MAYA_DIRECTION_MAYA1 ||
                                                             pData->btDetailState == KANTURU_MAYA_DIRECTION_MONSTER2 ||
                                                             pData->btDetailState == KANTURU_MAYA_DIRECTION_MAYA2 ||
                                                             pData->btDetailState == KANTURU_MAYA_DIRECTION_MONSTER3 ||
                                                             pData->btDetailState == KANTURU_MAYA_DIRECTION_MAYA3)) ||
            (pData->btState == KANTURU_STATE_NIGHTMARE_BATTLE &&
             (pData->btDetailState == KANTURU_NIGHTMARE_DIRECTION_BATTLE)))
        {
            UI::Kanturu::SetBattleInfoVisible(true);
        }
        else
        {
            UI::Kanturu::SetBattleInfoVisible(false);
        }
        M39Kanturu3rd::Kanturu3rdState(pData->btState, pData->btDetailState);
        M39Kanturu3rd::CheckSuccessBattle(pData->btState, pData->btDetailState);
    }
}

void ReceiveKanturu3rdResult(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_KANTURU_BATTLE_RESULT)ReceiveBuffer;
    M39Kanturu3rd::Kanturu3rdResult(pData->btResult);
}

void ReceiveKanturu3rdTimer(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_KANTURU_BATTLE_SCENE_TIMELIMIT)ReceiveBuffer;
    UI::Kanturu::SetBattleTime(pData->btTimeLimit);
}

void RecevieKanturu3rdMayaSKill(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_NOTIFY_KANTURU_WIDE_AREA_ATTACK)ReceiveBuffer;
    M39Kanturu3rd::MayaSceneMayaAction(pData->btType);
}

void RecevieKanturu3rdLeftUserandMonsterCount(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_NOTIFY_KANTURU_USER_MONSTER_COUNT)ReceiveBuffer;
    M39Kanturu3rd::Kanturu3rdUserandMonsterCount(pData->bMonsterCount, pData->btUserCount);
}

void ReceiveCursedTempleEnterInfo(const BYTE* ReceiveBuffer)
{
    auto data = (LPPMSG_CURSED_TEMPLE_USER_COUNT)ReceiveBuffer;

    UI::CursedTemple::UpdateEntryCounts(std::span<const std::uint8_t, 6>(data->btUserCount));
}

void ReceiveCursedTempleEnterResult(const BYTE* ReceiveBuffer)
{
    auto data = (LPPMSG_RESULT_ENTER_CURSED_TEMPLE)ReceiveBuffer;

    if (data->Result == 0)
    {
        UI::Windows::HideAll();
    }
    g_CursedTemple->UpdateTempleSystemMsg(data->Result);
}

void ReceiveCursedTempleInfo(const BYTE* ReceiveBuffer)
{
    auto data = (LPPMSG_CURSED_TAMPLE_STATE)ReceiveBuffer;

    std::vector<UI::CursedTemple::PartyPosition> party;
    party.reserve(data->btPartyCount);
    int Offset = sizeof(PMSG_CURSED_TAMPLE_STATE);
    for (int i = 0; i < data->btPartyCount; ++i)
    {
        auto member = (LPPMSG_CURSED_TAMPLE_PARTY_POS)(ReceiveBuffer + Offset);
        party.push_back({ member->wPartyUserIndex, member->byMapNumber, member->btX, member->btY });
        Offset += sizeof(PMSG_CURSED_TAMPLE_PARTY_POS);
    }

    UI::CursedTemple::UpdateMatchStatus({ data->wRemainSec, data->btUserIndex, data->btX, data->btY,
                                          data->btAlliedPoint, data->btIllusionPoint,
                                          static_cast<SEASON3A::eCursedTempleTeam>(data->btMyTeam), party });
    g_CursedTemple->ReceiveCursedTempleInfo(ReceiveBuffer);
}

void ReceiveCursedTempMagicResult(const BYTE* ReceiveBuffer)
{
    auto data = (LPPMSG_CURSED_TEMPLE_USE_MAGIC_RESULT)ReceiveBuffer;
    const WORD skill = (static_cast<WORD>(data->MagicH) << 8) + data->MagicL;
    UI::CursedTemple::ResolveSkill({ skill, data->wSourceObjIndex, data->wTargetObjIndex, data->MagicResult != 0 });
}

void ReceiveCursedTempSkillEnd(const BYTE* ReceiveBuffer)
{
    auto data = (LPPMSG_CURSED_TEMPLE_SKILL_END)ReceiveBuffer;
    const WORD skill = (static_cast<WORD>(data->MagicH) << 8) + data->MagicL;
    UI::CursedTemple::EndSkill(skill, data->wObjIndex);
}

void ReceiveCursedTempSkillPoint(const BYTE* ReceiveBuffer)
{
    auto data = (LPPMSG_CURSED_TEMPLE_SKILL_POINT)ReceiveBuffer;
    UI::CursedTemple::SetSkillPoints(data->btSkillPoint);
}

void ReceiveCursedTempleHolyItemRelics(const BYTE* ReceiveBuffer)
{
}

void ReceiveCursedTempleGameResult(std::span<const BYTE> receiveBuffer)
{
    static_assert(sizeof(PMSG_CURSED_TEMPLE_RESULT) == Network::Packets::IllusionTempleResult::HeaderSize);
    static_assert(sizeof(PMSG_CURSED_TEMPLE_USER_ADD_EXP) == Network::Packets::IllusionTempleResult::PlayerSize);
    static_assert(offsetof(PMSG_CURSED_TEMPLE_USER_ADD_EXP, btClass) == 12);
    const auto result = Network::Packets::ParseIllusionTempleResult(receiveBuffer);
    if (!result)
    {
        mu::log::Get("network")->warn("NET: Invalid Illusion Temple result packet dropped");
        return;
    }

    std::vector<UI::CursedTemple::PlayerResult> players;
    players.reserve(result->playerCount);
    bool unknownClass = false;
    for (const auto& player : std::span(result->players).first(result->playerCount))
    {
        wchar_t name[MAX_USERNAME_SIZE + 1]{};
        CMultiLanguage::ConvertFromUtf8(name, player.name.data(), MAX_USERNAME_SIZE);
        unknownClass |= !player.playerClass.has_value();
        players.push_back(
            {name, player.mapNumber, static_cast<SEASON3A::eCursedTempleTeam>(player.team),
             gCharacterManager.ChangeServerClassTypeToClientClassType(player.playerClass.value_or(DarkWizard)),
             player.addedExperience});
    }
    if (unknownClass)
        mu::log::Get("network")->warn(
            "NET: Illusion Temple result contains an unknown packed class; using Dark Wizard");

    UI::CursedTemple::ShowMatchResult({result->alliedPoints, result->illusionPoints, players});
}

void ReceiveCursedTempleState(const BYTE* ReceiveBuffer)
{
    auto data = (LPPMSG_ILLUSION_TEMPLE_STATE)ReceiveBuffer;

    // 0: wait, 1: wait->ready, 2: ready->play, 3: play->end
    auto cursedtemple = static_cast<SEASON3A::eCursedTempleState>(data->btIllusionTempleState + 1);

    if (cursedtemple == SEASON3A::eCursedTempleState_Ready)
    {
        UI::CursedTemple::BeginReadyPhase();
    }

    g_CursedTemple->ReceiveCursedTempleState(cursedtemple);
}

void ReceiveRaklionStateInfo(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_RAKLION_STATE_INFO)ReceiveBuffer;
    g_Raklion.SetState(pData->btState, pData->btDetailState);
}

void ReceiveRaklionCurrentState(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_RAKLION_CURRENT_STATE)ReceiveBuffer;
    g_Raklion.SetState(pData->btCurrentState, pData->btCurrentDetailState);
}

void RecevieRaklionStateChange(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_RAKLION_STATE_CHANGE)ReceiveBuffer;
    g_Raklion.SetState(pData->btState, pData->btDetailState);
}

void RecevieRaklionBattleResult(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_ANS_RAKLION_BATTLE_RESULT)ReceiveBuffer;
}

void RecevieRaklionWideAreaAttack(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_NOTIFY_RAKLION_WIDE_AREA_ATTACK)ReceiveBuffer;
}

void RecevieRaklionUserMonsterCount(const BYTE* ReceiveBuffer)
{
    auto pData = (LPPMSG_NOTIFY_RAKLION_USER_MONSTER_COUNT)ReceiveBuffer;
}

void ReceiveCheckSumRequest(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPHEADER_DEFAULT_WORD)ReceiveBuffer;
    DWORD dwCheckSum = GetCheckSum(Data->Value);
    SocketClient->ToGameServer()->SendChecksumResponse(dwCheckSum);

    g_ConsoleDebug->Write(MCD_RECEIVE, L"0x03 [ReceiveCheckSumRequest]");
}

extern int TimeRemain;

enum class LuckyCoinRegistrationResult : std::uint8_t
{
    InsufficientItems = 0,
    Registered = 1,
    AlreadyApplied = 100,
};

enum class LuckyCoinExchangeResult : std::uint8_t
{
    InsufficientItems = 0,
    Exchanged = 1,
    InventorySpaceNeeded = 2,
};

bool ReceiveRegistedLuckyCoin(const BYTE* ReceiveBuffer)
{
    auto _pData = (LPPMSG_ANS_GET_COIN_COUNT)ReceiveBuffer;

    if (_pData->nCoinCnt >= 0)
    {
        UI::LuckyCoin::SetRegistrationCount(_pData->nCoinCnt);
        return true;
    }
    return false;
}

bool ReceiveRegistLuckyCoin(const BYTE* ReceiveBuffer)
{
    auto _pData = (LPPMSG_ANS_REGEIST_COIN)ReceiveBuffer;

    UI::LuckyCoin::UnlockRegistration();

    switch (static_cast<LuckyCoinRegistrationResult>(_pData->btResult))
    {
    case LuckyCoinRegistrationResult::InsufficientItems:
    {
        wchar_t szText[100] = { 0, };
        mu_swprintf(szText, I18N::Game::YouAreLackOfSItems, I18N::Game::OperationRegistration);
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines.push_back({ szText, false });
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    case LuckyCoinRegistrationResult::Registered:
    {
        UI::LuckyCoin::SetRegistrationCount(_pData->nCurCoinCnt);
    }
    break;
    case LuckyCoinRegistrationResult::AlreadyApplied:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines.push_back({ I18N::Game::YouCanOnlyApplyOncePerYourAccount, false });
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    default:
        return false;
    }

    return true;
}

bool ReceiveRequestExChangeLuckyCoin(const BYTE* ReceiveBuffer)
{
    auto _pData = (LPPMSG_ANS_TREADE_COIN)ReceiveBuffer;

    UI::LuckyCoin::UnlockExchange();

    switch (static_cast<LuckyCoinExchangeResult>(_pData->btResult))
    {
    case LuckyCoinExchangeResult::InsufficientItems:
    {
        wchar_t szText[100] = { 0, };
        mu_swprintf(szText, I18N::Game::YouAreLackOfSItems, I18N::Game::Exchange1940);
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines.push_back({ szText, false });
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    case LuckyCoinExchangeResult::Exchanged:
    {
        // UI::Windows::Hide(mu::ui::window::INTERFACE_EXCHANGE_LUCKYCOIN);
        UI::Chat::PostSystem(I18N::Game::ExchangeHasBeenMade, mu::ui::window::TYPE_SYSTEM_MESSAGE);
    }
    break;
    case LuckyCoinExchangeResult::InventorySpaceNeeded:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines.push_back({ I18N::Game::MoreThan2X4SpaceInInventoryIsNeeded, false });
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    default:
        return false;
    }

    return true;
}

enum class DoppelEntryResult : std::uint8_t
{
    NoChange = 0,
    Entered = 1,
    AlreadyStarted = 2,
    Outlaw = 3,
    Unlocked = 4,
};

enum class DoppelMatchState : std::uint8_t
{
    Waiting = 0,
    Ready = 1,
    Playing = 2,
    Ended = 3,
};

enum class DoppelIcewalkerState : std::uint8_t
{
    Present = 0,
    Gone = 1,
};

enum class DoppelResult : std::uint8_t
{
    Succeeded = 0,
    Failed = 1,
    MonstersEscaped = 2,
};

bool ReceiveEnterDoppelGangerEvent(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_RESULT_ENTER_DOPPELGANGER)ReceiveBuffer;

    wchar_t szText[256] = {
        0,
    };

    switch (static_cast<DoppelEntryResult>(Data->btResult))
    {
    case DoppelEntryResult::NoChange:
        break;
    case DoppelEntryResult::Entered:
        UI::Doppelganger::SetEntryLocked(true);
        break;
    case DoppelEntryResult::AlreadyStarted:
        mu_swprintf(szText, I18N::Game::BattleHasAlreadyCommencedYouCannotEnter);
        UI::Chat::PostSystem(szText, mu::ui::window::TYPE_ERROR_MESSAGE);
        UI::Doppelganger::SetEntryLocked(true);
        break;
    case DoppelEntryResult::Outlaw:
        mu_swprintf(szText, I18N::Game::YouCannotEnterIfYouAreA1stStageOutlaw);
        UI::Chat::PostSystem(szText, mu::ui::window::TYPE_ERROR_MESSAGE);
        UI::Doppelganger::SetEntryLocked(true);
        break;
    case DoppelEntryResult::Unlocked:
        UI::Doppelganger::SetEntryLocked(false);
        break;
    default:
        return false;
    }

    return true;
}

bool ReceiveDoppelGangerMonsterPosition(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_DOPPELGANGER_MONSTER_POSITION)ReceiveBuffer;
    UI::Doppelganger::SetMonsterPosition(Data->btPosIndex);
    return true;
}

bool ReceiveDoppelGangerState(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_DOPPELGANGER_STATE)ReceiveBuffer;

    switch (static_cast<DoppelMatchState>(Data->btDoppelgangerState))
    {
    case DoppelMatchState::Waiting:
        break;
    case DoppelMatchState::Ready: // wait->ready
        break;
    case DoppelMatchState::Playing: // ready->play
    {
        UI::Doppelganger::ShowMatchFrame();

        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines = {
            { I18N::Game::_3MonstersReachingTheMagicCircle, false },
            { L" ", false },
            { I18N::Game::TheCharacterDyingTheServerDisconnectingOrUsingTheWarpCommand, false },
            { L" ", false },
            { I18N::Game::WillResultInDoppelgangerDefenseFailure, false },
        };
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    case DoppelMatchState::Ended: // play->end
        break;
    }

    return true;
}

bool ReceiveDoppelGangerIcewalkerState(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_DOPPELGANGER_ICEWORKER_STATE)ReceiveBuffer;

    switch (static_cast<DoppelIcewalkerState>(Data->btIceworkerState))
    {
    case DoppelIcewalkerState::Present:
        UI::Doppelganger::SetIcewalkerPosition(true, Data->btPosIndex);
        break;
    case DoppelIcewalkerState::Gone:
        UI::Doppelganger::SetIcewalkerPosition(false, Data->btPosIndex);
        break;
    }

    return true;
}

bool ReceiveDoppelGangerTimePartyState(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_DOPPELGANGER_PLAY_INFO)ReceiveBuffer;

    std::vector<UI::Doppelganger::PartyMemberPosition> members;
    auto pUserPos = (LPPMSG_DOPPELGANGER_USER_POS)&Data->UserPosData;
    for (int i = 0; i < Data->btUserCount; ++i)
        members.push_back({pUserPos[i].wUserIndex, pUserPos[i].btPosIndex});
    UI::Doppelganger::UpdateParty(Data->wRemainSec, members);

    return true;
}

bool ReceiveDoppelGangerResult(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_DOPPELGANGER_RESULT)ReceiveBuffer;

    PlayBuffer(SOUND_CHAOS_END);

    UI::Doppelganger::FinishMatch(static_cast<DoppelResult>(Data->btResult) == DoppelResult::Succeeded);

    switch (static_cast<DoppelResult>(Data->btResult))
    {
    case DoppelResult::Succeeded:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines = {
            { I18N::Game::Congratulations, false },
            { L" ", false },
            { I18N::Game::YouVeSuccessfullyDefendedDoppelganger, false },
        };
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    case DoppelResult::Failed:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines.push_back({ I18N::Game::DoppelgangerDefenseFailed, false });
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    case DoppelResult::MonstersEscaped:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines = {
            { I18N::Game::YouFailedToFendOffMonstersAnd, false },
            { L" ", false },
            { I18N::Game::AllowedThemToReachThePointLine, false },
        };
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    }

    return true;
}

bool ReceiveDoppelGangerMonsterGoal(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_DOPPELGANGER_MONSTER_GOAL)ReceiveBuffer;

    UI::Doppelganger::SetMonsterGoal(Data->btMaxGoalCnt, Data->btGoalCnt);

    return true;
}

bool ReceiveMoveMapChecksum(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_MAPMOVE_CHECKSUM)ReceiveBuffer;

    UI::Hud::SetMoveCommandKey(Data->dwKeyValue);

    return true;
}

bool ReceiveRequestMoveMap(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_ANS_MAPMOVE)ReceiveBuffer;

    if (Data->btResult == 0)
    {
    }
    else
    {
    }

    // 	MAPMOVE_SUCCESS
    // 	MAPMOVE_FAILED,
    // 	MAPMOVE_FAILED_TELEPORT,
    // 	MAPMOVE_FAILED_PSHOP_OPEN,
    // 	MAPMOVE_FAILED_RECALLED,
    // 	MAPMOVE_FAILED_NOT_ENOUGH_EQUIP,
    // 	MAPMOVE_FAILED_WEARING_EQUIP,
    // 	MAPMOVE_FAILED_MURDERER,
    // 	MAPMOVE_FAILED_NOT_ENOUGH_LEVEL,
    // 	MAPMOVE_FAILED_NOT_ENOUGH_ZEN,
    // 	MAPMOVE_FORCED_EVENT_END		= 20,
    // 	MAPMOVE_FORCED_GM

    return true;
}

enum class EmpireEntryResult : std::uint8_t
{
    Entered = 0,
    EntryDelay = 1,
    MissingQuestItem = 2,
    Full = 3,
    ZoneCooldown = 4,
    PartyRequired = 5,
};

enum class EmpireMatchResult : std::uint8_t
{
    Failed = 0,
    ZoneCleared = 1,
    Completed = 2,
};

bool ReceiveEnterEmpireGuardianEvent(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_RESULT_ENTER_EMPIREGUARDIAN)ReceiveBuffer;

    switch (static_cast<EmpireEntryResult>(Data->Result))
    {
    case EmpireEntryResult::Entered:
    {
        UI::EmpireGuardian::SetEntryInfo(Data->Day, Data->Zone, Data->RemainTick);

        g_EmpireGuardian1.SetWeather((int)Data->Wheather);
    }
    break;
    case EmpireEntryResult::EntryDelay:
    {
        wchar_t szText[256] = {};
        mu_swprintf(szText, I18N::Game::EnterAfterDMinutes, (Data->RemainTick / 60000));
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines = {
            { I18N::Game::EntryTime2798, false },
            { L" ", false },
            { szText, false },
        };
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    case EmpireEntryResult::MissingQuestItem:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines.push_back({ I18N::Game::QuestItemMissing, false });
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    case EmpireEntryResult::Full:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines.push_back({ I18N::Game::CapacityExceeded, false });
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    case EmpireEntryResult::ZoneCooldown:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines.push_back({ I18N::Game::ThereIsStillTimeRemainingInThisZone, false });
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    case EmpireEntryResult::PartyRequired:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines.push_back({ I18N::Game::YouCanOnlyEnterAsAMemberOfAParty, false });
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;

    default:
        return false;
    }

    return true;
}

bool ReceiveRemainTickEmpireGuardian(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_REMAINTICK_EMPIREGUARDIAN)ReceiveBuffer;

    UI::EmpireGuardian::UpdateTimer(Data->Type, Data->RemainTick, Data->MonsterCount);

    return true;
}

bool ReceiveResultEmpireGuardian(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPMSG_CLEAR_RESULT_EMPIREGUARDIAN)ReceiveBuffer;

    switch (static_cast<EmpireMatchResult>(Data->Result))
    {
    case EmpireMatchResult::Failed:
    {
        UI::Dialogs::ConfirmRequest cfg;
        cfg.lines = {
            { I18N::Game::YouHaveFailedToConquerThe, false },
            { I18N::Game::FortressOfEmpireGuardians, false },
        };
        UI::Dialogs::ShowConfirm(std::move(cfg));
    }
    break;
    case EmpireMatchResult::ZoneCleared:
    {
        UI::EmpireGuardian::ShowZoneCleared();
    }
    break;
    case EmpireMatchResult::Completed:
    {
        UI::EmpireGuardian::ShowFinalReward(Data->Exp);
    }
    break;
    }

    UI::EmpireGuardian::HideTimer();

    return true;
}

#ifdef KJH_ADD_INGAMESHOP_UI_SYSTEM

// (0xD2)(0x01)
// D2 01 CashShopPointInfo: the view type at 4, then five doubles. The exact sizes of the
// D2 packets are generated from OpenMU's XML (wire_sizes.generated.h); the handlers cast the
// buffer, so a field at the wrong offset would be read without any message.
static_assert(offsetof(PMSG_CASHSHOP_CASHPOINT_ANS, dTotalCash) == 5);
static_assert(offsetof(PMSG_CASHSHOP_CASHPOINT_ANS, dTotalMileage) == 37);

bool ReceiveIGS_CashPoint(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_CASHSHOP_CASHPOINT_ANS)pReceiveBuffer;
    g_InGameShopSystem->SetTotalCash((double)Data->dTotalCash);
    g_InGameShopSystem->SetTotalPoint((double)Data->dTotalPoint);
    g_InGameShopSystem->SetCashCreditCard((double)Data->dCashCredit);
    g_InGameShopSystem->SetCashPrepaid((double)Data->dCashPrepaid);
    g_InGameShopSystem->SetTotalMileage((double)Data->dTotalMileage);
    return true;
}

// (0xD2)(0x02)
bool ReceiveIGS_ShopOpenResult(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_CASHSHOP_SHOPOPEN_ANS)pReceiveBuffer;

    g_InGameShopSystem->SetIsRequestShopOpenning(false);

    if ((BYTE)Data->byShopOpenResult == 0)
    {
        return false;
    }

    SocketClient->ToGameServer()->SendCashShopPointInfoRequest();
    char szCode = UI::Shop::CashShopStorageCode();
    SocketClient->ToGameServer()->SendCashShopStorageListRequest(1, szCode);

    UI::Windows::Show(mu::ui::window::INTERFACE_INGAMESHOP);

    return true;
}

// D2 03 CashShopItemBuyResult: the result at 4, the left count at 5.
static_assert(offsetof(PMSG_CASHSHOP_BUYITEM_ANS, byResultCode) == 4);
static_assert(offsetof(PMSG_CASHSHOP_BUYITEM_ANS, lItemLeftCount) == 5);

// (0xD2)(0x03)
bool ReceiveIGS_BuyItem(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_CASHSHOP_BUYITEM_ANS)pReceiveBuffer;

    switch ((BYTE)Data->byResultCode)
    {
    case static_cast<BYTE>(-2):
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::PurchaseFailed, I18N::Game::DatabaseAccessFailed);
    }
    break;
    case static_cast<BYTE>(-1):
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::PurchaseFailed, I18N::Game::ADatabaseErrorHasOccurred);
    }
    break;
    case 0:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::PurchaseCompleted, I18N::Game::YourPurchaseHasBeenMade);

        SocketClient->ToGameServer()->SendCashShopPointInfoRequest();

        char szCode = UI::Shop::CashShopStorageCode();
        SocketClient->ToGameServer()->SendCashShopStorageListRequest(1, szCode);
    }
    break;
    case 1:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::PurchaseFailed, I18N::Game::YouDoNotHaveEnoughWCoinOrPoints);
    }
    break;
    case 2:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::PurchaseFailed, I18N::Game::YouDoNotHaveEnoughSpaceInStorage);
    }
    break;
    case 3:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::PurchaseFailed, I18N::Game::ThisItemHasSoldOut);
    }
    break;
    case 4:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::PurchaseFailed, I18N::Game::ThisItemIsNotCurrentlyAvailable);
    }
    break;
    case 5:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::PurchaseFailed, I18N::Game::ThisItemIsNoLongerAvailable);
    }
    break;
    case 6:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::PurchaseFailed, I18N::Game::ThisItemCannotBeBought);
    }
    break;
    case 7:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::PurchaseFailed, I18N::Game::EventItemsCannotBeBought);
    }
    break;
    case 8:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::PurchaseFailed,
                            I18N::Game::YouVeExceededTheMaximumNumberOfTimesYouCanPurchaseEventItems);
    }
    break;
    case 9:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::PurchaseFailed,
                            I18N::Game::YouHaveSelectedAnIncorrectWCoinTypePleaseSelectAgain);
    }
    break;
    default:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::Error2, I18N::Game::UnknownError);
    }
    break;
    }

    return true;
}

//----------------------------------------------------------------------------
// (0xD2)(0x04)
// D2 04 CashShopItemGiftResult: the result at 4, the left count at 5, the limited cash at 9.
static_assert(offsetof(PMSG_CASHSHOP_GIFTSEND_ANS, lItemLeftCount) == 5);
static_assert(offsetof(PMSG_CASHSHOP_GIFTSEND_ANS, dLimitedCash) == 9);

bool ReceiveIGS_SendItemGift(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_CASHSHOP_GIFTSEND_ANS)pReceiveBuffer;

    switch ((BYTE)Data->byResultCode)
    {
    case static_cast<BYTE>(-2):
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::GiftDeliveryFailed, I18N::Game::DatabaseAccessFailed);
    }
    break;
    case static_cast<BYTE>(-1):
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::GiftDeliveryFailed, I18N::Game::ADatabaseErrorHasOccurred);
    }
    break;
    case 0:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::GiftDelivered, I18N::Game::YourGiftHasBeenDelivered);

        SocketClient->ToGameServer()->SendCashShopPointInfoRequest();
    }
    break;
    case 1:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::GiftDeliveryFailed, I18N::Game::YouDoNotHaveEnoughCash);
    }
    break;
    case 2:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::GiftDeliveryFailed, I18N::Game::TheRecipientSStorageIsFull);
    }
    break;
    case 3:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::GiftDeliveryFailed, I18N::Game::CannotFindTheRecipient);
    }
    break;
    case 4:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::GiftDeliveryFailed, I18N::Game::ThisItemHasSoldOut);
    }
    break;
    case 5:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::GiftDeliveryFailed, I18N::Game::ThisItemIsNoLongerAvailable);
    }
    break;
    case 6:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::Error2, I18N::Game::ThisItemIsNoLongerAvailable);
    }
    break;
    case 7:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::GiftDeliveryFailed, I18N::Game::ThisItemCannotBeSentAsAGift);
    }
    break;
    case 8:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::GiftDeliveryFailed, I18N::Game::ThisEventItemCannotBeSentAsAGift);
    }
    break;
    case 9:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::GiftDeliveryFailed, I18N::Game::YouVeExceededTheNumberOfEventItemGiftsAllowed);
    }
    break;
    case 10:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::GiftDeliveryFailed,
                            I18N::Game::YouHaveSelectedAnIncorrectWCoinTypePleaseSelectAgain);
    }
    break;
    case 20:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::GiftDeliveryFailed, I18N::Game::IDDoesNotExist);
    }
    break;
    default:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::Error2, I18N::Game::UnknownError);
    }
    break;
    }

    return true;
}

// (0xD2)(0x06)
bool ReceiveIGS_StorageItemListCount(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_CASHSHOP_STORAGECOUNT)pReceiveBuffer;
    UI::Shop::SetCashShopStoragePage((int)Data->wTotalItemCount, (int)Data->wCurrentItemCount, (int)Data->wTotalPage,
                                     (int)Data->wPageIndex);
    return true;
}

// D2 0D CashShopStorageItem: five 32-bit sequences from 4, the cash points at 24 and the item
// type at 32. AddStorageItem() drops an item whose type isn't 'C' or 'P' without a message.
static_assert(offsetof(PMSG_CASHSHOP_STORAGELIST, lStorageIndex) == 4);
static_assert(offsetof(PMSG_CASHSHOP_STORAGELIST, lPriceSeq) == 20);
static_assert(offsetof(PMSG_CASHSHOP_STORAGELIST, dCashPoint) == 24);
static_assert(offsetof(PMSG_CASHSHOP_STORAGELIST, chItemType) == 32);

// (0xD2)(0x0D)
bool ReceiveIGS_StorageItemList(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_CASHSHOP_STORAGELIST)pReceiveBuffer;

#ifdef KJH_MOD_SHOP_SCRIPT_DOWNLOAD
    if (g_InGameShopSystem->IsShopOpen() == false)
        return false;
#endif // KJH_MOD_SHOP_SCRIPT_DOWNLOAD

    UI::Shop::AddCashShopStorageItem({ (int)Data->lStorageIndex, (int)Data->lItemSeq, (int)Data->lStorageGroupCode,
                                       (int)Data->lProductSeq, (int)Data->lPriceSeq, (int)Data->dCashPoint,
                                       (char)Data->chItemType });
    return true;
}

// D2 0E CashShopGiftStorageItem: the storage item's fields, then the sender at 33 and the
// message at 44.
static_assert(offsetof(PMSG_CASHSHOP_GIFTSTORAGELIST, dCashPoint) == 24);
static_assert(offsetof(PMSG_CASHSHOP_GIFTSTORAGELIST, chItemType) == 32);
static_assert(offsetof(PMSG_CASHSHOP_GIFTSTORAGELIST, chSendUserName) == 33);
static_assert(offsetof(PMSG_CASHSHOP_GIFTSTORAGELIST, chMessage) == 44);

// (0xD2)(0x0E)
bool ReceiveIGS_StorageGiftItemList(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_CASHSHOP_GIFTSTORAGELIST)pReceiveBuffer;

#ifdef KJH_MOD_SHOP_SCRIPT_DOWNLOAD
    if (g_InGameShopSystem->IsShopOpen() == false)
        return false;
#endif // KJH_MOD_SHOP_SCRIPT_DOWNLOAD

    wchar_t szID[MAX_USERNAME_SIZE + 1];
    wchar_t szMessage[MAX_GIFT_MESSAGE_SIZE];
    CMultiLanguage::ConvertFromUtf8(szID, Data->chSendUserName, MAX_USERNAME_SIZE);
    CMultiLanguage::ConvertFromUtf8(szMessage, Data->chMessage, MAX_GIFT_MESSAGE_SIZE);

    UI::Shop::AddCashShopStorageItem({ (int)Data->lStorageIndex, (int)Data->lItemSeq, (int)Data->lStorageGroupCode,
                                       (int)Data->lProductSeq, (int)Data->lPriceSeq, (int)Data->dCashPoint,
                                       (char)Data->chItemType, true, szID, szMessage });
    return true;
}

//----------------------------------------------------------------------------
// (0xD2)(0x07)
bool ReceiveIGS_SendCashGift(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_CASHSHOP_CASHSEND_ANS)pReceiveBuffer;
    return true;
}

//----------------------------------------------------------------------------
// (0xD2)(0x08)
bool ReceiveIGS_PossibleBuy(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_CASHSHOP_ITEMBUY_CONFIRM_ANS)pReceiveBuffer;
    return true;
}

// (0xD2)(0x09)
bool ReceiveIGS_LeftCountItem(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_CASHSHOP_ITEMBUY_LEFT_COUNT_ANS)pReceiveBuffer;
    return true;
}

// (0xD2)(0x0B)
bool ReceiveIGS_UseStorageItem(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_CASHSHOP_STORAGE_ITEM_USE_ANS)pReceiveBuffer;

    switch ((BYTE)Data->byResult)
    {
    case static_cast<BYTE>(-2):
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::FailedToUse, I18N::Game::ADatabaseAccessErrorHasOccurred);
    }
    break;
    case static_cast<BYTE>(-1):
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::FailedToUse, I18N::Game::ThereHasBeenAnError);
    }
    break;
    case 0:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::ItemUsed, I18N::Game::TheItemHasBeenUsed);

        UI::Shop::RefreshCashShopStorage();
    }
    break;
    case 1:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::FailedToUse, I18N::Game::UseStorageDoesNotExist);
    }
    break;
    case 2:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::FailedToUse, I18N::Game::YouCanReceiveThisItemOnlyFromAPCCafe);
    }
    break;
    case 3:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::FailedToUse, I18N::Game::AnActiveColorPlanExistsInTheSelectedPeriod);
    }
    break;
    case 4:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::FailedToUse, I18N::Game::AnActivePersonalFixedPlanExistsInTheSelectedPeriod);
    }
    break;
    case 21:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::FailedToUse, I18N::Game::NotEnoughSpacePleaseCheckFreeSpaceInYourInventory);
    }
    break;
    case 22:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::FailedToUse, I18N::Game::CannotUseTheSelectedItem);
    }
    break;
#ifdef LEM_FIX_SERVERMSG_SEALITEM
    case 24:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::FailedToUse, I18N::Game::ThisItemCannotBeUsedAlongWithAnItemThatSAlreadyInUse);
    }
    break;
#endif // LEM_FIX_SERVERMSG_SEALITEM
    default:
    {
        mu::ui::window::CreateOkMessageBoxWithTitle(I18N::Game::Error2, I18N::Game::UnknownError);
    }
    break;
    }
    return true;
}

// (0xD2)(0x0C)
bool ReceiveIGS_UpdateScript(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_CASHSHOP_VERSION_UPDATE)pReceiveBuffer;

#ifdef KJH_MOD_SHOP_SCRIPT_DOWNLOAD
    g_InGameShopSystem->SetScriptVersion(Data->wSaleZone, Data->wYear, Data->wYearIdentify);
    g_InGameShopSystem->ShopOpenUnLock();
#else  // KJH_MOD_SHOP_SCRIPT_DOWNLOAD
    if (UI::Windows::IsVisible(mu::ui::window::INTERFACE_INGAMESHOP) == true)
    {
        SendRequestIGS_CashShopOpen(1);
        UI::Windows::Hide(mu::ui::window::INTERFACE_INGAMESHOP);
    }

    g_InGameShopSystem->Release();

    g_InGameShopSystem->SetScriptVersion(Data->wSaleZone, Data->wYear, Data->wYearIdentify);

    if (g_InGameShopSystem->ScriptDownload() == false)
    {
        return false;
    }

    g_InGameShopSystem->Initalize();
    UI::Shop::ReloadCashShopZones();
#endif // KJH_MOD_SHOP_SCRIPT_DOWNLOAD

    return true;
}

// (0xD2)(0x13)
bool ReceiveIGS_EventItemlistCnt(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_CASHSHOP_EVENTITEM_COUNT)pReceiveBuffer;

    g_InGameShopSystem->InitEventPackage((int)Data->wEventItemListCount);

    return true;
}

//(0xD2)(0x14)
bool ReceiveIGS_EventItemlist(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_CASHSHOP_EVENTITEM_LIST)pReceiveBuffer;
    g_InGameShopSystem->InsertEventPackage(Data->lPackageSeq);
    return true;
}

// (0xD2)(0x15)
bool ReceiveIGS_UpdateBanner(const BYTE* pReceiveBuffer)
{
#ifndef KWAK_FIX_COMPILE_LEVEL4_WARNING_EX
    auto Data = (LPPMSG_CASHSHOP_BANNER_UPDATE)pReceiveBuffer;
#endif // KWAK_FIX_COMPILE_LEVEL4_WARNING_EX

#ifdef KJH_MOD_SHOP_SCRIPT_DOWNLOAD
    g_InGameShopSystem->SetBannerVersion(Data->wBannerZone, Data->wYear, Data->wYearIdentify);
#else // KJH_MOD_SHOP_SCRIPT_DOWNLOAD
    if (g_InGameShopSystem->IsShopOpen() == false)
        return false;

#ifdef _DEBUG
    g_InGameShopSystem->SetBannerVersion(583, 0, 0);
#else  // _DEBUG
    g_InGameShopSystem->SetBannerVersion(Data->wBannerZone, Data->wYear, Data->wYearIdentify);
#endif // _DEBUG

    if (g_InGameShopSystem->BannerDownload() == false)
    {
        return false;
    }

    UI::Shop::SetCashShopBanner(g_InGameShopSystem->GetBannerFileName(), g_InGameShopSystem->GetBannerURL());
#endif // KJH_MOD_SHOP_SCRIPT_DOWNLOAD

    return true;
}

#endif // KJH_ADD_INGAMESHOP_UI_SYSTEM

#ifdef PBG_ADD_SECRETBUFF
bool ReceiveFatigueTime(const BYTE* pReceiveBuffer)
{
    LPPMSG_FATIGUEPERCENTAGE Data = (LPPMSG_FATIGUEPERCENTAGE)pReceiveBuffer;

    if (g_FatigueTimeSystem->SetFatiguePercentage(Data->btFatiguePercentage))
    {
        g_FatigueTimeSystem->SetIsFatigueSystem(true);
        return true;
    }
    else
        return false;

    return false;
}
#endif // PBG_ADD_SECRETBUFF

#ifdef LJH_ADD_SYSTEM_OF_EQUIPPING_ITEM_FROM_INVENTORY
bool ReceiveEquippingInventoryItem(const BYTE* pReceiveBuffer)
{
    LPPMSG_ANS_INVENTORY_EQUIPMENT_ITEM Data = (LPPMSG_ANS_INVENTORY_EQUIPMENT_ITEM)pReceiveBuffer;

    int iResult = (int)Data->btResult;
    int iItemPos = (int)Data->btItemPos;

    if (!(iResult == 254 || iResult == 255))
        return false;

    if (iItemPos < MAX_EQUIPMENT || iItemPos >= MAX_INVENTORY)
        return false;

    ITEM* pItem = UI::Inventory::FindMainInventoryItem(iItemPos);
    pItem->Durability = iResult;

#ifdef CONSOLE_DEBUG
    g_ConsoleDebug->Write(MCD_RECEIVE, L"[0xBF][0x20]  [ReceiveEquippingInventoryItem]");
#endif // CONSOLE_DEBUG

    return true;
}
#endif // LJH_ADD_SYSTEM_OF_EQUIPPING_ITEM_FROM_INVENTORY

#ifdef KJH_ADD_PERIOD_ITEM_SYSTEM

bool ReceivePeriodItemListCount(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_PERIODITEMEX_ITEMCOUNT)pReceiveBuffer;
    return true;
}

// D2 12 period item list: not in OpenMU's XML, so its size is guarded here. The struct isn't
// packed; the expire date is at 8.
static_assert(sizeof(PMSG_PERIODITEMEX_ITEMLIST) == 12);
static_assert(offsetof(PMSG_PERIODITEMEX_ITEMLIST, lExpireDate) == 8);

bool ReceivePeriodItemList(const BYTE* pReceiveBuffer)
{
    auto Data = (LPPMSG_PERIODITEMEX_ITEMLIST)pReceiveBuffer;

    if (Data->wItemSlotIndex < MAX_EQUIPMENT_INDEX)
    {
        CharacterMachine->Equipment[Data->wItemSlotIndex].lExpireTime = (long)Data->lExpireDate;
    }
    else
    {
        // The main inventory or its extension.
        ITEM* pItem = UI::Inventory::FindPlayerItem(Data->wItemSlotIndex);

        if (pItem == nullptr)
            return false;

        pItem->lExpireTime = (long)Data->lExpireDate;
    }

    return true;
}
#endif // KJH_ADD_PERIOD_ITEM_SYSTEM

BOOL ReceiveStraightAttack(const BYTE* ReceiveBuffer, int Size, BOOL bEncrypted)
{
    auto Data = (LPPRECEIVE_STRAIGHTATTACK)ReceiveBuffer;
    int SourceKey = ((int)(Data->SourceKeyH) << 8) + Data->SourceKeyL;
    int TargetKey = ((int)(Data->TargetKeyH) << 8) + Data->TargetKeyL;
    int Success = (TargetKey >> 15);

    WORD AttackNumber = ((WORD)(Data->AttackH) << 8) + Data->AttackL;

    TargetKey &= 0x7FFF;
    int Index = FindCharacterIndex(SourceKey);
    int TargetIndex = FindCharacterIndex(TargetKey);
    if (TargetIndex == MAX_CHARACTERS_CLIENT && AttackNumber != AT_SKILL_DARKSIDE &&
        AttackNumber != AT_SKILL_DARKSIDE_STR)
        return (TRUE);

    AttackPlayer = Index;
    CHARACTER* sc = &CharactersClient[Index];
    CHARACTER* tc = &CharactersClient[TargetIndex];
    OBJECT* so = &sc->Object;
    OBJECT* to = &tc->Object;

    if (sc != Hero && to->Visible)
        so->Angle[2] = CreateAngle2D(so->Position, to->Position);

    sc->TargetCharacter = TargetIndex;

    sc->SkillSuccess = (Success != 0);
    sc->Skill = AttackNumber;

    so->m_sTargetIndex = TargetIndex;

    if (g_CMonkSystem.IsRageHalfwaySkillAni(AttackNumber))
    {
        auto isBeastUppercut = AttackNumber == AT_SKILL_BEAST_UPPERCUT || AttackNumber == AT_SKILL_BEAST_UPPERCUT_STR ||
                               AttackNumber == AT_SKILL_BEAST_UPPERCUT_MASTERY;
        if (sc != Hero && isBeastUppercut)
        {
            g_CMonkSystem.SetRageSkillAni(AttackNumber, so);
            g_CMonkSystem.RageCreateEffect(so, AttackNumber);
        }
        else if (!isBeastUppercut)
        {
            g_CMonkSystem.SetRageSkillAni(AttackNumber, so);
        }
        sc->AttackTime = 1;
    }

    switch (AttackNumber)
    {
    case AT_SKILL_DARKSIDE:
    case AT_SKILL_DARKSIDE_STR:
    {
        if (sc != Hero)
            g_CMonkSystem.RageCreateEffect(so, AttackNumber);

        g_CMonkSystem.SetRageSkillAni(AttackNumber, so);
        sc->AttackTime = 1;
    }
    break;
    }

    return (TRUE);
}

void ReceiveDarkside(const BYTE* ReceiveBuffer)
{
    auto Data = (LPPRECEIVE_DARKSIDE_INDEX)ReceiveBuffer;

    auto skill = static_cast<ActionSkillType>(Data->MagicNumber);
    if (skill == AT_SKILL_DARKSIDE || skill == AT_SKILL_DARKSIDE_STR)
    {
        g_CMonkSystem.InitDarksideTarget();
        g_CMonkSystem.SetDarksideTargetIndex(Data->TargerIndex, skill);
    }
}

static void ProcessPacket(const BYTE* ReceiveBuffer, int32_t Size)
{
    auto received_span = std::span<const BYTE>(ReceiveBuffer, Size);
    BYTE HeadCode = 0;
    BOOL bEncrypted = ReceiveBuffer[0] >= 0xC3;
    BOOL bIsC1C3 = ReceiveBuffer[0] % 2 == 1;
    if (bIsC1C3) // C1 and C3
    {
        HeadCode = ReceiveBuffer[2];
    }
    else
    {
        HeadCode = ReceiveBuffer[3];
    }
    switch (HeadCode)
    {
    case 0xF1:
    {
        auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
        switch (Data->SubCode)
        {
        case 0x00: // receive join server
            ReceiveJoinServer(ReceiveBuffer);
            break;
        case 0x01: // receive log in
            // AddDebugText(ReceiveBuffer,Size);
            switch (Data->Value)
            {
            case 0x20:
                CurrentProtocolState = RECEIVE_LOG_IN_SUCCESS;
                LogIn = 2;
                CheckHack();
                break;
            case 0x00:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_PASSWORD);
                break;
            case 0x01:
                CurrentProtocolState = RECEIVE_LOG_IN_SUCCESS;
                LogIn = 2;
                CheckHack();
                break;
            case 0x02:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_ID);
                break;
            case 0x03:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_ID_CONNECTED);
                break;
            case 0x04:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_SERVER_BUSY);
                break;
            case 0x05:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_ID_BLOCK);
                break;
            case 0x06:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_VERSION);
                g_ErrorReport.Write(L"Version dismatch. - Login\r\n");
                break;
            case 0x07:
            default:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_CONNECT);
                break;
            case 0x08:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_ERROR);
                break;
            case 0x09:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_NO_PAYMENT_INFO);
                break;
            case 0x0a:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_USER_TIME1);
                break;
            case 0x0b:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_USER_TIME2);
                break;
            case 0x0c:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_PC_TIME1);
                break;
            case 0x0d:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_PC_TIME2);
                break;
            case 0x11:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_ONLY_OVER_15);
                break;
            case 0x40:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_CHARGED_CHANNEL);
                break;
            case 0xc0:
            case 0xd0:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_POINT_DATE);
                break;
            case 0xc1:
            case 0xd1:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_POINT_HOUR);
                break;
            case 0xc2:
            case 0xd2:
                UI::LoginScene::ShowMessage(RECEIVE_LOG_IN_FAIL_INVALID_IP);
                break;
            }
            break;
        case 0x02:
            if (!ReceiveLogOut(ReceiveBuffer, bEncrypted))
            {
                // return ( FALSE);
            }
            break;
        case 0x12: // 0x02 receive create account
            switch (Data->Value)
            {
            case 0x00:
                CurrentProtocolState = RECEIVE_CREATE_ACCOUNT_FAIL_ID;
                break;
            case 0x01:
                CurrentProtocolState = RECEIVE_CREATE_ACCOUNT_SUCCESS;
                break;
            case 0x02:
                CurrentProtocolState = RECEIVE_CREATE_ACCOUNT_FAIL_RESIDENT;
                break;
            }
            break;
        case 0x03: // receive confirm password
            // AddDebugText(ReceiveBuffer,Size);
            ReceiveConfirmPassword(ReceiveBuffer);
            break;
        case 0x04: // receive confirm password
            // AddDebugText(ReceiveBuffer,Size);
            ReceiveConfirmPassword2(received_span);
            break;
        case 0x05: // receive change password
            ReceiveChangePassword(ReceiveBuffer);
            break;
        }
        break;
    }
    case 0xF3:
    {
        int subcode;
        if (bIsC1C3)
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        else
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
            subcode = Data->SubCode;
        }

        g_ConsoleDebug->Write(MCD_RECEIVE, L"Recv [0xF3][0x%02x]", subcode);

        switch (subcode)
        {
        case 0x00: // receive characters list
            ReceiveCharacterListExtended(ReceiveBuffer);
            break;
        case 0x01: // receive create character
            ReceiveCreateCharacter(ReceiveBuffer);
            break;
        case 0x02: // receive delete character
            ReceiveDeleteCharacter(ReceiveBuffer);
            break;
        case 0x03: // receive join map server
            if (!ReceiveJoinMapServer(received_span))
            {
                // safe_cast logged the size mismatch; reiterate the user-visible
                // symptom so the cause is obvious in the console.
                g_ConsoleDebug->Write(
                    MCD_ERROR, L"[ReceiveJoinMapServer] dropped -- protocol state stays REQUEST_JOIN_MAP_SERVER, "
                               L"main render will not be enabled (loading screen will appear frozen).");
                // return ( FALSE);
            }
            break;
        case 0x04: // receive revival
            ReceiveRevival(ReceiveBuffer);
            break;
        case 0x10: // receive inventory
            ReceiveInventoryExtended(received_span);
            break;
        case 0x05: // receive level up
            ReceiveLevelUp(ReceiveBuffer, Size);
            break;
        case 0x06: // receive Add Point
            if (Size >= sizeof(PRECEIVE_ADD_POINT_EXTENDED))
            {
                ReceiveAddPointExtended(ReceiveBuffer);
            }
            else
            {
                ReceiveAddPoint(ReceiveBuffer);
            }

            break;
        case 0x07: // receive damage
            ReceiveDamage(ReceiveBuffer);
            break;
        case 0x08:
            ReceivePK(ReceiveBuffer);
            break;
        case 0x11:
            ReceiveMagicList(ReceiveBuffer);
            break;
        case 0x13:
            // not really in use in OpenMU
            ReceiveEquipment(received_span);
            break;
        case 0x14:
            ReceiveModifyItemExtended(received_span);
            break;
        case 0x20:
            ReceiveSummonLife(ReceiveBuffer);
            break;
        case 0x22:
            ReceiveWTTimeLeft(ReceiveBuffer);
            break;

        case 0x24:
            ReceiveWTMatchResult(ReceiveBuffer);
            break;

        case 0x25:
            ReceiveWTBattleSoccerGoalIn(ReceiveBuffer);
            break;
        case 0x23:
            ReceiveSoccerScore(ReceiveBuffer);
            break;
        case 0x30:
            ReceiveOption(ReceiveBuffer);
            break;
        case 0x32:
            ReceiveSetPointsExtended(ReceiveBuffer);
            break;
        case 0x40:
            ReceiveServerCommand(ReceiveBuffer);
            break;
        case 0x50:
            Receive_Master_Level_Exp(ReceiveBuffer, Size);
            break;
        case 0x51:
            Receive_Master_LevelUp(ReceiveBuffer, Size);
            break;
        case 0x52:
            Receive_Master_LevelGetSkill(ReceiveBuffer);
            break;
        case 0x53:
            Receive_Master_SetSkillList(std::span<const BYTE>(ReceiveBuffer, static_cast<std::size_t>(Size)));
            break;
        }
        break;
    }
    case 0xF4:
    {
        int subcode;
        if (bIsC1C3)
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        else
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        switch (subcode)
        {
        case 0x06:
            ReceiveServerList(ReceiveBuffer);
            break;
        case 0x03:
            ReceiveServerConnect(ReceiveBuffer);
            break;
        case 0x05:
            ReceiveServerConnectBusy(ReceiveBuffer);
            break;
        }
        break;
    }
    case 0x00: // chat
        ReceiveChat(ReceiveBuffer);
        break;
    case 0x01: // chat
        ReceiveChatKey(ReceiveBuffer);
        break;
    case 0x02: // chat whisper
        ReceiveChatWhisper(ReceiveBuffer);
        break;
    case 0x03:
        ReceiveCheckSumRequest(ReceiveBuffer);
        break;
    case 0x0B:
        AddDebugText(ReceiveBuffer, Size);
        ReceiveEvent(ReceiveBuffer);
        break;
    case 0x0C:
        // AddDebugText(ReceiveBuffer,Size);
        ReceiveChatWhisperResult(ReceiveBuffer);
        break;
    case 0x0D: // notice
        ReceiveNotice(ReceiveBuffer);
        break;
    case 0x0f:
        ReceiveWeather(ReceiveBuffer);
        break;
    case PACKET_MOVE: // move character
        ReceiveMoveCharacter(received_span);
        break;
    case PACKET_POSITION: // move position
        ReceiveMovePosition(ReceiveBuffer);
        break;
    case 0x12: // create characters
        AddDebugText(ReceiveBuffer, Size);
        ReceiveCreatePlayerViewportExtended(received_span);
        break;
    case 0x13: // create monsters
        // AddDebugText(ReceiveBuffer,Size);
        ReceiveCreateMonsterViewport(ReceiveBuffer);
        break;
    case 0x1F: // create monsters
        // AddDebugText(ReceiveBuffer,Size);
        ReceiveCreateSummonViewport(ReceiveBuffer);
        break;
    case 0x45: // create monsters
        // AddDebugText(ReceiveBuffer,Size);
        ReceiveCreateTransformViewport(received_span);
        break;
    case 0x14: // delete characters & monsters
        // AddDebugText(ReceiveBuffer,Size);
        ReceiveDeleteCharacterViewport(ReceiveBuffer);
        break;
    case 0x20: // create item
        ReceiveCreateItemViewportExtended(received_span);
        break;
    case 0x2F:
        ReceiveCreateMoney(received_span);
        break;
    case 0x21: // delete item
        ReceiveDeleteItemViewport(ReceiveBuffer);
        break;
    case 0x22: // get item
        ReceiveGetItem(received_span);
        break;
    case 0x23: // drop item
        ReceiveDropItem(ReceiveBuffer);
        break;
    case 0x24: // equipment item
        AddDebugText(ReceiveBuffer, Size);
        ReceiveEquipmentItemExtended(received_span);
        break;
    case 0x25: // change character
        ReceiveChangePlayer(received_span);
        break;
    case PACKET_ATTACK: // attack character
        ReceiveAttackDamageExtended(ReceiveBuffer);
        break;
    case 0x18: // action character
        ReceiveAction(ReceiveBuffer, Size);
        break;
    case 0x19: // magic
        if (!ReceiveMagic(ReceiveBuffer, Size, bEncrypted))
        {
            // return ( FALSE);
        }
        break;
    case 0x69:
        if (!ReceiveMonsterSkill(ReceiveBuffer, Size, bEncrypted))
        {
            // return ( FALSE);
        }
        break;
    case 0x1A: // magic
        ReceiveMagicPosition(ReceiveBuffer, Size);
        break;
    case 0x1E: // magic
        if (!ReceiveMagicContinue(ReceiveBuffer, Size, bEncrypted))
        {
            // return ( FALSE);
        }
        break;
    case 0x1B: // magic
        ReceiveMagicFinish(ReceiveBuffer);
        break;
    case 0x07: // setmagicstatus
        ReceiveSkillStatus(std::span<const BYTE>(ReceiveBuffer, static_cast<std::size_t>(Size)));
        break;
    // case 0x16://die character(exp)
    //     if (!ReceiveDieExp(ReceiveBuffer, bEncrypted))
    //     {
    //         //return ( FALSE);
    //     }
    //     break;
    case 0x16: // die character(exp)
        if (Size >= sizeof(PRECEIVE_EXP_EXTENDED))
        {
            ReceiveDieExpLarge(ReceiveBuffer, bEncrypted);
        }
        else
        {
            ReceiveDieExp(ReceiveBuffer, bEncrypted);
        }
        break;
    case 0x17: // die character
        ReceiveDie(ReceiveBuffer, Size);
        break;
    case 0x2A:
        AddDebugText(ReceiveBuffer, Size);
        ReceiveDurability(ReceiveBuffer);
        break;
    case 0x26:
        ReceiveStatsExtended(ReceiveBuffer);
        break;
    case 0x28:
        ReceiveDeleteInventory(ReceiveBuffer);
        break;
    case 0x29:
        // AddDebugText(ReceiveBuffer,Size);
        if (!ReceiveHelperItem(ReceiveBuffer, bEncrypted))
        {
            // return ( FALSE);
        }
        break;
    case 0x2c:
        ReceiveUseStateItem(ReceiveBuffer);
        break;
    case 0x30:
        if (!ReceiveTalk(ReceiveBuffer, bEncrypted))
        {
            // return ( FALSE);
        }
        break;
    case 0x31:
        // AddDebugText(ReceiveBuffer,Size);
        ReceiveTradeInventoryExtended(received_span);
        break;
    case 0x32:
        ReceiveBuyExtended(received_span);
        break;
    case 0x33:
        ReceiveSell(ReceiveBuffer);
        break;
    case 0x34:
        ReceiveRepair(ReceiveBuffer);
        break;
    case 0x36:
        if (!ReceiveTrade(ReceiveBuffer, bEncrypted))
        {
            // return ( FALSE);
        }
        break;
    case 0x37:
        // AddDebugText(ReceiveBuffer,Size);
        ReceiveTradeResult(ReceiveBuffer);
        break;
    case 0x38:
        // AddDebugText(ReceiveBuffer,Size);
        ReceiveTradeYourInventoryDelete(ReceiveBuffer);
        break;
    case 0x39:
        // AddDebugText(ReceiveBuffer,Size);
        ReceiveTradeYourInventoryExtended(received_span);
        break;
    case 0x3A:
        // AddDebugText(ReceiveBuffer,Size);
        ReceiveTradeMyGold(ReceiveBuffer);
        break;
    case 0x3B:
        // AddDebugText(ReceiveBuffer,Size);
        ReceiveTradeYourGold(ReceiveBuffer);
        break;
    case 0x3C:
        // AddDebugText(ReceiveBuffer,Size);
        ReceiveTradeYourResult(ReceiveBuffer);
        break;
    case 0x3D:
        // AddDebugText(ReceiveBuffer,Size);
        ReceiveTradeExit(ReceiveBuffer);
        break;
    case 0x1C:
        AddDebugText(ReceiveBuffer, Size);
        if (!ReceiveTeleport(ReceiveBuffer, bEncrypted))
        {
            // return ( FALSE);
        }
        break;
    case 0x40:
        ReceiveParty(ReceiveBuffer);
        break;
    case 0x41:
        ReceivePartyResult(ReceiveBuffer);
        break;
    case 0x42:
        ReceivePartyList(ReceiveBuffer);
        break;
    case 0x43:
        ReceivePartyLeave(ReceiveBuffer);
        break;
    case 0x44:
        ReceivePartyInfo(ReceiveBuffer);
        break;
    case 0x46:
        ReceiveSetAttribute(ReceiveBuffer);
        break;
    case 0x47:
        ReceivePartyGetItem(ReceiveBuffer);
        break;
    case 0x48:
        ReceiveDisplayEffectViewport(ReceiveBuffer);
        break;
    case 0x50:
        ReceiveGuild(ReceiveBuffer);
        break;
    case 0x51:
        ReceiveGuildResult(ReceiveBuffer);
        break;
    case 0x52:
        ReceiveGuildList(ReceiveBuffer);
        break;
    case 0x53:
        ReceiveGuildLeave(ReceiveBuffer);
        break;
    case 0x54:
        ReceiveCreateGuildInterface(ReceiveBuffer);
        break;
    case 0x55:
        ReceiveCreateGuildMasterInterface(ReceiveBuffer);
        break;
    case 0x56:
        ReceiveCreateGuildResult(ReceiveBuffer);
        break;
    case 0x65:
        ReceiveGuildIDViewport(ReceiveBuffer);
        break;
    case 0x66:
        ReceiveGuildInfo(ReceiveBuffer);
        break;
    case 0x5D:
        ReceiveDeleteGuildViewport(ReceiveBuffer);
        break;
    case 0x60:
        ReceiveDeclareWarResult(ReceiveBuffer);
        break;
    case 0x61:
        ReceiveDeclareWar(ReceiveBuffer);
        break;
    case 0x62:
        ReceiveGuildBeginWar(ReceiveBuffer);
        break;
    case 0x63:
        ReceiveGuildEndWar(ReceiveBuffer);
        break;
    case 0x64:
        ReceiveGuildWarScore(ReceiveBuffer);
        break;
    case 0xE1:
        ReceiveGuildAssign(ReceiveBuffer);
        break;
    case 0xE5:
        ReceiveGuildRelationShip(received_span);
        break;
    case 0xE6:
        ReceiveGuildRelationShipResult(received_span);
        break;
    case 0xEB:
    {
        constexpr std::size_t SubCodeOffset = 3;
        if (received_span.size() <= SubCodeOffset)
        {
            mu::log::Get("network")->warn("NET: EB packet without a subcode dropped");
            break;
        }
        switch (received_span[SubCodeOffset])
        {
        case 0x01:
            ReceiveBanUnionGuildResult(received_span);
            break;
        }
    }
    break;
    case 0x67:
        ReceiveUnionViewportNotify(ReceiveBuffer);
        break;
    case 0xE9:
        ReceiveUnionList(ReceiveBuffer);
        break;
    case 0xBC:
    {
        auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
        switch (Data->SubCode)
        {
        case 0x00:
            ReceiveGemMixResult(ReceiveBuffer);
            break;
        case 0x01:
            ReceiveGemUnMixResult(ReceiveBuffer);
            break;
        }
    }
    break;
    case 0x68:
        ReceivePreviewPort(received_span);
        break;

    case 0x71:
        ReceivePing(ReceiveBuffer);
        break;
    case 0x81:
        ReceiveStorageGold(ReceiveBuffer);
        break;
    case 0x82:
        ReceiveStorageExit(ReceiveBuffer);
        break;
    case 0x83:
        ReceiveStorageStatus(ReceiveBuffer);
        break;
    case 0x86:
        ReceiveMixExtended(received_span);
        break;
    case 0x87:
        ReceiveMixExit(ReceiveBuffer);
        break;
    case 0x8E:
    {
        auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
        switch (Data->SubCode)
        {
        case 0x01:
            ReceiveMoveMapChecksum(ReceiveBuffer);
            break;
        case 0x03:
            ReceiveRequestMoveMap(ReceiveBuffer);
            break;
        }
    }
    break;
    case 0x90:
        ReceiveMoveToDevilSquareResult(ReceiveBuffer);
        break;
    case 0x91:
        ReceiveEventZoneOpenTime(ReceiveBuffer);
        break;
    case 0x92:
        ReceiveDevilSquareCountDown(ReceiveBuffer);
        break;
    case 0x93:
        ReceiveDevilSquareRank(ReceiveBuffer);
        break;
    case 0x9A:
        ReceiveMoveToEventMatchResult(ReceiveBuffer);
        break;
    case 0x9B:
        ReceiveMatchGameCommand(ReceiveBuffer);
        break;
    case 0x94:
        ReceiveEventChipInfomation(ReceiveBuffer);
        break;
    case 0x95:
        ReceiveEventChip(ReceiveBuffer);
        break;
    case 0x96:
        ReceiveMutoNumber(ReceiveBuffer);
        break;
    case 0x99:
        ReceiveServerImmigration(ReceiveBuffer);
        break;
    case 0x9D:
        ReceiveScratchResult(ReceiveBuffer);
        break;
    case 0x9E:
        ReceivePlaySoundEffect(ReceiveBuffer);
        break;
    case 0x9F:
        ReceiveEventCount(ReceiveBuffer);
        break;
    case 0xA0:
        ReceiveQuestHistory(ReceiveBuffer);
        break;
    case 0xA1:
        ReceiveQuestState(ReceiveBuffer);
        break;
    case 0xA2:
        ReceiveQuestResult(ReceiveBuffer);
        break;
    case 0xA3:
        ReceiveQuestPrize(ReceiveBuffer);
        break;
    case 0xA4:
        ReceiveQuestMonKillInfo(ReceiveBuffer);
        break;
    case 0xF5:
    {
        // Messages of OpenMU for the open source client, so an unknown sub code is no error.
        const auto subcode = bIsC1C3 ? ReceiveBuffer[3] : ReceiveBuffer[4];
        if (subcode == 0x01)
        {
            // The chat commands which are available to this player.
            GameLogic::Commands::Catalog().AddFromPacket(ReceiveBuffer, Size);
        }
        else if (subcode == 0x09)
        {
            // The warp list of the server, which replaces the one of the data files until the next connection.
            if (const auto warps = GameLogic::Warps::ReadServerWarpList(ReceiveBuffer, Size))
            {
                SEASON3B::CMoveCommandData::GetInstance()->ApplyServerWarpList(*warps);
            }
            else
            {
                g_ConsoleDebug->Write(MCD_RECEIVE, L"Recv [0xF5][0x09] (too short: %d bytes)", Size);
            }
        }
        else if (subcode == 0x0B)
        {
            // The minimum master level and resets of the warps of the server's list, right after it.
            if (const auto requirements = GameLogic::Warps::ReadServerWarpRequirements(ReceiveBuffer, Size))
            {
                SEASON3B::CMoveCommandData::GetInstance()->ApplyServerWarpRequirements(*requirements);
            }
            else
            {
                g_ConsoleDebug->Write(MCD_RECEIVE, L"Recv [0xF5][0x0B] (too short: %d bytes)", Size);
            }
        }
        else if (subcode == 0x0D && bIsC1C3 && Size >= 8)
        {
            // The answer to a round trip request of the ping: the token the request carried.
            const uint32_t token = ReceiveBuffer[4] | (ReceiveBuffer[5] << 8) | (ReceiveBuffer[6] << 16) |
                                   (static_cast<uint32_t>(ReceiveBuffer[7]) << 24);
            Network::Ping().Answered(token, Network::RoundTripMeter::Clock::now());
        }
        else
        {
            g_ConsoleDebug->Write(MCD_RECEIVE, L"Recv [0xF5][0x%02x] (unknown)", subcode);
        }
    }
    break;
    case 0xF6:
    {
        BYTE bySubcode;

        if (bIsC1C3)
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
            bySubcode = Data->SubCode;
        }
        else
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
            bySubcode = Data->SubCode;
        }

        switch (bySubcode)
        {
#ifdef ASG_ADD_TIME_LIMIT_QUEST
        case 0x00:
            ReceiveQuestLimitResult(ReceiveBuffer);
            break;
#endif // ASG_ADD_TIME_LIMIT_QUEST
        case 0x03:
            ReceiveQuestByEtcEPList(ReceiveBuffer);
            break;
#ifdef ASG_ADD_TIME_LIMIT_QUEST
        case 0x04:
            ReceiveQuestByItemUseEP(ReceiveBuffer);
#endif // ASG_ADD_TIME_LIMIT_QUEST
        case 0x0A:
            ReceiveQuestByNPCEPList(ReceiveBuffer);
            break;
        case 0x0B:
            ReceiveQuestQSSelSentence(ReceiveBuffer);
            break;
        case 0x0C:
            ReceiveQuestQSRequestReward(ReceiveBuffer);
            break;
        case 0x0D:
            ReceiveQuestCompleteResult(ReceiveBuffer);
            break;
        case 0x0F:
            ReceiveQuestGiveUp(ReceiveBuffer);
            break;
        case 0x1A:
            ReceiveProgressQuestList(ReceiveBuffer);
            break;
        case 0x1B:
            ReceiveProgressQuestRequestReward(ReceiveBuffer);
            break;
        case 0x20:
            ReceiveProgressQuestListReady(ReceiveBuffer);
            break;
        }
    }
    break;
#ifdef ASG_ADD_GENS_SYSTEM
    case 0xF8:
    {
        BYTE bySubcode;

        if (bIsC1C3)
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
            bySubcode = Data->SubCode;
        }
        else
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
            bySubcode = Data->SubCode;
        }

        switch (bySubcode)
        {
        case 0x02:
            ReceiveGensJoining(ReceiveBuffer);
            break;
        case 0x04:
            ReceiveGensSecession(ReceiveBuffer);
            break;
        case 0x07:
            ReceivePlayerGensInfluence(ReceiveBuffer);
            break;
        case 0x05:
            ReceiveOtherPlayerGensInfluenceViewport(ReceiveBuffer);
            break;
#ifdef PBG_ADD_GENSRANKING
        case 0x0A:
            ReceiveReward(ReceiveBuffer);
            break;
#endif // PBG_ADD_GENSRANKING
        }
    }
    break;
#endif // ASG_ADD_GENS_SYSTEM
    case 0xF9:
    {
        auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
        switch (Data->SubCode)
        {
        case 0x01:
            ReceiveNPCDlgUIStart(ReceiveBuffer);
            break;
        }
    }
    break;

    case 0xA7:
        ReceivePetCommand(ReceiveBuffer);
        break;
    case 0xA8:
        ReceivePetAttack(ReceiveBuffer);
        break;
    case 0xA9:
        ReceivePetInfo(ReceiveBuffer);
        break;

    case 0xAA:
    {
        auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
        switch (Data->SubCode)
        {
        case 0x01:
            ReceiveDuelStart(ReceiveBuffer);
            break;
        case 0x02:
            ReceiveDuelRequest(ReceiveBuffer);
            break;
        case 0x03:
            ReceiveDuelEnd(ReceiveBuffer);
            break;
        case 0x04:
            ReceiveDuelScore(ReceiveBuffer);
            break;
        case 0x05:
            ReceiveDuelHP(ReceiveBuffer);
            break;
        case 0x06:
            ReceiveDuelChannelList(ReceiveBuffer);
            break;
        case 0x07:
            ReceiveDuelWatchRequestReply(ReceiveBuffer);
            break;
        case 0x08:
            ReceiveDuelWatcherJoin(ReceiveBuffer);
            break;
        case 0x09:
            ReceiveDuelWatchEnd(ReceiveBuffer);
            break;
        case 0x0A:
            ReceiveDuelWatcherQuit(ReceiveBuffer);
            break;
        case 0x0B:
            ReceiveDuelWatcherList(ReceiveBuffer);
            break;
        case 0x0C:
            ReceiveDuelResult(ReceiveBuffer);
            break;
        case 0x0D:
            ReceiveDuelRound(ReceiveBuffer);
            break;
        }
    }
    break;
    case 0xF7:
    {
        auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
        switch (Data->SubCode)
        {
        case 0x02:
            ReceiveEnterEmpireGuardianEvent(ReceiveBuffer);
            break;

        case 0x04:
            ReceiveRemainTickEmpireGuardian(ReceiveBuffer);
            break;

        case 0x06:
            ReceiveResultEmpireGuardian(ReceiveBuffer);
            break;
        }
    }
    break;
    case 0x3F:
    {
        int subcode;
        if (bIsC1C3)
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        else
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        switch (subcode)
        {
        case 0x00:
            ReceiveCreateShopTitleViewport(ReceiveBuffer);
            break;
        case 0x01:
            ReceiveSetPriceResult(ReceiveBuffer);
            break;
        case 0x02:
            ReceiveCreatePersonalShop(ReceiveBuffer);
            break;
        case 0x03:
            ReceiveDestroyPersonalShop(ReceiveBuffer);
            break;
        case 0x05:
            ReceivePersonalShopItemList(received_span);
            break;
        case 0x06:
            ReceivePurchaseItem(received_span);
            break;
        case 0x08:
            NotifySoldItem(ReceiveBuffer);
            break;
        case 0x0A:
            ReceivePersonalShopPriceTypes(received_span);
            break;
        case 0x10:
            ReceiveShopTitleChange(ReceiveBuffer);
            break;
        case 0x12:
            NotifyClosePersonalShop(ReceiveBuffer);
            break;
        case 0x13:
            ReceiveRefreshItemList(received_span);
            break;
        }
    }
    break;
    case 0xAF:
    {
        auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
        switch (Data->SubCode)
        {
        case 0x01:
            ReceiveMoveToEventMatchResult2(ReceiveBuffer);
            break;
        }
    }
    break;
    case 0xB1:
    {
        int subcode;
        if (bIsC1C3)
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        else
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        switch (subcode)
        {
        case 0x00:
            ReceiveChangeMapServerInfo(ReceiveBuffer);
            break;

        case 0x01:
            ReceiveChangeMapServerResult(ReceiveBuffer);
            break;
        }
    }
    break;
    case 0xB2:
    {
        int subcode;
        if (bIsC1C3)
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        else
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        switch (subcode)
        {
        case 0x00:
            ReceiveBCStatus(ReceiveBuffer);
            break;
        case 0x01:
            ReceiveBCReg(ReceiveBuffer);
            break;
        case 0x02:
            ReceiveBCGiveUp(ReceiveBuffer);
            break;
        case 0x03:
            ReceiveBCRegInfo(ReceiveBuffer);
            break;
        case 0x04:
            ReceiveBCRegMark(ReceiveBuffer);
            break;
        case 0x05:
            ReceiveBCNPCBuy(ReceiveBuffer);
            break;
        case 0x06:
            ReceiveBCNPCRepair(ReceiveBuffer);
            break;
        case 0x07:
            ReceiveBCNPCUpgrade(ReceiveBuffer);
            break;
        case 0x08:
            ReceiveBCGetTaxInfo(ReceiveBuffer);
            break;
        case 0x09:
            ReceiveBCChangeTaxRate(ReceiveBuffer);
            break;
        case 0x10:
            ReceiveBCWithdraw(ReceiveBuffer);
            break;
        case 0x1A:
            ReceiveTaxInfo(ReceiveBuffer);
            break;
        case 0x1F:
            ReceiveHuntZoneEnter(ReceiveBuffer);
            break;

        case 0x11:
            ReceiveGateState(ReceiveBuffer);
            break;

        case 0x12:
            ReceiveGateOperator(ReceiveBuffer);
            break;

        case 0x13:
            ReceiveGateCurrentState(ReceiveBuffer);
            break;

        case 0x14:
            ReceiveCrownSwitchState(ReceiveBuffer);
            break;

        case 0x15:
            ReceiveCrownRegist(ReceiveBuffer);
            break;

        case 0x16:
            ReceiveCrownState(ReceiveBuffer);
            break;

        case 0x17:
            ReceiveBattleCastleStart(ReceiveBuffer);
            break;

        case 0x18:
            ReceiveBattleCastleProcess(ReceiveBuffer);
            break;

        case 0x19:
            ReceiveBattleCastleRegiment(ReceiveBuffer);
            break;

        case 0x20:
            ReceiveBattleCasleSwitchInfo(ReceiveBuffer);
            break;

        case 0x1B:
            ReceiveMapInfoResult(ReceiveBuffer);
            break;

        case 0x1D:
            ReceiveGuildCommand(ReceiveBuffer);
            break;

        case 0x1E:
            ReceiveMatchTimer(ReceiveBuffer);
            break;
        }
    }
    break;

    case 0xB3:
        ReceiveBCNPCList(ReceiveBuffer, Size);
        break;
    case 0xB4:
        ReceiveBCDeclareGuildList(ReceiveBuffer);
        break;
    case 0xB5:
        ReceiveBCGuildList(ReceiveBuffer);
        break;
    case 0xB6:
        ReceiveGuildMemberLocation(ReceiveBuffer);
        break;
    case 0xBB:
        ReceiveGuildNpcLocation(ReceiveBuffer);
        break;
    case 0xB7:
    {
        int subcode;
        if (bIsC1C3)
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        else
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        switch (subcode)
        {
        case 0x00:
            ReceiveCatapultState(ReceiveBuffer);
            break;

        case 0x01:
            ReceiveCatapultFire(ReceiveBuffer);
            break;

        case 0x02:
            ReceiveCatapultFireToMe(ReceiveBuffer);
            break;

        case 0x03:
            //                ReceiveDamageFrmeCatapult ( ReceiveBuffer );
            break;
        }
    }
    break;

    case 0xB8:
    {
        int subcode;
        if (bIsC1C3)
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        else
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        switch (subcode)
        {
        case 0x01:
            ReceiveKillCount(ReceiveBuffer);
            break;

        case 0x02:
            break;
        }
    }
    break;
    case 0xB9:
    {
        int subcode;
        if (bIsC1C3)
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        else
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        switch (subcode)
        {
        case 0x01:
            ReceiveBuildTime(ReceiveBuffer);
            break;

        case 0x02:
            ReceiveCastleGuildMark(ReceiveBuffer);
            break;

        case 0x03:
            ReceiveCastleHuntZoneInfo(ReceiveBuffer);
            break;

        case 0x05:
            ReceiveCastleHuntZoneResult(ReceiveBuffer);
            break;
        }
    }
    break;

    case 0xBA:
        ReceiveSkillCount(ReceiveBuffer);
        break;
    case 0xBD:
    {
        int subcode;
        if (bIsC1C3)
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        else
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        switch (subcode)
        {
        case 0x00:
            ReceiveCrywolfInfo(ReceiveBuffer);
            break;
        case 0x02:
            ReceiveCrywolStateAltarfInfo(ReceiveBuffer);
            break;
        case 0x03:
            ReceiveCrywolfAltarContract(ReceiveBuffer);
            break;
        case 0x04:
            ReceiveCrywolfLifeTime(ReceiveBuffer);
            break;
        case 0x0C:
            ReceiveCrywolfTankerHit(ReceiveBuffer);
            break;
        case 0x05:
            ReceiveCrywolfBossMonsterInfo(ReceiveBuffer);
            break;
        case 0x07:
            ReceiveCrywolfPersonalRank(ReceiveBuffer);
            break;
        case 0x09:
            ReceiveCrywolfBenefitPlusChaosRate(ReceiveBuffer);
            break;
        case 0x08:
            ReceiveCrywolfHeroList(ReceiveBuffer);
            break;
        }
        break;
    }
    case 0xC0:
        ReceiveFriendList(ReceiveBuffer);
        break;
    case 0xC1:
        ReceiveAddFriendResult(ReceiveBuffer);
        break;
    case 0xC2:
        ReceiveRequestAcceptAddFriend(ReceiveBuffer);
        break;
    case 0xC3:
        ReceiveDeleteFriendResult(ReceiveBuffer);
        break;
    case 0xC4:
        ReceiveFriendStateChange(ReceiveBuffer);
        break;
    case 0xC5:
        ReceiveLetterSendResult(ReceiveBuffer);
        break;
    case 0xC6:
        ReceiveLetter(ReceiveBuffer);
        break;
    case 0xC7:
        ReceiveLetterText(received_span);
        break;
    case 0xC8:
        ReceiveLetterDeleteResult(ReceiveBuffer);
        break;
    case 0xCA:
        ReceiveCreateChatRoomResult(ReceiveBuffer);
        break;
    case 0xCB:
        ReceiveChatRoomInviteResult(ReceiveBuffer);
        break;
    case 0x2D:
        ReceiveBuffState(ReceiveBuffer);
        break;
    case 0xD1:
    {
        int subcode;
        if (bIsC1C3)
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        else
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        switch (subcode)
        {
        case 0x00:
            ReceiveKanturu3rdStateInfo(ReceiveBuffer);
            break;
        case 0x01:
            ReceiveKanturu3rdEnterBossMap(ReceiveBuffer);
            break;
        case 0x02:
            ReceiveKanturu3rdCurrentState(ReceiveBuffer);
            break;
        case 0x03:
            ReceiveKanturu3rdState(ReceiveBuffer);
            break;
        case 0x04:
            ReceiveKanturu3rdResult(ReceiveBuffer);
            break;
        case 0x05:
            ReceiveKanturu3rdTimer(ReceiveBuffer);
            break;
        case 0x06:
            RecevieKanturu3rdMayaSKill(ReceiveBuffer);
            break;
        case 0x07:
            RecevieKanturu3rdLeftUserandMonsterCount(ReceiveBuffer);
            break;
        case 0x10:
            ReceiveRaklionStateInfo(ReceiveBuffer);
            break;
        case 0x11:
            ReceiveRaklionCurrentState(ReceiveBuffer);
            break;
        case 0x12:
            RecevieRaklionStateChange(ReceiveBuffer);
            break;
        case 0x13:
            RecevieRaklionBattleResult(ReceiveBuffer);
            break;
        case 0x14:
            RecevieRaklionWideAreaAttack(ReceiveBuffer);
            break;
        case 0x15:
            RecevieRaklionUserMonsterCount(ReceiveBuffer);
            break;
        }
        break;
    }
    case 0xBF:
    {
        int subcode;
        if (bIsC1C3)
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        else
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
            subcode = Data->SubCode;
        }

        switch (subcode)
        {
        case 0x00:
            ReceiveCursedTempleEnterResult(ReceiveBuffer);
            break;
        case 0x01:
            ReceiveCursedTempleInfo(ReceiveBuffer);
            break;
        case 0x02:
            ReceiveCursedTempMagicResult(ReceiveBuffer);
            break;
        case 0x03:
            ReceiveCursedTempleEnterInfo(ReceiveBuffer);
            break;
        case 0x04:
            ReceiveCursedTempleGameResult(received_span);
            break;
        case 0x06:
            ReceiveCursedTempSkillPoint(ReceiveBuffer);
            break;
        case 0x07:
            ReceiveCursedTempSkillEnd(ReceiveBuffer);
            break;
        case 0x08:
            ReceiveCursedTempleHolyItemRelics(ReceiveBuffer);
            break;
        case 0x09:
            ReceiveCursedTempleState(ReceiveBuffer);
            break;
        case 0x0a:
            ReceiveChainMagic(ReceiveBuffer);
            break;
        case 0x0B:
            ReceiveRegistedLuckyCoin(ReceiveBuffer);
            break;
        case 0x0C:
            ReceiveRegistLuckyCoin(ReceiveBuffer);
            break;
        case 0x0D:
            ReceiveRequestExChangeLuckyCoin(ReceiveBuffer);
            break;
        case 0x0E:
            ReceiveEnterDoppelGangerEvent(ReceiveBuffer);
            break;
        case 0x0F:
            ReceiveDoppelGangerMonsterPosition(ReceiveBuffer);
            break;
        case 0x10:
            ReceiveDoppelGangerState(ReceiveBuffer);
            break;
        case 0x11:
            ReceiveDoppelGangerIcewalkerState(ReceiveBuffer);
            break;
        case 0x12:
            ReceiveDoppelGangerTimePartyState(ReceiveBuffer);
            break;
        case 0x13:
            ReceiveDoppelGangerResult(ReceiveBuffer);
            break;
        case 0x14:
            ReceiveDoppelGangerMonsterGoal(ReceiveBuffer);
            break;
#ifdef PBG_ADD_SECRETBUFF
        case 0x15:
            ReceiveFatigueTime(ReceiveBuffer);
            break;
#endif // PBG_ADD_SECRETBUFF
#ifdef LJH_ADD_SYSTEM_OF_EQUIPPING_ITEM_FROM_INVENTORY
        case 0x20:
            ReceiveEquippingInventoryItem(ReceiveBuffer);
            break;
#endif // LJH_ADD_SYSTEM_OF_EQUIPPING_ITEM_FROM_INVENTORY
        case 0x51:
            ReceiveMuHelperStatusUpdate(received_span);
            break;
        }
    }
    break;
    case 0xDE:
    {
        int subcode = 0;

        if (bIsC1C3)
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE)ReceiveBuffer;
            subcode = Data->SubCode;
        }
        else
        {
            auto Data = (LPPHEADER_DEFAULT_SUBCODE_WORD)ReceiveBuffer;
            subcode = Data->SubCode;
        }

        switch (subcode)
        {
        case 0x00:
            ReceiveCharacterCard_New(ReceiveBuffer);
            break;
        }
    }
    break;

#ifdef KJH_PBG_ADD_INGAMESHOP_SYSTEM
    case 0xD2:
    {
        auto* Data = (PBMSG_HEADER2*)ReceiveBuffer;
        switch (Data->m_bySubCode)
        {
        case 0x01:
            ReceiveIGS_CashPoint(ReceiveBuffer);
            break;
        case 0x02:
            ReceiveIGS_ShopOpenResult(ReceiveBuffer);
            break;
        case 0x03:
            ReceiveIGS_BuyItem(ReceiveBuffer);
            break;
        case 0x04:
            ReceiveIGS_SendItemGift(ReceiveBuffer);
            break;
        case 0x06:
            ReceiveIGS_StorageItemListCount(ReceiveBuffer);
            break;
        case 0x07:
            ReceiveIGS_SendCashGift(ReceiveBuffer);
            break;
        case 0x08:
            ReceiveIGS_PossibleBuy(ReceiveBuffer);
            break;
        case 0x09:
            ReceiveIGS_LeftCountItem(ReceiveBuffer);
            break;
        case 0x0B:
            ReceiveIGS_UseStorageItem(ReceiveBuffer);
            break;
        case 0x0C:
            ReceiveIGS_UpdateScript(ReceiveBuffer);
            break;
        case 0x0D:
            ReceiveIGS_StorageItemList(ReceiveBuffer);
            break;
        case 0x0E:
            ReceiveIGS_StorageGiftItemList(ReceiveBuffer);
            break;
        case 0x13:
            ReceiveIGS_EventItemlistCnt(ReceiveBuffer);
            break;
        case 0x14:
            ReceiveIGS_EventItemlist(ReceiveBuffer);
            break;
        case 0x15:
            ReceiveIGS_UpdateBanner(ReceiveBuffer);
            break;
#ifdef KJH_ADD_PERIOD_ITEM_SYSTEM
        case 0x11:
            ReceivePeriodItemListCount(ReceiveBuffer);
            break;
        case 0x12:
            ReceivePeriodItemList(ReceiveBuffer);
            break;
#endif // KJH_ADD_PERIOD_ITEM_SYSTEM
        }
    }
    break;

#endif // KJH_PBG_ADD_INGAMESHOP_SYSTEM
    case 0x4A:
        ReceiveStraightAttack(ReceiveBuffer, Size, bEncrypted);
        break;
    case 0x4B:
        ReceiveDarkside(ReceiveBuffer);
        break;
    case 0xAE:
        // Received mu helper config from server
        ReceiveMuHelperConfigurationData(received_span);
        break;
    default:
        break;
    }

    // return ( TRUE);
}

void ProcessPacketCallback(const PacketInfo* Packet)
{
    if (Packet->Event != Network::ConnectionEvent::None)
    {
        Connection::ApplyQueuedEvent(Packet->ConnectionHandle, Packet->Event);
        return;
    }

    // By the id, not the live handle: what a server sent right before it closed the
    // connection (e.g. why it closed it) still counts.
    if (SocketClient == nullptr || Packet->ConnectionHandle != SocketClient->GetId())
    {
        return;
    }

    try
    {
        SuppressOptionalPresentation = Packet->SuppressOptionalPresentation;
        ProcessPacket(Packet->ReceiveBuffer.get(), Packet->Size);
    }
    catch (const std::exception& exception)
    {
        mu::log::Get("network")->error("NET: Packet processing failed, handle={}, bytes={}: {}",
                                       Packet->ConnectionHandle, Packet->Size, exception.what());
    }
    catch (...)
    {
        mu::log::Get("network")->error("NET: Packet processing failed, handle={}, bytes={}: unknown exception",
                                       Packet->ConnectionHandle, Packet->Size);
    }
}

static void HandleIncomingPacket(int32_t Handle, const BYTE* ReceiveBuffer, int32_t Size)
{
    auto Packet = std::make_unique<PacketInfo>();
    Packet->ReceiveBuffer = std::make_unique<BYTE[]>(Size);
    std::copy(ReceiveBuffer, ReceiveBuffer + Size, Packet->ReceiveBuffer.get());
    Packet->ConnectionHandle = Handle;
    Packet->Size = Size;

    // Hand the packet to the main thread for processing. The main loop drains
    // this queue every frame and calls ProcessPacketCallback. Replaces the old
    // PostMessage(WM_RECEIVE_BUFFER) round-trip through the Win32 message queue.
    Network::IncomingPacketQueue::Instance().Push(std::move(Packet));
}

bool CheckExceptionBuff(eBuffState buff, OBJECT* o, bool iserase)
{
    if (iserase)
    {
        switch (buff)
        {
        case eBuff_SoulPotion:
        {
            if (o->Type >= MODEL_CRYWOLF_ALTAR1 && o->Type <= MODEL_CRYWOLF_ALTAR5)
            {
                g_CharacterUnRegisterBuff(o, eBuff_CrywolfAltarEnable);
                return false;
            }
        }
        break;

        case eBuff_RemovalMagic:
        {
            std::list<eBuffState> bufflist;

            // debuff
            bufflist.push_back(eDeBuff_Poison);
            bufflist.push_back(eDeBuff_Freeze);
            bufflist.push_back(eDeBuff_Harden);
            bufflist.push_back(eDeBuff_Defense);
            bufflist.push_back(eDeBuff_Stun);
            bufflist.push_back(eDeBuff_Sleep);
            bufflist.push_back(eDeBuff_BlowOfDestruction);

            // buff
            bufflist.push_back(eBuff_Life);
            bufflist.push_back(eBuff_Attack);
            bufflist.push_back(eBuff_Defense);
            bufflist.push_back(eBuff_AddAG);
            bufflist.push_back(eBuff_Cloaking);
            bufflist.push_back(eBuff_AddSkill);
            bufflist.push_back(eBuff_WizDefense);
            bufflist.push_back(eBuff_AddCriticalDamage);
            bufflist.push_back(eBuff_CrywolfAltarOccufied);

            g_CharacterUnRegisterBuffList(o, bufflist);
        }
        break;
        default:
            break;
        }

        return true;
    }

    switch (buff)
    {
    case eBuff_CastleRegimentAttack3:
    {
        g_CharacterUnRegisterBuff(o, eBuff_CastleRegimentDefense);
    }
    break;
    case eBuff_SoulPotion:
    {
        if (o->Type >= MODEL_CRYWOLF_ALTAR1 && o->Type <= MODEL_CRYWOLF_ALTAR5)
        {
            g_CharacterRegisterBuff(o, eBuff_CrywolfAltarEnable);
            return false;
        }
    }
    break;
    case eBuff_CastleGateIsOpen:
    {
        if (o->Type >= MODEL_CRYWOLF_ALTAR1 && o->Type <= MODEL_CRYWOLF_ALTAR5)
        {
            g_CharacterRegisterBuff(o, eBuff_CrywolfAltarDisable);
            return false;
        }
    }
    break;
    case eBuff_CastleRegimentDefense:
    {
        if (o->Type >= MODEL_CRYWOLF_ALTAR1 && o->Type <= MODEL_CRYWOLF_ALTAR5)
        {
            g_CharacterRegisterBuff(o, eBuff_CrywolfAltarContracted);
            return false;
        }
        else
        {
            g_TokenCharacterBuff(o, eBuff_CastleRegimentDefense);
            return false;
        }
    }
    break;
    case eBuff_CastleRegimentAttack1:
    {
        if (o->Type >= MODEL_CRYWOLF_ALTAR1 && o->Type <= MODEL_CRYWOLF_ALTAR5)
        {
            g_CharacterRegisterBuff(o, eBuff_CrywolfAltarAttempt);
            return false;
        }
        else if (g_isCharacterBuff(o, eBuff_CastleRegimentDefense))
        {
            g_CharacterUnRegisterBuff(o, eBuff_CastleRegimentDefense);
        }
    }
    break;
    case eBuff_RemovalMagic:
    {
        if (o->Type >= MODEL_CRYWOLF_ALTAR1 && o->Type <= MODEL_CRYWOLF_ALTAR5)
        {
            g_CharacterRegisterBuff(o, eBuff_CrywolfAltarOccufied);
            return false;
        }
    }
    break;
    case eBuff_CastleRegimentAttack2:
    {
        if (g_isCharacterBuff(o, eBuff_CastleRegimentDefense))
            g_CharacterUnRegisterBuff(o, eBuff_CastleRegimentDefense);
    }
    break;
    default:
        break;
    }
    return true;
}

void InsertBuffLogicalEffect(eBuffState buff, OBJECT* o)
{
    if (o && o == &Hero->Object)
    {
        switch (buff)
        {
        case eBuff_Hellowin1:
        case eBuff_Hellowin2:
        case eBuff_Hellowin3:
        case eBuff_Hellowin4:
        case eBuff_Hellowin5:
        {
            if (buff == eBuff_Hellowin2)
            {
                CharacterMachine->CalculateDamage();
            }
            if (buff == eBuff_Hellowin3)
            {
                CharacterMachine->CalculateDefense();
            }
        }
        break;
        case eBuff_EliteScroll1:
        case eBuff_EliteScroll2:
        case eBuff_EliteScroll3:
        case eBuff_EliteScroll4:
        case eBuff_EliteScroll5:
        case eBuff_EliteScroll6:
        case eBuff_Scroll_Battle:
        case eBuff_Scroll_Strengthen:
        case eBuff_Scroll_Healing:
        {
            if (buff == eBuff_EliteScroll2)
            {
                CharacterMachine->CalculateDefense();
            }
            else if (buff == eBuff_EliteScroll3)
            {
                CharacterMachine->CalculateDamage();
            }
            else if (buff == eBuff_EliteScroll4)
            {
                CharacterMachine->CalculateMagicDamage();
            }
        }
        break;
        case eBuff_SecretPotion1:
        case eBuff_SecretPotion2:
        case eBuff_SecretPotion3:
        case eBuff_SecretPotion4:
        case eBuff_SecretPotion5:
        {
            CharacterMachine->CalculateAll();
        }
        break;
        case eBuff_CherryBlossom_Liguor:
        case eBuff_CherryBlossom_RiceCake:
        case eBuff_CherryBlossom_Petal:
        {
            if (buff == eBuff_CherryBlossom_Petal)
            {
                CharacterMachine->CalculateDamage();
            }
        }
        break;
        case eBuff_SwellOfMagicPower:
        {
            if (buff == eBuff_SwellOfMagicPower)
            {
                CharacterMachine->CalculateMagicDamage();
            }
        }
        break;
        case eBuff_BlessingOfXmax:
        case eBuff_CureOfSanta:
        case eBuff_SafeGuardOfSanta:
        case eBuff_StrengthOfSanta:
        case eBuff_DefenseOfSanta:
        case eBuff_QuickOfSanta:
        case eBuff_LuckOfSanta:
        {
            wchar_t _Temp[64] = {
                0,
            };

            if (buff == eBuff_BlessingOfXmax)
            {
                UI::Chat::PostSystem(I18N::Game::TheAttackAndDefensePowerHaveIncreased,
                                         mu::ui::window::TYPE_SYSTEM_MESSAGE);
                CharacterMachine->CalculateDamage();
                CharacterMachine->CalculateDefense();
            }
            else if (buff == eBuff_StrengthOfSanta)
            {
                mu_swprintf(_Temp, I18N::Game::AttackPowerHasIncreasedOfD, 30);
                UI::Chat::PostSystem(_Temp, mu::ui::window::TYPE_SYSTEM_MESSAGE);

                CharacterMachine->CalculateDamage();
            }
            else if (buff == eBuff_DefenseOfSanta)
            {
                mu_swprintf(_Temp, I18N::Game::DefenseHasIncreasedOfD, 100);
                UI::Chat::PostSystem(_Temp, mu::ui::window::TYPE_SYSTEM_MESSAGE);

                CharacterMachine->CalculateDefense();
            }
            else if (buff == eBuff_QuickOfSanta)
            {
                mu_swprintf(_Temp, I18N::Game::AttackSpeedHasIncreasedOfD, 15);
                UI::Chat::PostSystem(_Temp, mu::ui::window::TYPE_SYSTEM_MESSAGE);
            }
            else if (buff == eBuff_LuckOfSanta)
            {
                mu_swprintf(_Temp, I18N::Game::AGRecoverySpeedHasIncreasedOfD, 10);
                UI::Chat::PostSystem(_Temp, mu::ui::window::TYPE_SYSTEM_MESSAGE);
            }
            else if (buff == eBuff_CureOfSanta)
            {
                mu_swprintf(_Temp, I18N::Game::MaximumLifeHasBeenIncreasedOfD, 500);
                UI::Chat::PostSystem(_Temp, mu::ui::window::TYPE_SYSTEM_MESSAGE);
            }
            else if (buff == eBuff_SafeGuardOfSanta)
            {
                mu_swprintf(_Temp, I18N::Game::MaximumManaHasIncreasedOfD, 500);
                UI::Chat::PostSystem(_Temp, mu::ui::window::TYPE_SYSTEM_MESSAGE);
            }
        }
        break;
        case eBuff_DuelWatch:
        {
            UI::Windows::HideAll();
            UI::Windows::Hide(mu::ui::window::INTERFACE_MAINFRAME);
            UI::Windows::Hide(mu::ui::window::INTERFACE_BUFF_WINDOW);
            UI::Windows::Show(mu::ui::window::INTERFACE_DUELWATCH_MAINFRAME);
            UI::Windows::Show(mu::ui::window::INTERFACE_DUELWATCH_USERLIST);
        }
        break;
        default:
            break;
        }
    }
}

void ClearBuffLogicalEffect(eBuffState buff, OBJECT* o)
{
    if (o && o == &Hero->Object)
    {
        switch (buff)
        {
        case eBuff_Hellowin1:
        case eBuff_Hellowin2:
        case eBuff_Hellowin3:
        case eBuff_Hellowin4:
        case eBuff_Hellowin5:
        {
            if (buff == eBuff_Hellowin2)
            {
                int iBaseClass = gCharacterManager.GetBaseClass(Hero->Class);

                if (iBaseClass == CLASS_WIZARD || iBaseClass == CLASS_DARK || iBaseClass == CLASS_SUMMONER)
                {
                    CharacterMachine->CalculateMagicDamage();
                }
                else
                {
                    CharacterMachine->CalculateDamage();
                }
            }
            else if (buff == eBuff_Hellowin3)
            {
                CharacterMachine->CalculateDefense();
            }
        }
        break;
        case eBuff_EliteScroll1:
        case eBuff_EliteScroll2:
        case eBuff_EliteScroll3:
        case eBuff_EliteScroll4:
        case eBuff_EliteScroll5:
        case eBuff_EliteScroll6:
        case eBuff_Scroll_Battle:
        case eBuff_Scroll_Strengthen:
        case eBuff_Scroll_Healing:
        {
            if (buff == eBuff_EliteScroll2)
            {
                CharacterMachine->CalculateDefense();
            }
            else if (buff == eBuff_EliteScroll3)
            {
                CharacterMachine->CalculateDamage();
            }
            else if (buff == eBuff_EliteScroll4)
            {
                CharacterMachine->CalculateMagicDamage();
            }
        }
        break;
        case eBuff_SecretPotion1:
        case eBuff_SecretPotion2:
        case eBuff_SecretPotion3:
        case eBuff_SecretPotion4:
        case eBuff_SecretPotion5:
        {
            CharacterMachine->CalculateAll();
        }
        break;
        case eBuff_CherryBlossom_Liguor:
        case eBuff_CherryBlossom_RiceCake:
        case eBuff_CherryBlossom_Petal:
        {
            if (buff == eBuff_CherryBlossom_Petal)
            {
                CharacterMachine->CalculateDamage();
            }
        }
        break;
        case eBuff_SwellOfMagicPower:
        {
            CharacterMachine->CalculateMagicDamage();
        }
        break;
        case eBuff_BlessingOfXmax:
        case eBuff_CureOfSanta:
        case eBuff_SafeGuardOfSanta:
        case eBuff_StrengthOfSanta:
        case eBuff_DefenseOfSanta:
        case eBuff_QuickOfSanta:
        case eBuff_LuckOfSanta:
        {
            if (buff == eBuff_BlessingOfXmax)
            {
                CharacterMachine->CalculateDamage();
                CharacterMachine->CalculateDefense();
            }
            else if (buff == eBuff_StrengthOfSanta)
            {
                CharacterMachine->CalculateDamage();
            }
            else if (buff == eBuff_DefenseOfSanta)
            {
                CharacterMachine->CalculateDefense();
            }
        }
        break;
        case eBuff_DuelWatch:
        {
            UI::Windows::Hide(mu::ui::window::INTERFACE_DUELWATCH_MAINFRAME);
            UI::Windows::Hide(mu::ui::window::INTERFACE_DUELWATCH_USERLIST);
            UI::Windows::Show(mu::ui::window::INTERFACE_MAINFRAME);
            UI::Windows::Show(mu::ui::window::INTERFACE_BUFF_WINDOW);
        }
        break;
        default:
            break;
        }
    }
}

// The light of a version of Increase Health or Increase Block (Buffs.json families) is its base buff's.
static eBuffState PartyBuffLight(eBuffState buff)
{
    if (GameLogic::Buffs::IsIncreaseHealth(buff))
    {
        return eBuff_Hp_up_Ourforces;
    }
    if (GameLogic::Buffs::IsIncreaseBlock(buff))
    {
        return eBuff_Def_up_Ourforces;
    }
    return buff;
}

void InsertBuffPhysicalEffect(eBuffState buff, OBJECT* o)
{
    switch (PartyBuffLight(buff))
    {
    case eBuff_CursedTempleProdection:
    {
        if (o->Type == MODEL_PLAYER)
        {
            DeleteEffect(MODEL_CURSEDTEMPLE_PRODECTION_SKILL, o);
            DeleteEffect(MODEL_SHIELD_CRASH, o);
            DeleteEffect(BITMAP_SHOCK_WAVE, o);
            vec3_t Light;
            Vector(0.3f, 0.3f, 0.8f, Light);
            CreateEffect(MODEL_CURSEDTEMPLE_PRODECTION_SKILL, o->Position, o->Angle, Light, 0, o);
            CreateEffect(MODEL_SHIELD_CRASH, o->Position, o->Angle, Light, 1, o);
            CreateEffect(BITMAP_SHOCK_WAVE, o->Position, o->Angle, Light, 10, o);
        }
    }
    break;
    case eBuff_WizDefense:
    {
        if (o->Type == MODEL_PLAYER)
        {
            PlayBuffer(SOUND_SOULBARRIER);
            DeleteJoint(MODEL_SPEARSKILL, o, 0);
            for (int j = 0; j < 5; ++j)
            {
                CreateJoint(MODEL_SPEARSKILL, o->Position, o->Position, o->Angle, 0, o, 50.0f);
            }
        }
    }
    break;
    case eBuff_AddAG:
    {
        DeleteEffect(BITMAP_LIGHT, o, 2);
        CreateEffect(BITMAP_LIGHT, o->Position, o->Angle, o->Light, 2, o);
    }
    break;

    case eBuff_Life:
    {
        DeleteEffect(BITMAP_LIGHT, o, 1);
        CreateEffect(BITMAP_LIGHT, o->Position, o->Angle, o->Light, 1, o);
    }
    break;
    case eDeBuff_Harden:
    {
        vec3_t Angle;
        VectorCopy(o->Angle, Angle);

        DeleteEffect(MODEL_ICE, o, 1);
        CreateEffect(MODEL_ICE, o->Position, Angle, o->Light, 1, o);

        Angle[2] += 180.f;
        CreateEffect(MODEL_ICE, o->Position, Angle, o->Light, 2, o);
    }
    break;
    case eDeBuff_Defense:
    {
        vec3_t Light = {1.0f, 1.f, 1.f};
        DeleteEffect(BITMAP_SKULL, o, 0);
        CreateEffect(BITMAP_SKULL, o->Position, o->Angle, Light, 0, o);

        PlayBuffer(SOUND_BLOODATTACK, o);
    }
    break;
    case eDeBuff_Stun:
    {
        DeleteEffect(BITMAP_SKULL, o, 5);

        vec3_t Angle;
        vec3_t Position;
        VectorCopy(o->Position, Position);
        Vector(0.f, 0.f, 90.f, Angle);
        CreateJoint(MODEL_SPEARSKILL, Position, Position, Angle, 8, o, 30.0f);
        Position[2] -= 10.f;
        Vector(0.f, 0.f, 180.f, Angle);
        CreateJoint(MODEL_SPEARSKILL, Position, Position, Angle, 8, o, 30.0f);
        Position[2] -= 10.f;
        Vector(0.f, 0.f, 270.f, Angle);
        CreateJoint(MODEL_SPEARSKILL, Position, Position, Angle, 8, o, 30.0f);
    }
    break;
    case eDeBuff_NeilDOT:
    {
        g_SummonSystem.CreateDamageOfTimeEffect(AT_SKILL_SUMMON_REQUIEM, o);
    }
    break;
    case eDeBuff_SahamuttDOT:
    {
        g_SummonSystem.CreateDamageOfTimeEffect(AT_SKILL_SUMMON_EXPLOSION, o);
    }
    break;
    case eBuff_Thorns:
    {
        vec3_t vLight;
        Vector(0.9f, 0.6f, 0.1f, vLight);
        CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 43, o, 50.f, 0, 0, 0, 0, vLight);
    }
    break;
    case eDeBuff_Blind:
    {
        vec3_t vLight;
        Vector(1.0f, 1.0f, 1.0f, vLight);
        CreateEffect(MODEL_ALICE_BUFFSKILL_EFFECT, o->Position, o->Angle, vLight, 3, o);
    }
    break;
    case eDeBuff_Sleep:
    {
        vec3_t vLight;
        Vector(0.7f, 0.1f, 0.9f, vLight);
        CreateEffect(MODEL_ALICE_BUFFSKILL_EFFECT, o->Position, o->Angle, vLight, 4, o);
    }
    break;
    case eDeBuff_AttackDown:
    case eDeBuff_DefenseDown:
        Render::Effects::StatDownDebuffLights::Create(o, buff);
        break;
    case eBuff_Berserker:
    {
        vec3_t vLight[2];
        Vector(0.9f, 0.0f, 0.1f, vLight[0]);
        Vector(1.0f, 1.0f, 1.0f, vLight[1]);
        for (int i = 0; i < 4; ++i)
        {
            DeleteEffect(BITMAP_ORORA, o, i);
            CreateEffect(BITMAP_ORORA, o->Position, o->Angle, vLight[0], i, o);
            if (i == 2 || i == 3)
            {
                DeleteEffect(BITMAP_SPARK + 2, o, i);
                CreateEffect(BITMAP_SPARK + 2, o->Position, o->Angle, vLight[1], i, o);
            }
        }
        DeleteEffect(BITMAP_LIGHT_MARKS, o);
        CreateEffect(BITMAP_LIGHT_MARKS, o->Position, o->Angle, vLight[0], 0, o);
    }
    break;
    case eDeBuff_FlameStrikeDamage:
    {
        CreateEffect(BITMAP_FIRE_CURSEDLICH, o->Position, o->Angle, o->Light, 2, o);
    }
    break;
    case eDeBuff_GiganticStormDamage:
    {
        DeleteEffect(BITMAP_JOINT_THUNDER, o, 0);
        CreateEffect(BITMAP_JOINT_THUNDER, o->Position, o->Angle, o->Light, 0, o);
    }
    break;
    case eDeBuff_LightningShockDamage:
    {
        CreateEffect(MODEL_LIGHTNING_SHOCK, o->Position, o->Angle, o->Light, 2, o);
    }
    break;
    case eDeBuff_BlowOfDestruction:
    {
        CreateEffect(MODEL_ICE, o->Position, o->Angle, o->Light);
    }
    break;
    case eBuff_Doppelganger_Ascension:
    {
        PlayBuffer(SOUND_SKILL_BERSERKER);
        CreateEffect(MODEL_CHANGE_UP_EFF, o->Position, o->Angle, o->Light, 2, o);
        CreateEffect(MODEL_CHANGE_UP_CYLINDER, o->Position, o->Angle, o->Light, 2, o);
        CreateEffect(MODEL_INFINITY_ARROW3, o->Position, o->Angle, o->Light, 1, o);
    }
    break;
    case eBuff_SD_Addition:
    {
        DeleteEffect(MODEL_EFFECT_SD_AURA, o);
        CreateEffect(MODEL_EFFECT_SD_AURA, o->Position, o->Angle, o->Light, 0, o);
    }
    break;
    case eBuff_AG_Addition:
    {
        DeleteParticle(BITMAP_AG_ADDITION_EFFECT);

        for (int i = 0; i < 5; ++i)
        {
            CreateParticle(BITMAP_AG_ADDITION_EFFECT, o->Position, o->Angle, o->Light, 0, 1.0f, o);
            CreateParticle(BITMAP_AG_ADDITION_EFFECT, o->Position, o->Angle, o->Light, 1, 1.0f, o);
            CreateParticle(BITMAP_AG_ADDITION_EFFECT, o->Position, o->Angle, o->Light, 2, 1.0f, o);
        }
    }
    break;
    case eBuff_Att_up_Ourforces:
    {
        DeleteEffect(BITMAP_LIGHT_RED, o, 1);
        CreateEffect(BITMAP_LIGHT_RED, o->Position, o->Angle, o->Light, 1, o, -1, 0, 0, 0, 1.5f);
    }
    break;
    case eBuff_Hp_up_Ourforces:
    {
        DeleteEffect(BITMAP_LIGHT_RED, o, 0);
        CreateEffect(BITMAP_LIGHT_RED, o->Position, o->Angle, o->Light, 0, o, -1, 0, 0, 0, 1.5f);
    }
    break;
    case eBuff_Def_up_Ourforces:
    {
        DeleteEffect(BITMAP_LIGHT_RED, o, 2);
        CreateEffect(BITMAP_LIGHT_RED, o->Position, o->Angle, o->Light, 2, o, -1, 0, 0, 0, 1.5f);
    }
    break;
    default:
        break;
    }
}

void ClearBuffPhysicalEffect(eBuffState buff, OBJECT* o)
{
    switch (PartyBuffLight(buff))
    {
    case eBuff_CursedTempleProdection:
    {
        if (g_isCharacterBuff(o, eBuff_CursedTempleProdection))
        {
            DeleteEffect(MODEL_CURSEDTEMPLE_PRODECTION_SKILL, o);
        }
    }
    break;

    case eBuff_AddAG:
    {
        DeleteEffect(BITMAP_LIGHT, o, 2);
    }
    break;

    case eBuff_Life:
    {
        DeleteEffect(BITMAP_LIGHT, o, 1);
    }
    break;

    case eBuff_WizDefense:
    {
        if (o->Type == MODEL_PLAYER)
        {
            DeleteJoint(MODEL_SPEARSKILL, o, 0);
        }
    }
    break;

    case eBuff_RemovalMagic:
    {
        DeleteEffect(BITMAP_LIGHT, o, 2);
        DeleteEffect(BITMAP_LIGHT, o, 1);
        DeleteEffect(BITMAP_SKULL, o, 0);
        DeleteJoint(MODEL_SPEARSKILL, o, 0);
    }
    break;
    case eDeBuff_CursedTempleRestraint:
    {
        if (g_isCharacterBuff(o, eDeBuff_CursedTempleRestraint))
        {
            DeleteEffect(MODEL_CURSEDTEMPLE_RESTRAINT_SKILL, o);
        }
    }
    break;

    case eDeBuff_Defense:
    {
        DeleteEffect(BITMAP_SKULL, o, 0);
    }
    break;

    case eDeBuff_Stun:
    {
        DeleteEffect(BITMAP_SKULL, o, 5);
    }
    break;

    case eDeBuff_NeilDOT:
    {
        g_SummonSystem.RemoveDamageOfTimeEffect(AT_SKILL_SUMMON_REQUIEM, o);
    }
    break;

    case eDeBuff_SahamuttDOT:
    {
        g_SummonSystem.RemoveDamageOfTimeEffect(AT_SKILL_SUMMON_EXPLOSION, o);
    }
    break;

    case eBuff_Thorns:
    {
        DeleteJoint(BITMAP_FLARE, o, 43);
    }
    break;

    case eDeBuff_Sleep:
    {
        DeleteEffect(MODEL_ALICE_BUFFSKILL_EFFECT, o, 4);
    }
    break;

    case eDeBuff_Blind:
    {
        DeleteEffect(MODEL_ALICE_BUFFSKILL_EFFECT, o, 3);
    }
    break;

    case eDeBuff_AttackDown:
    case eDeBuff_DefenseDown:
        Render::Effects::StatDownDebuffLights::Delete(o, buff);
        break;
    case eBuff_Berserker:
    {
        for (int i = 0; i < 4; ++i)
        {
            DeleteEffect(BITMAP_ORORA, o, i);
            if (i == 2 || i == 3)
                DeleteEffect(BITMAP_SPARK + 2, o, i);
        }
        DeleteEffect(BITMAP_LIGHT_MARKS, o);
    }
    break;
    case eDeBuff_FlameStrikeDamage:
    {
        // 			DeleteEffect(BITMAP_FIRE_CURSEDLICH, o, 2);
    }
    break;
    case eDeBuff_GiganticStormDamage:
    {
        // 			DeleteEffect(BITMAP_JOINT_THUNDER, o, 0);
    }
    break;
    case eDeBuff_LightningShockDamage:
    {
        // 			DeleteEffect(MODEL_LIGHTNING_SHOCK, o, 2);
    }
    break;
    case eDeBuff_BlowOfDestruction:
    {
    }
    break;
    case eBuff_SwellOfMagicPower:
    {
        DeleteEffect(MODEL_SWELL_OF_MAGICPOWER_BUFF_EFF, o, 0);
    }
    break;
    case eBuff_Doppelganger_Ascension:
    {
        DeleteEffect(BITMAP_JOINT_THUNDER, o, 0);
    }
    break;
    case eBuff_SD_Addition:
    {
        DeleteEffect(MODEL_EFFECT_SD_AURA, o);
    }
    break;
    case eBuff_AG_Addition:
    {
        DeleteParticle(BITMAP_AG_ADDITION_EFFECT);
    }
    break;
    case eBuff_Att_up_Ourforces:
    {
        DeleteEffect(BITMAP_LIGHT_RED, o, 1);
    }
    break;
    case eBuff_Hp_up_Ourforces:
    {
        DeleteEffect(BITMAP_LIGHT_RED, o, 0);
    }
    break;
    case eBuff_Def_up_Ourforces:
    {
        DeleteEffect(BITMAP_LIGHT_RED, o, 2);
    }
    break;
    default:
        break;
    }
}

void RegisterBuff(eBuffState buff, OBJECT* o, const int bufftime)
{
    if (!o)
    {
        return;
    }

    if (gMapManager.InChaosCastle() && (o && o != &Hero->Object))
    {
        return;
    }

    eBuffClass buffclasstype = g_IsBuffClass(buff);

    if (buffclasstype != eBuffClass_Count)
    {
        InsertBuffPhysicalEffect(buff, o);
    }

    if (CheckExceptionBuff(buff, o, false))
    {
        g_CharacterRegisterBuff(o, buff);
        GameLogic::Monsters::Setup::NoteServerBuff(*o, static_cast<int>(buff), true);

        if (o == &Hero->Object)
        {
            // Any buff of the hero keeps its time, and a new one restarts it (buffs design section 4, P1, P2). The
            // values the server sent for an earlier activation are gone; an extended C1 07 brings the new ones.
            g_RegisterBuffTime(buff, bufftime);
            GameLogic::Buffs::HeroServerBuffValues().Clear(static_cast<int>(buff));
        }

        if (buffclasstype != eBuffClass_Count)
        {
            InsertBuffLogicalEffect(buff, o);
        }
    }
}

void UnRegisterBuff(eBuffState buff, OBJECT* o)
{
    GameLogic::Monsters::Setup::NoteServerBuff(*o, static_cast<int>(buff), false);
    eBuffClass buffclasstype = g_IsBuffClass(buff);

    if (buffclasstype != eBuffClass_Count)
    {
        ClearBuffPhysicalEffect(buff, o);
    }

    if (CheckExceptionBuff(buff, o, true))
    {
        g_CharacterUnRegisterBuff(o, buff);

        if (o == &Hero->Object)
        {
            g_UnRegisterBuffTime(buff);
            GameLogic::Buffs::HeroServerBuffValues().Clear(static_cast<int>(buff));
        }

        if (buffclasstype != eBuffClass_Count)
        {
            ClearBuffLogicalEffect(buff, o);
        }
    }
}
