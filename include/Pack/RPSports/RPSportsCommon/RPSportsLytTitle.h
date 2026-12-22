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
 * @brief Title logo layout ("SpTitle_01.brlyt")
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
    /**
     * @brief Creates the layout and shows the logo of the current region
     *
     * @param pAccessor Layout resource accessor
     */
    void LoadResource(RPSysLytResAccessor* pAccessor);

    /**
     * @brief Binds the in animation and stops it on its first frame
     */
    void Reset() {
        mpLayout->unbindAllAnmObj();
        RPSysLayout::bindAnmObjToPane(mpAnm[EAnm_In], mpPane[EPane_Root], true);
        mpAnm[EAnm_In]->setFrame(0.0f);
        mpAnm[EAnm_In]->setRate(0.0f);
    }

    /**
     * @brief Starts the in animation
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
 * @brief "Press A and B" prompt layout ("SpTitle_00.brlyt")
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
        EAnm_RootUp,   //!< Text idles
        EAnm_AUp,      //!< A button is released
        EAnm_BUp,      //!< B button is released
        EAnm_RootPush, //!< Text reacts to a button press
        EAnm_APush,    //!< A button is held
        EAnm_BPush,    //!< B button is held
        EAnm_Max
    };

    enum EPane {
        EPane_Text,    //!< "T_titleRoot_00"
        EPane_PushAB,  //!< "N_pushAB_00"
        EPane_AButton, //!< "N_AButton_00"
        EPane_BButton, //!< "N_BButton_00"
        EPane_LineA,   //!< "N_lineA_00"
        EPane_LineB,   //!< "N_lineB_00"
        EPane_Max
    };

    enum ETextBox {
        ETextBox_PushAB, //!< "T_pushAB_00"
        ETextBox_Max
    };

public:
    /**
     * @brief Creates the layout and sets the prompt message
     *
     * @param pAccessor Layout resource accessor
     */
    void LoadResource(RPSysLytResAccessor* pAccessor) DECOMP_DONT_INLINE;

    /**
     * @brief Updates the state, the animations and the sound effects
     */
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
     * @brief Starts the in animation
     */
    void Start() {
        mpAnm[EAnm_In]->play();
        mpAnm[EAnm_In]->setRate(1.0f);
        mState = EState_In;
    }

    void Draw() {
        mpLayout->draw();
    }

    /**
     * @brief Gets the current state
     */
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
    s32 mState;                               // at 0x3C
    BOOL mPrevHoldA;                          // at 0x40
    BOOL mPrevHoldB;                          // at 0x44
    BOOL mHoldA;                              // at 0x48
    BOOL mHoldB;                              // at 0x4C
};

/**
 * @brief Layouts of the Wii Sports title screen
 */
class RPSportsLytTitle : public RP_DEBUG_STUB_2 {
public:
    RPSportsLytTitle();
    virtual ~RPSportsLytTitle(); // at 0x8

    /**
     * @brief Loads both layouts from "SpTitle.arc"
     */
    void LoadResource();

    /**
     * @brief Returns both layouts to their initial state
     */
    void Reset();

    /**
     * @brief Updates both layouts
     */
    void Calc();

    /**
     * @brief Draws both layouts
     */
    void Draw();

    /**
     * @brief Starts the logo's in animation
     */
    void StartLogo();

    /**
     * @brief Starts the button prompt's in animation
     */
    void StartPush();

    /**
     * @brief Gets the button prompt
     */
    RPSportsLytTitlePush* GetPush() const {
        return mpPush;
    }

private:
    RPSportsLytTitleLogo* mpLogo; // at 0x4
    RPSportsLytTitlePush* mpPush; // at 0x8
};

//! @}

#endif
