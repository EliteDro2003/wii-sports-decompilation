#ifndef RP_SPORTS_BOW_SCENE_H
#define RP_SPORTS_BOW_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon.h>

// Forward declarations
class IRPBowSequence;
class RPBowAccAnalyzer;
class RPBowCamera;
class RPBowCameraData;
class RPBowChallengeScore;
class RPBowGameScore;
class RPBowLaneChallenge;
class RPBowLaneManager;
class RPBowLaneNagitaoshi;
class RPBowNPCManager;
class RPBowObjManager;
class RPBowSoundManager;
class RPBowStageScore;
class RPSportsFxSetter;
class RPSysMessage;
class RPUtlLytAnmSocket;
struct RPBowObstacleMgr;
struct RPBowSequenceControllers;
struct RPBowSequenceUi;
struct RPBowSwingOwner;

//! @addtogroup rp_bow
//! @{

/**
 * @brief Sports Pack Bowling scene
 */
class RPBowScene : public RPSportsBaseScene, public IRPSysHostIOSocket {
public:
    // NOTE: Names are guesses. The debug menu in OnUserDraw lists the game
    // flows and the settings in this order.
    /**
     * @brief Game flow
     */
    enum ESequence {
        ESequence_Standard,    //!< Normal game
        ESequence_Nagitaoshi,  //!< Power Throws
        ESequence_Challenge,   //!< Spin Control
        ESequence_Trial,       //!< Picking Up Spares
        ESequence_Editor,      //!< Demo camera editor
        ESequence_Max,

        ESequence_None = -1    //!< Debug menu
    };

    /**
     * @brief Line of the debug menu (after the five game flows)
     */
    enum EMenu {
        EMenu_Stage = ESequence_Max,
        EMenu_Training,
        EMenu_PlayerNum,
        EMenu_DebugStop,
        EMenu_AllStrike,
        EMenu_LastStage,
        EMenu_CurveByPad,
        EMenu_Hand0,
        EMenu_Hand1,
        EMenu_Hand2,
        EMenu_Hand3,
        EMenu_AllSplit,
        EMenu_Max
    };

public:
    virtual ~RPBowScene();

    virtual void OnConfigure() override;    // at 0x5C
    virtual void OnLoadResource() override; // at 0x60
    virtual void OnReset() override;        // at 0x64
    virtual void OnCalculate() override;    // at 0x68
    virtual void OnUserDraw() override;     // at 0x6C
    virtual void OnExit() override;         // at 0x74

private:
    void ResetParts();
    void ChangeSequence(s32 sequence);

private:
    RPBowSoundManager* mpSoundManager;         // at 0xA0
    RPBowLaneManager* mpLaneManager;           // at 0xA4 (normal game only)
    RPBowLaneNagitaoshi* mpLaneNagitaoshi;     // at 0xA8 (training only)
    RPBowLaneChallenge* mpLaneChallenge;       // at 0xAC (training only)
    RPBowNPCManager* mpNpcManager;             // at 0xB0
    IRPBowSequence* mpSequences[ESequence_Max]; // at 0xB4
    RPBowObstacleMgr* mpObstacleMgrs[2];       // at 0xC8
    RPSportsFxSetter* mpFxSetter;              // at 0xD0
    RPBowSwingOwner* mpSwingOwner;             // at 0xD4
    bool mUnkD8;                               // at 0xD8
    bool mUnkD9;                               // at 0xD9
    RPUtlLytAnmSocket* mpHostIO;               // at 0xDC
    RPSysMessage* mpBowMessage;                // at 0xE0
    RPBowAccAnalyzer* mpAccAnalyzer;           // at 0xE4
    f32 mUnkE8;                                // at 0xE8
    RPBowCamera* mpCamera;                     // at 0xEC
    RPBowCameraData* mpCameraData;             // at 0xF0
    RPBowObjManager* mpObjManager;             // at 0xF4
    RPBowSequenceUi* mpUi;                     // at 0xF8
    RPBowGameScore* mpGameScore;               // at 0xFC
    RPBowStageScore* mpStageScore;             // at 0x100
    RPBowChallengeScore* mpChallengeScore;     // at 0x104
    RPBowChallengeScore* mpTrialScore;         // at 0x108
    bool mIsRightHand[4];                      // at 0x10C
    bool mIsAllStrike;                         // at 0x110
    bool mIsCurveByPad;                        // at 0x111
    bool mIsAllSplit;                          // at 0x112
    RPBowSequenceControllers* mpControllers;   // at 0x114
    s32 mSequence;                             // at 0x118
    s32 mMenuIndex;                            // at 0x11C
    IRPBowSequence* mpSequence;                // at 0x120
    s32 mPlayerNum;                            // at 0x124
    bool mIsDebugStop;                         // at 0x128
    s32 mStage;                                // at 0x12C
    s32 mLastStage;                            // at 0x130
    s32 mUpdateNum;                            // at 0x134
    bool mIsTraining;                          // at 0x138
    // total size: 0x13C
};

//! @}

#endif
