#ifndef RP_SPORTS_GOL_LYT_PARTS_H
#define RP_SPORTS_GOL_LYT_PARTS_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: No official symbols exist for these classes. The names come from the
// names of their layout files. Members are guesses.
//
// RPGolLayoutManager owns one of each. The sequences open and close them, but
// the manager itself shows the shot number, together with the player change.
// The state goes from EState_Closed over EState_In and EState_Wait to
// EState_Out. The pop-ups (hole-out text, target points, start point, give-up)
// have only one animation: after it they go back to EState_Closed by
// themselves, and never use EState_Wait or EState_Out. Most texts consist of
// several text boxes with the same string: the text, its edge and its shadow.

/**
 * @brief Number and par of the hole, during the camera flight that introduces
 * it (glfHoleDemo_00.brlyt)
 */
class RPGolLytHoleDemo : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

private:
    enum EState {
        EState_Closed,
        EState_In,
        EState_Wait,
        EState_Out,
    };

    RPSysLayout* mpLayout;           // at 0xC
    int mState;                      // at 0x10
    RPSysLytAnmObj* mpInAnm;         // at 0x14
    RPSysLytAnmObj* mpOutAnm;        // at 0x18
    RPSysMessage* mpMessage;         // at 0x1C
    RPSysLytTextBox* mpHoleTexts[2]; // at 0x20, text and shadow
};

/**
 * @brief Result of a hole after the ball is in the cup, such as "Birdie"
 * (glfHoleOutText_00.brlyt to 03)
 * @details Results from an albatross to a triple bogey have a name. A worse one
 * shows the number of strokes over par. A hole in one does not come here: the
 * sequence shows a 3D text instead.
 */
class RPGolLytHoleOutText : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual void DrawFrontView();                     // at 0x20
    virtual bool IsClosed();                          // at 0x28

private:
    enum EState {
        EState_Closed,
        EState_In,
        EState_Wait,
        EState_Out,
    };

    //! Offsets of the named results from RPGolLayoutArg::RESULT_NAME. They are
    //! also the numbers of the messages
    enum EName {
        EName_HoleInOne, //!< Has a message, but the sequence does not use it
        EName_Albatross,
        EName_Eagle,
        EName_Birdie,
        EName_Par,
        EName_Bogey,
        EName_DoubleBogey,
        EName_TripleBogey,
        EName_Max
    };

    //! One of the four designs: under par, par, over par, and a number
    struct Item {
        RPSysLayout* pLayout;       // at 0x0
        RPSysLytTextBox* pTexts[3]; // at 0x4
        RPSysLytAnmObj* pAnm;       // at 0x10
    };

    static const int ITEM_MAX = 4;

    Item mItems[ITEM_MAX];   // at 0xC
    int mState;              // at 0x5C
    RPSysMessage* mpMessage; // at 0x60
    int mItem;               // at 0x64, design of the current result
};

/**
 * @brief Points of a shot in the target training: "Miss" or "+10" to "+100"
 * (glfTargetPoint_00.brlyt)
 */
class RPGolLytTargetPoint : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

private:
    enum EState {
        EState_Closed,
        EState_In,
        EState_Wait,
        EState_Out,
    };

    RPSysLayout* mpLayout;     // at 0xC
    int mState;                // at 0x10
    RPSysLytAnmObj* mpAnm;     // at 0x14
    RPSysMessage* mpMessage;   // at 0x18
    RPSysLytTextBox* mpShadow; // at 0x1C
    RPSysLytTextBox* mpText;   // at 0x20
};

/**
 * @brief Number of the stroke, shown together with the player change
 * (glfShotNumber_00.brlyt)
 */
class RPGolLytShotNumber : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

private:
    enum EState {
        EState_Closed,
        EState_In,
        EState_Wait,
        EState_Out,
    };

    RPSysLayout* mpLayout;           // at 0xC
    int mState;                      // at 0x10
    RPSysLytAnmObj* mpInAnm;         // at 0x14
    RPSysLytAnmObj* mpOutAnm;        // at 0x18
    RPSysMessage* mpMessage;         // at 0x1C
    RPSysLytTextBox* mpShotTexts[3]; // at 0x20
};

/**
 * @brief Number of the round ("Round 1"), shown when a training game moves to a
 * new start point (glfStartPoint_00.brlyt)
 */
class RPGolLytStartPoint : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

private:
    enum EState {
        EState_Closed,
        EState_In,
        EState_Wait,
        EState_Out,
    };

    RPSysLayout* mpLayout;       // at 0xC
    int mState;                  // at 0x10
    RPSysLytAnmObj* mpAnm;       // at 0x14
    RPSysMessage* mpMessage;     // at 0x18
    RPSysLytTextBox* mpTexts[3]; // at 0x1C
};

/**
 * @brief "Give up" and the score, for a player who used up the strokes of a
 * hole (glfGiveUp_00.brlyt)
 */
class RPGolLytGiveUp : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

private:
    enum EState {
        EState_Closed,
        EState_In,
        EState_Wait,
        EState_Out,
    };

    RPSysLayout* mpLayout;             // at 0xC
    int mState;                        // at 0x10
    RPSysLytAnmObj* mpAnm;             // at 0x14
    RPSysMessage* mpMessage;           // at 0x18
    RPSysLytTextBox* mpGiveUpTexts[3]; // at 0x1C
    RPSysLytTextBox* mpScoreTexts[3];  // at 0x28
};

/**
 * @brief Where the ball lies after a shot and how far the pin is, with an
 * optional "Try again" (glfLiePinTA_00.brlyt)
 */
class RPGolLytLiePinTA : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

private:
    enum EState {
        EState_Closed,
        EState_In,
        EState_Wait,
        EState_Out,
    };

    enum EAnm { EAnm_In, EAnm_Out, EAnm_TryAgain, EAnm_Max };

    RPSysLayout* mpLayout;            // at 0xC
    int mState;                       // at 0x10
    RPSysLytAnmObj* mpAnms[EAnm_Max]; // at 0x14
    RPSysMessage* mpMessage;          // at 0x20
    RPSysLytTextBox* mpLieTexts[2];   // at 0x24
    RPSysLytTextBox* mpPinTexts[2];   // at 0x2C
    nw4r::lyt::Pane* mpTryAgainPane;  // at 0x34
};

//! @}

#endif
