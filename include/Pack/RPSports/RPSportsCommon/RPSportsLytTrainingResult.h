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
 * @brief Result screen of a training game: score, medal and the
 * "retry / quit" buttons
 */
class RPSportsLytTrainingResult : public RPUtlBaseSequence,
                                  public RPSportsLayoutCursorBase {
public:
    /**
     * @brief Choice made on the screen
     */
    enum ESelect {
        ESelect_None = -1,
        ESelect_Button0, //!< First button
        ESelect_Button1, //!< Second button
        ESelect_Skip,    //!< "A button" prompt (more than one player)
    };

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
        Anm_InIcon,
        Anm_KeepIcon,
        Anm_TpaMedal,
        Anm_ActiveButton,
        Anm_PushButton,
        Anm_OffOnButton,

        Anm_Max
    };

    enum EPane {
        Pane_Scene,
        Pane_Button,
        Pane_Face,
        Pane_Medal,
        Pane_HiScore,
        Pane_MedalPicture,
        Pane_ButtonPicture0,
        Pane_ButtonPicture1,
        Pane_TypeA,
        Pane_TypeB,
        Pane_TypeC,

        Pane_Max
    };

    //! Number of text boxes
    static const int TEXT_NUM = 25;
    //! Number of looping medal effects
    static const int EFFECT_NUM = 9;

    typedef RPUtlSequenceState<RPSportsLytTrainingResult> State;

public:
    RPSportsLytTrainingResult();
    // The destructor is implicit: an explicit one would move to the end of .text

    /**
     * @brief Loads the layout
     *
     * @param pArchive Archive holding trainingResult.arc
     * @param pMessage Message data
     */
    void Load(EGG::Archive* pArchive, RPSysMessage* pMessage);

    /**
     * @brief Hides the screen and returns to the initial state
     */
    void Reset();

    /**
     * @brief Updates the sequence, the medal effects and the cursor
     */
    void Update();

    /**
     * @brief Draws the layout, the Mii icon and the cursor
     */
    void Draw();

    /**
     * @brief Starts showing the result
     */
    void Start();

    /**
     * @brief Tests whether the screen has ended
     */
    bool IsFinished();

    /**
     * @brief Starts the music that fits the result
     */
    void PlayBgm();

    /**
     * @brief Gets the chosen button (negative until one is chosen)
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
    RPSysEffect* mpEffects[EFFECT_NUM];  // at 0x224

    int mStep;       // at 0x248
    int mScoreType;  // at 0x24C
    int mSelect;     // at 0x250
    int mMedal;      // at 0x254
    f32 mTimer;      // at 0x258
    bool mIsButton;  // at 0x25C
    bool mIsVisible; // at 0x25D
};

//! @}

#endif
