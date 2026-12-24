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
class RPBowAim;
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
 * @brief Sports Pack Bowling scene: the normal game, the three training games
 * and their fitness test
 * @details RPSysSceneCreator creates it. It owns every part of Bowling: the
 * lanes, the objects, the camera, the scores and one game flow for each kind of
 * game. OnReset starts the game flow that fits RPSportsStaticMem. After that
 * the game flow runs the game, and the scene only calls it each frame.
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

        ESequence_None = -1    //!< Debug menu (no known code sets it)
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
    RPBowAim* mpAim;                            // at 0xA0
    RPBowLaneManager* mpLaneManager;            // at 0xA4 (normal game only)
    RPBowLaneNagitaoshi* mpLaneNagitaoshi;      // at 0xA8 (training only)
    RPBowLaneChallenge* mpLaneChallenge;        // at 0xAC (training only)
    RPBowNPCManager* mpNpcManager;              // at 0xB0
    IRPBowSequence* mpSequences[ESequence_Max]; // at 0xB4
    RPBowObstacleMgr* mpObstacleMgrs[2];        // at 0xC8 (stages of Spin
                                                // Control, Picking Up Spares)
    RPSportsFxSetter* mpFxSetter;               // at 0xD0
    RPBowSwingOwner* mpSwingOwner;              // at 0xD4
    bool mUnkD8;                                // at 0xD8 (false, not read)
    bool mUnkD9;                                // at 0xD9 (false. If set, calls
                                                // RP_DEBUG_STUB_4::Set, which
                                                // does nothing)
    RPUtlLytAnmSocket* mpHostIO;                // at 0xDC
    RPSysMessage* mpBowMessage;                 // at 0xE0
    RPBowAccAnalyzer* mpAccAnalyzer;            // at 0xE4 (the swing)
    f32 mUnkE8;                                 // at 0xE8 (3.4, not read)
    RPBowCamera* mpCamera;                      // at 0xEC
    RPBowCameraData* mpCameraData;              // at 0xF0
    RPBowObjManager* mpObjManager;              // at 0xF4
    RPBowSequenceUi* mpUi;                      // at 0xF8 (requests to the
                                                // layouts)
    RPBowGameScore* mpGameScore;                // at 0xFC
    RPBowStageScore* mpStageScore;              // at 0x100 (Power Throws)
    RPBowChallengeScore* mpChallengeScore;      // at 0x104 (Spin Control)
    RPBowChallengeScore* mpTrialScore;          // at 0x108 (Picking Up Spares)
    bool mIsRightHand[4];                       // at 0x10C (of each player)
    bool mIsAllStrike;                          // at 0x110 (debug)
    bool mIsCurveByPad;                         // at 0x111 (debug)
    bool mIsAllSplit;                           // at 0x112 (debug)
    RPBowSequenceControllers* mpControllers;    // at 0x114
    s32 mSequence;                              // at 0x118 (ESequence)
    s32 mMenuIndex;                             // at 0x11C (line of the debug
                                                // menu)
    IRPBowSequence* mpSequence;                 // at 0x120 (runs now, or NULL)
    s32 mPlayerNum;                             // at 0x124
    bool mIsDebugStop;                          // at 0x128 (debug)
    s32 mStage;                                 // at 0x12C (debug: the only
                                                // stage, or -1 for all)
    s32 mLastStage;                             // at 0x130 (debug, or -1 for
                                                // the default)
    s32 mUpdateNum;                             // at 0x134 (updates per frame,
                                                // always 1)
    bool mIsTraining;                           // at 0x138 (false in the
                                                // fitness test)
    // total size: 0x13C
};

//! @}

#endif
