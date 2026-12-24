#ifndef RP_SPORTS_COMMON_LYT_TRAINING_RESULT_H
#define RP_SPORTS_COMMON_LYT_TRAINING_RESULT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutCursorBase.h>
#include <Pack/RPUtility/RPUtlBaseSequence.h>

#include <egg/core.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsPlayer;
class RPSysEffect;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytTextBox;
class RPSysMessage;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Result screen of a training game, for one player
 * (trainingResult_00.brlyt)
 * @details RPSportsBaseScene owns it. RPSportsResultSequence starts it after a
 * training game, waits until IsFinished, and changes the scene as GetSelect
 * says.
 *
 * The states run in this order: Start, Record (only for a new record), Medal
 * (only for a new medal), Wait. With one player, Select shows the "Try again"
 * and "Quit" buttons, and Decided keeps the screen until the scene changes.
 * With more players, Skip waits for the A button of the player. Decided
 * follows, or after the last player Out and End, which make room for the ranking.
 */
class RPSportsLytTrainingResult : public RPUtlBaseSequence,
                                  public RPSportsLayoutCursorBase {
public:
    /**
     * @brief Choice made on the screen
     */
    enum ESelect {
        ESelect_None = -1,
        ESelect_Retry, //!< "Try again" button
        ESelect_Quit,  //!< "Quit" button, back to the training menu
        ESelect_Skip,  //!< "A button" prompt (more than one player)
    };

    //! One less than the medal in the player data, where 0 is no medal
    enum EMedal {
        EMedal_Bronze,
        EMedal_Silver,
        EMedal_Gold,
        EMedal_Platinum,

        EMedal_Max
    };

private:
    enum EAnm {
        Anm_InOutScene,
        Anm_Medal,
        Anm_InIcon,       //!< The "Record!" mark appears
        Anm_KeepIcon,     //!< The "Record!" mark stays
        Anm_TpaMedal,     //!< Pictures of the medals, one per frame
        Anm_ActiveButton, //!< Not used, the buttons have their own
        Anm_PushButton,   //!< Not used, the buttons have their own
        Anm_OffOnButton,  //!< The buttons appear

        Anm_Max
    };

    enum EPane {
        Pane_Scene,
        Pane_Button,
        Pane_Face,
        Pane_Medal,
        Pane_HiScore, //!< The "Record!" mark
        Pane_MedalPicture,
        Pane_ButtonPicture0,
        Pane_ButtonPicture1,
        Pane_TypeA, //!< Score of EScoreType_Single
        Pane_TypeB, //!< Score of EScoreType_Homerun
        Pane_TypeC, //!< Score of EScoreType_Boxing

        Pane_Max
    };

    /**
     * @brief Which values the score has
     */
    enum EScoreType {
        EScoreType_Single,  //!< One value
        EScoreType_Homerun, //!< Home runs and total distance
        EScoreType_Boxing,  //!< Points won, points lost and the total
    };

    //! Number of text boxes
    static const int TEXT_NUM = 25;
    //! Number of looping medal effects
    static const int EFFECT_NUM = 9;

    typedef RPUtlSequenceState<RPSportsLytTrainingResult> State;

public:
    RPSportsLytTrainingResult();
    // MATCH: The destructor is implicit. An explicit one would move to the end
    // of .text.

    void Load(EGG::Archive* pArchive, RPSysMessage* pMessage);
    void Reset();
    void Update();
    void Draw();
    void Start();
    bool IsFinished();
    void PlayBgm();

    /**
     * @brief Gets the choice of the player (see ESelect)
     */
    int GetSelect() const {
        return mSelect;
    }

private:
    virtual void CalcInit(); // at 0x14

    virtual void EnterStart();
    virtual void CalcStart();
    virtual void EnterRecord();
    virtual void CalcRecord();
    virtual void EnterMedal();
    virtual void CalcMedal();
    virtual void EnterWait();
    virtual void CalcWait();
    virtual void EnterSelect();
    virtual void CalcSelect();
    virtual void EnterSkip();
    virtual void CalcSkip();
    virtual void EnterOut();
    virtual void CalcOut();
    virtual void EnterEnd();
    virtual void CalcEnd();
    virtual void EnterDecided();
    virtual void CalcDecided();

    void SetupTexts();
    void SetFaceColor();
    void OpenSkipButton();
    void CreateMedalFlash();

    bool SetScoreText(int text, int value);
    void SetNameText(int text, RPSportsPlayer* pPlayer, u32 group, u32 idx);
    void KillEffects();
    void UpdateEffects(const nw4r::math::VEC3& rPos);
    void DrawIcon();

    void ChangeState(State& rState);
    nw4r::math::VEC3 GetMedalPos() const;

private:
    State mStateStart;   // at 0x4C
    State mStateRecord;  // at 0x6C
    State mStateMedal;   // at 0x8C
    State mStateWait;    // at 0xAC
    State mStateSelect;  // at 0xCC
    State mStateSkip;    // at 0xEC
    State mStateOut;     // at 0x10C
    State mStateEnd;     // at 0x12C
    State mStateDecided; // at 0x14C

    RPSysMessage* mpMessage;             // at 0x16C
    RPSysLayout* mpLayout;               // at 0x170
    RPSysLytAnmObj* mpAnms[Anm_Max];     // at 0x174
    nw4r::lyt::Pane* mpPanes[Pane_Max];  // at 0x194
    RPSysLytTextBox* mpTexts[TEXT_NUM];  // at 0x1C0 (never used)
    RPSysEffect* mpEffects[EFFECT_NUM];  // at 0x224, see sEffectNames

    int mStep;       // at 0x248, step in the current state
    int mScoreType;  // at 0x24C, see EScoreType
    int mSelect;     // at 0x250, see ESelect
    int mMedal;      // at 0x254, see EMedal
    f32 mTimer;      // at 0x258, frames since the start of the state or step
    bool mIsButton;  // at 0x25C, whether the buttons are in use
    bool mIsVisible; // at 0x25D
};

//! @}

#endif
