#ifndef RP_SPORTS_COMMON_LYT_TITLE_H
#define RP_SPORTS_COMMON_LYT_TITLE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_sports
//! @{

// NOTE: No official symbols exist for these classes. Names are guesses.

/**
 * @brief Logo of the title screen (SpTitle_01.brlyt)
 * @details RPSportsLytTitle owns it.
 */
class RPSportsLytTitleLogo {
public:
    enum EAnm {
        EAnm_In, //!< Logo appears
        EAnm_Max
    };

    enum EPane {
        EPane_Root,     //!< "N_titleRoot_00"
        EPane_TitleENG, //!< "P_titleENG_00"
        EPane_TitleJPN, //!< "P_titleJPN_00"
        EPane_Max
    };

public:
    void LoadResource(RPSysLytResAccessor* pAccessor);

    /**
     * @brief Hides the logo: stops its animation on the first frame
     */
    void Reset() {
        mpLayout->unbindAllAnmObj();
        RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_In], mpPane[EPane_Root], true);
        mpAnm[EAnm_In]->setFrame(0.0f);
        mpAnm[EAnm_In]->setRate(0.0f);
    }

    /**
     * @brief Starts the animation that shows the logo
     */
    void Start() {
        mpAnm[EAnm_In]->play();
        mpAnm[EAnm_In]->setRate(1.0f);
        mpLayout->unbindAllAnmObj();
        RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_In], mpPane[EPane_Root], true);
    }

    void Calc() {
        mpLayout->calc();
    }

    void Draw() {
        mpLayout->draw();
    }

private:
    RPSysLayout* mpLayout;              // at 0x0
    RPSysLytAnmObj* mpAnm[EAnm_Max];    // at 0x4
    nw4r::lyt::Pane* mpPane[EPane_Max]; // at 0x8
};

/**
 * @brief "Please press A and B" prompt of the title screen (SpTitle_00.brlyt)
 * @details RPSportsLytTitle owns it. The prompt is the text and a picture of a
 * remote with its two buttons. The picture shows which buttons are held.
 *
 * It does not read the controllers. RPSportsPackTitleScene sets the buttons
 * while it waits for them, and leaves the screen after EState_End.
 */
class RPSportsLytTitlePush {
public:
    enum EState {
        EState_Hide, //!< Waiting for the logo
        EState_In,   //!< Prompt appears
        EState_Wait, //!< Waiting for both buttons
        EState_End,  //!< Both buttons were pressed
    };

    enum EAnm {
        EAnm_In,       //!< Prompt appears
        EAnm_TextIdle, //!< Text moves up and down
        EAnm_AIdle,    //!< A button moves up and down
        EAnm_BIdle,    //!< B button moves up and down
        EAnm_TextPush, //!< Text reacts to a press of a button
        EAnm_APush,    //!< A button grows, and stays so while it is held
        EAnm_BPush,    //!< B button grows, and stays so while it is held
        EAnm_Max
    };

    enum EPane {
        EPane_Root,    //!< "T_titleRoot_00", the whole prompt
        EPane_PushAB,  //!< "N_pushAB_00", the text
        EPane_AButton, //!< "N_AButton_00"
        EPane_BButton, //!< "N_BButton_00"
        EPane_LineA,   //!< "N_lineA_00", stripe behind the A button
        EPane_LineB,   //!< "N_lineB_00", stripe behind the B button
        EPane_Max
    };

    enum ETextBox {
        ETextBox_PushAB, //!< "T_pushAB_00"
        ETextBox_Max
    };

public:
    void LoadResource(RPSysLytResAccessor* pAccessor) DECOMP_DONT_INLINE;
    void Calc();

    /**
     * @brief Hides the prompt and forgets the button state
     */
    void Reset() {
        mState = EState_Hide;
        mPrevHoldA = FALSE;
        mPrevHoldB = FALSE;
        mHoldA = FALSE;
        mHoldB = FALSE;
    }

    /**
     * @brief Starts the animation that shows the prompt
     */
    void Start() {
        mpAnm[EAnm_In]->play();
        mpAnm[EAnm_In]->setRate(1.0f);
        mState = EState_In;
    }

    void Draw() {
        mpLayout->draw();
    }

    s32 GetState() const {
        return mState;
    }

    /**
     * @brief Sets whether the A button is held
     */
    void SetHoldA(BOOL hold) {
        mHoldA = hold;
    }

    /**
     * @brief Sets whether the B button is held
     */
    void SetHoldB(BOOL hold) {
        mHoldB = hold;
    }

private:
    RPSysLayout* mpLayout;                    // at 0x0
    RPSysLytAnmObj* mpAnm[EAnm_Max];          // at 0x4
    nw4r::lyt::Pane* mpPane[EPane_Max];       // at 0x20
    RPSysLytTextBox* mpTextBox[ETextBox_Max]; // at 0x38
    s32 mState;                               // at 0x3C, see EState
    BOOL mPrevHoldA;                          // at 0x40, mHoldA a frame ago
    BOOL mPrevHoldB;                          // at 0x44, mHoldB a frame ago
    BOOL mHoldA;                              // at 0x48
    BOOL mHoldB;                              // at 0x4C
};

/**
 * @brief Layouts of the Wii Sports title screen
 * @details RPSportsPackTitleScene owns it. The scene starts the logo and the
 * animation of its background together. When the background has finished, it
 * starts the button prompt.
 */
class RPSportsLytTitle : public RP_DEBUG_STUB_2 {
public:
    RPSportsLytTitle();
    virtual ~RPSportsLytTitle(); // at 0x8

    void LoadResource();
    void Reset();
    void Calc();
    void Draw();

    void StartLogo();
    void StartPush();

    RPSportsLytTitlePush* GetPush() const {
        return mpPush;
    }

private:
    RPSportsLytTitleLogo* mpLogo; // at 0x4
    RPSportsLytTitlePush* mpPush; // at 0x8
};

//! @}

#endif
