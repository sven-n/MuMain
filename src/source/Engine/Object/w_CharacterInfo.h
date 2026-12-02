#pragma once

#include "Core/Utilities/SpinLock.h"
#include "Engine/Object/Movement/CharacterMotion.h"

#include <array>
#include <cstdint>

typedef struct _PATH_t
{
    unsigned char CurrentPath;
    unsigned char CurrentPathFloat;
    unsigned char PathNum;
    unsigned char PathX[MAX_PATH_FIND];
    unsigned char PathY[MAX_PATH_FIND];

    bool          Success;
    bool          Error;
    unsigned char x, y;
    unsigned char Direction;
    unsigned char Run;
    int           Count;
    SpinLock      Lock;

    _PATH_t()
    {
        CurrentPath = 0;
        CurrentPathFloat = 0;
        PathNum = 0;

        for (int i = 0; i < MAX_PATH_FIND; ++i)
        {
            PathX[i] = 0;
            PathY[i] = 0;
        }

        Success = 0;
        Error = 0;
        x = 0, y = 0;
        Direction = 0;
        Run = 0;
        Count = 0;
    }
} PATH_t;

typedef struct _PART_t
{
    short Type;
    BYTE  Level;
    BYTE  ExcellentFlags; // Excellent
    BYTE  AncientDiscriminator; // Ancient
    BYTE  LinkBone;
    BYTE  CurrentAction;
    unsigned short  PriorAction;
    float AnimationFrame;
    float PriorAnimationFrame;
    float PlaySpeed;
    BYTE m_byNumCloth;
    void* m_pCloth[2];

    _PART_t()
    {
        Type = 0;
        Level = 0;
        ExcellentFlags = 0;
        AncientDiscriminator = 0;
        LinkBone = 0;
        CurrentAction = 0;
        PriorAction = 0;
        AnimationFrame = 0;
        PriorAnimationFrame = 0;
        PlaySpeed = 0;
        m_byNumCloth = 0;
        m_pCloth[0] = NULL;
        m_pCloth[1] = NULL;
    }
} PART_t;

typedef struct
{
    DWORD		m_dwPetType;
    DWORD       m_dwExp1;
    DWORD       m_dwExp2;
    WORD        m_wLevel;
    WORD        m_wLife;
    WORD        m_wDamageMin;
    WORD        m_wDamageMax;
    WORD        m_wAttackSpeed;
    WORD        m_wAttackSuccess;
} PET_INFO;

#define DEFAULT_MAX_POSTMOVEPCOCESS		15

struct ST_POSTMOVE_PROCESS
{
    bool				bProcessingPostMoveEvent;
    unsigned int		uiProcessingCount_PostMoveEvent;

    ST_POSTMOVE_PROCESS()
    {
        bProcessingPostMoveEvent = false;
        uiProcessingCount_PostMoveEvent = 0;
    }

    ~ST_POSTMOVE_PROCESS()
    {
    }
};

// An attack as its effect is released (MoveCharacter, when AttackTime reaches the attack's limit): what the
// release reads of the character. A new attack can start before that: a high attack speed restarts AttackTime.
// The attack it overtook is kept as one of these and released all the same (StartAttack, ReleaseAttackEffect).
struct ATTACK_RELEASE
{
    WORD Skill = 0;
    short TargetCharacter = -1;
    BYTE SkillX = 0;
    BYTE SkillY = 0;
    bool SkillSuccess = false;
    int FenrirSkillTarget = -1;
    BYTE AttackFlag = 0;
    bool ReceivedAttackTargetUnknown = false;
    vec3_t TargetPosition{};
    // The character's action (Object.CurrentAction) and the attack's limit (g_iLimitAttackTime, from AttackStage).
    unsigned short Action = 0;
    int Limit = 0;
};

class CHARACTER
{
public:
    CHARACTER();
    virtual ~CHARACTER();

public:
    void			Initialize();
    // A new character in this slot (Initialize, CreateCharacterPointer): none of the last one's movement state, its
    // turn or the lean, bank, bow and hover it added, so nothing of it stays as a tilt. Facing Object.Angle[2].
    void ResetMovement();
    // No attack, skill or cast in progress: the combat state Initialize starts a character with.
    void ResetCombatState();
    void            ClearDisplayName();
    void			Destroy();
    void			InitPetInfo(int iPetType);
    PET_INFO* GetEquipedPetInfo(int iPetType);
    void			PostMoveProcess_Active(unsigned int uiLimitCount);
    unsigned int	PostMoveProcess_GetCurProcessCount();
    bool PostMoveProcess_IsProcessing() const;
    bool			PostMoveProcess_Process();
    bool			Blood;
    bool			Ride;
    bool			SkillSuccess;
    bool			NotRotateOnMagicHit;
    bool			Foot[2];
    bool			SafeZone;
    bool			Change; // True for transformed players
    bool			HideShadow;
    bool			m_bIsSelected;
    bool			Decoy;
    // The flag of the sound events once in an animation (Q-MN85, Q-MN87): a
    // once event played since the character last stood.
    bool SoundOncePlayed;
    // SoundEvents::PlayDrawn ran this frame (a map's monster effects called
    // it), so FinishDrawnFrame does not play the frame again.
    bool SoundsDrawnThisFrame;
    // The last ticks of its model's timers (Q-MN91), from when the character
    // was made, as the draw code kept Twintail's in OBJECT::m_dwTime: a
    // character that appears again keeps them.
    std::array<std::uint32_t, 4> ModelTimerLastTicks;
    // The model timers that tick in this drawn frame (bit i: timer i), and
    // whether the frame asked them already (GameLogic::Monsters::ModelTimers).
    std::uint32_t ModelTimerTicks;
    bool ModelTimersAsked;
    CLASS_TYPE			Class;
    CLASS_SKIN_INDEX            SkinIndex;
    BYTE			Skin; // What is this good for?
    BYTE			CtlCode;
    BYTE			ExtendState;
    BYTE			EtcPart;
    BYTE		GuildStatus;
    BYTE		GuildType;
    BYTE		GuildRelationShip;
    BYTE        GuildSkill;
    BYTE        GuildMasterKillCount;
    BYTE        BackupCurrentSkill;
    BYTE        GuildTeam;
#ifdef ASG_ADD_GENS_SYSTEM
    BYTE		m_byGensInfluence;
#endif	// ASG_ADD_GENS_SYSTEM
    BYTE        PK;
#ifdef LJH_ADD_MORE_ZEN_FOR_ONE_HAVING_A_PARTY_WITH_MURDERER
    char		PKPartyLevel;
#endif //LJH_ADD_MORE_ZEN_FOR_ONE_HAVING_A_PARTY_WITH_MURDERER
    BYTE        AttackFlag;
    bool ReceivedAttackTargetUnknown;

    BYTE        TargetAngle;
    float        Dead; // Number of reference frames after death
    WORD		Skill;
    // The last Summoner curse skill this character cast; its cast lights keep drawing it after `Skill` is cleared.
    WORD CastEffectSkill;
    BYTE        SwordCount;
    // The attacks a monster's rotation (its attacks' `otherwise`, Q-MN69)
    // played since the monster was created.
    int AttackRotation;
    BYTE		byExtensionSkill;
    WORD		m_byDieType;
    BYTE        TargetX;
    BYTE        TargetY;
    BYTE        SkillX;
    BYTE        SkillY;
    float        Appear;
    BYTE	    CurrentSkill; // Skill Index
    BYTE        CastRenderTime; // unused?
    BYTE        m_byFriend;
    WORD        MonsterSkill;

    wchar_t     ID[MAX_MONSTER_NAME + 1]{};
    char 		Movement;
    char		MovementType;
    // The direction a walking character travels (MovePath, toward the next point of its path); its facing,
    // Object.Angle[2], turns toward it smoothly instead of snapping.
    float MoveHeading = 0.f;
    // A turn MovePath left unfinished when the walk ended: the facing keeps turning toward MoveHeading while the
    // character stands, unless something else sets the facing first (TurnLeftAt is the facing it last set).
    bool TurnPending = false;
    float TurnLeftAt = 0.f;
    // The walk animation a standing turn plays so the feet step around (-1: none yet); another action set meanwhile
    // (an attack, sitting) ends the turn where it is.
    int TurnAction = -1;
    // How fast the facing turns toward MoveHeading now, in degrees per second (signed): a turn speeds up and slows
    // down (TurnTowardsMoveHeading) instead of starting and stopping at full speed.
    float TurnSpeed = 0.f;
    // The stance a standing turn starts from: the action the character stood in when StartStandingTurn started it, or
    // the one SetPlayerStop gave it when a walk ended. Another action set before the turn's first step (a sit, an
    // emote, death) ends the turn where it is instead of being replaced by its steps.
    int TurnStance = -1;
    // Whether the last standing turn ended by arriving (FinishPendingTurn), rather than cut short by another action, a
    // walk or another facing, which tell the server themselves.
    bool TurnArrived = false;
    // The movement features' state (Enhanced Movement: flight feel, turn lag, look-at, greetings, setting off, slope
    // lean, the drawn sudden turn, pose fades).
    CharacterMotion Motion;
    char		CollisionTime; // unused?

    short       GuildMarkIndex;
    SHORT       Key;
    short   	TargetCharacter;

    WORD        Level;
    EMonsterType        MonsterIndex;
    int        Damage;
    int        Hit;
    WORD        MoveSpeed;
    WORD        AttackSpeed;
    WORD        MagicSpeed;

    int			Action;
    int			LongRangeAttack;
    int			SelectItem;
    int			Item;
    int         FreezeType;
    int         PriorPositionX;
    int         PriorPositionY;
    int         PositionX;
    int         PositionY;
    int			m_iFenrirSkillTarget;
    int         LastAttackEffectTime;

    float       m_iDeleteTime;
    float       LastCritDamageEffect;
    float       ExtendStateTime;
    float		JumpTime;
    float		StormTime;
    float		AttackTime;
    // The attack running now (AttackTime > 0) as the last MoveCharacter left it, and the attacks of the same skill
    // that a new attack restarted before their release (StartAttack). MoveCharacter releases those first.
    ATTACK_RELEASE RunningAttack;
    bool RunningAttackValid = false;
    std::array<ATTACK_RELEASE, 2> OwedAttacks{};
    int OwedAttackCount = 0;

    float		ProtectGuildMarkWorldTime;
    float		AttackRange;
    float       Freeze;
    float       Duplication;
    float		Rot;
    float       Run;
    float       HealthStatus;
    float       ShieldStatus;

    vec3_t		TargetPosition;
    vec3_t      Light;

    PART_t    	BodyPart[MAX_BODYPART];
    PART_t		Weapon[2];
    PART_t		Wing;
    PART_t		Helper;
    PART_t		Flag;
    PATH_t      Path;

    void* m_pParts;

    void* m_pPet;
    PET_INFO	m_PetInfo[PET_TYPE_END];

    wchar_t     OwnerID[32];

private:
    ST_POSTMOVE_PROCESS*
        m_pPostMoveProcess;

public:
    void* m_pTempParts;
    int			m_iTempKey;
    WORD		m_CursedTempleCurSkill;
    bool		m_CursedTempleCurSkillPacket;
    OBJECT	    Object;
#ifdef PBG_ADD_GENSRANKING
    BYTE		GensRanking;
#endif //PBG_ADD_GENSRANKING
#ifdef PBG_MOD_STRIFE_GENSMARKRENDER
    BYTE		GensContributionPoints;
#endif //PBG_MOD_STRIFE_GENSMARKRENDER
    bool CheckAttackTime(int timeNumber) const
    {
        return static_cast<int>(AttackTime) == timeNumber && LastAttackEffectTime != timeNumber;
    }
    void SetLastAttackEffectTime()
    {
        LastAttackEffectTime = static_cast<int>(AttackTime);
    }
};
