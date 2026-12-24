#ifndef RP_SPORTS_COMMON_BASE_SCENE_H
#define RP_SPORTS_COMMON_BASE_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsCpuData;
class RPSportsLytABPress;
class RPSportsLytGameStart;
class RPSportsLytPlayerIntro;
class RPSportsLytReplay;
class RPSportsLytSkillGraph;
class RPSportsLytTrainingRanking;
class RPSportsLytTrainingResult;
class RPSportsLytVsPlayer;
class RPSportsResultSequence;
class RPSportsSkipAButton;
class RPSportsWipeText3D;
class RPSysMessage;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Base class of the five sport scenes (RPBsbScene, RPTnsScene...)
 * @details It owns what every sport needs: the message files, the data of the
 * CPU players, the wipes, and the layouts for the start, the result, the
 * replay and the button prompts. It also holds the game mode and the event.
 *
 * The virtual functions of RPSysScene run a private *Common function for these
 * parts and the matching On* event of the sport. Configure, LoadResource and
 * Reset run the shared part first. Calculate and UserDraw run the event first.
 * DebugDraw and Exit have no *Common function.
 */
class RPSportsBaseScene : public RPSysScene {
public:
    /**
     * @brief Game mode
     */
    enum EMode {
        EMode_Training, //!< Training
        EMode_Physical, //!< Fitness test
        EMode_Normal,   //!< Normal game
    };

    /**
     * @brief Which of the three training games or fitness test events of the
     * sport is played
     */
    enum ELevel {
        ELevel_0,
        ELevel_1,
        ELevel_2,
        ELevel_None, //!< Normal game
    };

    /**
     * @brief Sport IDs
     */
    enum ESport {
        ESport_Bsb, //!< Baseball
        ESport_Tns, //!< Tennis
        ESport_Gol, //!< Golf
        ESport_Box, //!< Boxing
        ESport_Bow, //!< Bowling
    };

public:
    virtual void Configure() override; // at 0x44
    virtual void LoadResource() override; // at 0x48
    virtual void Reset() override; // at 0x4C
    virtual void Calculate() override; // at 0x50
    virtual void Exit() override; // at 0x54

    /**
     * @name Derived scene events
     */
    /**@{*/
    virtual void OnConfigure();    // at 0x5C
    virtual void OnLoadResource(); // at 0x60
    virtual void OnReset();        // at 0x64
    virtual void OnCalculate();    // at 0x68
    virtual void OnUserDraw();     // at 0x6C
    virtual void OnDebugDraw();    // at 0x70
    virtual void OnExit();         // at 0x74
    /**@}*/

    virtual void UserDraw() override;
    virtual void DebugDraw() override;

    void StartNormalResult();
    void StartTrainingResult();

    bool IsSkipDemoAny();
    bool IsSkipDemo(s32 chan);

    void SetPauseEnable(BOOL enable);

    void StartTurnSe();
    bool StopLongStream();

    /**
     * @brief Accesses the current sport scene
     */
    static RPSportsBaseScene* GetInstance() {
        return spInstance;
    }

    s32 GetMode() const {
        return mMode;
    }
    ELevel GetLevel() const {
        return mLevel;
    }
    ESport GetSport() const {
        return mSport;
    }
    /**
     * @brief Turns the screen blur on or off
     * @details It fades in, but it goes away at once.
     */
    void SetBlur(BOOL blur) {
        mIsBlur = blur;
    }
    /**
     * @brief Tests whether the screen blur has fully faded in
     */
    bool IsBlurFull() const {
        return 1.0f == mBlurRatio;
    }
    BOOL IsPauseEnable() const {
        return mIsPauseEnable;
    }

    RPSysMessage* GetMessage() const {
        return mpMessage;
    }
    RPSysMessage* GetCommonMessage() const {
        return mpCommonMessage;
    }

    RPSportsLytSkillGraph* GetLytSkillGraph() const {
        return mpLytSkillGraph;
    }
    RPSportsWipeText3D* GetWipeText3D() const {
        return mpWipeText3D;
    }
    RPSportsLytGameStart* GetLytGameStart() const {
        return mpLytGameStart;
    }
    RPSportsLytPlayerIntro* GetLytPlayerIntro() const {
        return mpLytPlayerIntro;
    }
    RPSportsLytVsPlayer* GetLytVsPlayer() const {
        return mpLytVsPlayer;
    }
    RPSportsSkipAButton* GetSkipAButton() const {
        return mpSkipAButton;
    }
    RPSportsLytTrainingResult* GetLytTrainingResult() const {
        return mpLytTrainingResult;
    }
    RPSportsLytTrainingRanking* GetLytTrainingRanking() const {
        return mpLytTrainingRanking;
    }
    RPSportsLytReplay* GetLytReplay() const {
        return mpLytReplay;
    }
    RPSportsCpuData* GetCpuData() const {
        return mpCpuData;
    }
    RPSportsResultSequence* GetResultSequence() const {
        return mpResultSequence;
    }
    RPSportsLytABPress* GetLytABPress() const {
        return mpLytABPress;
    }

private:
    void ConfigureCommon();
    void LoadResourceCommon();
    void ResetCommon();
    void CalculateCommon();
    void UserDrawCommon();

private:
    //! Current sport scene
    static RPSportsBaseScene* spInstance;

    //! Game mode
    s32 mMode; // at 0x44
    //! Training/fitness test event
    ELevel mLevel; // at 0x48
    //! Whether the screen blur is on
    BOOL mIsBlur; // at 0x4C
    //! Screen blur strength, from 0 to 1
    f32 mBlurRatio; // at 0x50
    //! Sport ID
    ESport mSport; // at 0x54
    //! Whether the game can be paused
    BOOL mIsPauseEnable; // at 0x58
    //! Whether no frame has been calculated since the reset
    BOOL mIsFirstFrame; // at 0x5C

    //! Sports Pack messages (sports_message.bmg)
    RPSysMessage* mpMessage; // at 0x60
    //! Common messages (common_message.bmg)
    RPSysMessage* mpCommonMessage; // at 0x64

    //! Skill level graph (normal game only)
    RPSportsLytSkillGraph* mpLytSkillGraph; // at 0x68
    //! Wipes and 3D text
    RPSportsWipeText3D* mpWipeText3D; // at 0x6C
    //! Start and finish captions
    RPSportsLytGameStart* mpLytGameStart; // at 0x70
    //! Player introduction (training only)
    RPSportsLytPlayerIntro* mpLytPlayerIntro; // at 0x74
    //! Versus player introduction (normal game only)
    RPSportsLytVsPlayer* mpLytVsPlayer; // at 0x78
    //! Prompt to press the A button
    RPSportsSkipAButton* mpSkipAButton; // at 0x7C
    //! Training result (training only)
    RPSportsLytTrainingResult* mpLytTrainingResult; // at 0x80
    //! Training ranking (training only)
    RPSportsLytTrainingRanking* mpLytTrainingRanking; // at 0x84
    //! Replay caption
    RPSportsLytReplay* mpLytReplay; // at 0x88
    //! Not used
    u32 unk8C; // at 0x8C
    //! Data of the CPU players
    RPSportsCpuData* mpCpuData; // at 0x90
    //! Result sequence
    RPSportsResultSequence* mpResultSequence; // at 0x94
    //! A+B button prompt
    RPSportsLytABPress* mpLytABPress; // at 0x98
};

//! @}

#endif
