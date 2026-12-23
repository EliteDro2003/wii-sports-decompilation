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
 * @brief Base class for Sports Pack scenes
 * @details The virtual functions of RPSysScene run the shared code of the sport
 * scenes, and then the matching On* event of the derived scene.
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
     * @brief Training/fitness test event of the sport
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
    /**
     * @brief Configures the scene
     */
    virtual void Configure() override; // at 0x44
    /**
     * @brief Loads the scene resources
     */
    virtual void LoadResource() override; // at 0x48
    /**
     * @brief Resets the scene state
     */
    virtual void Reset() override; // at 0x4C
    /**
     * @brief Updates the scene state
     */
    virtual void Calculate() override; // at 0x50
    /**
     * @brief Exits the scene
     */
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

    /**
     * @brief User-level draw pass
     */
    virtual void UserDraw() override;
    /**
     * @brief Debug-level draw pass
     */
    virtual void DebugDraw() override;

    /**
     * @brief Starts the result sequence of a normal game
     */
    void StartNormalResult();
    /**
     * @brief Starts the result sequence of a training game
     */
    void StartTrainingResult();

    /**
     * @brief Tests whether any player skips the current demo, and plays the
     * skip sound if so
     */
    bool IsSkipDemoAny();
    /**
     * @brief Tests whether the specified remote skips the current demo, and
     * plays the skip sound if so
     *
     * @param chan Controller channel
     */
    bool IsSkipDemo(s32 chan);

    /**
     * @brief Sets whether the game can be paused
     * @details The fitness test can never be paused.
     *
     * @param enable Whether to enable the pause menu
     */
    void SetPauseEnable(BOOL enable);

    /**
     * @brief Plays the sound for the start of the current player's turn
     */
    void StartTurnSe();
    /**
     * @brief Fades out the current stream once it has played for ten minutes
     *
     * @return Whether the stream has reached the time limit
     */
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
     * @brief Sets whether the screen blur fades in or out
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
    //! Whether the screen blur is fading in
    BOOL mIsBlur; // at 0x4C
    //! Screen blur strength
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
    //! A button prompt
    RPSportsSkipAButton* mpSkipAButton; // at 0x7C
    //! Training result (training only)
    RPSportsLytTrainingResult* mpLytTrainingResult; // at 0x80
    //! Training ranking (training only)
    RPSportsLytTrainingRanking* mpLytTrainingRanking; // at 0x84
    //! Replay caption
    RPSportsLytReplay* mpLytReplay; // at 0x88
    u32 unk8C;
    //! Computer-controlled players
    RPSportsCpuData* mpCpuData; // at 0x90
    //! Result sequence
    RPSportsResultSequence* mpResultSequence; // at 0x94
    //! A+B button prompt
    RPSportsLytABPress* mpLytABPress; // at 0x98
};

//! @}

#endif
