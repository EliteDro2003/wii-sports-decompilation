#ifndef RP_SPORTS_GOL_LYT_PARTS_H
#define RP_SPORTS_GOL_LYT_PARTS_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: No official symbols exist for these classes. The names come from the
// names of their layout files. Members are guesses.

/**
 * @brief Number and par of the hole (glfHoleDemo_00.brlyt)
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
    RPSysLytTextBox* mpHoleTexts[2]; // at 0x20
};

/**
 * @brief Result of a hole (glfHoleOutText_00.brlyt to 03)
 */
class RPGolLytHoleOutText : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual void DrawFrontView();                           // at 0x20
    virtual bool IsClosed();                          // at 0x28

private:
    enum EState {
        EState_Closed,
        EState_In,
        EState_Wait,
        EState_Out,
    };

    //! One of the four designs
    struct Item {
        RPSysLayout* pLayout;       // at 0x0
        RPSysLytTextBox* pTexts[3]; // at 0x4
        RPSysLytAnmObj* pAnm;       // at 0x10
    };

    static const int ITEM_MAX = 4;

    Item mItems[ITEM_MAX];   // at 0xC
    int mState;              // at 0x5C
    RPSysMessage* mpMessage; // at 0x60
    int mItem;               // at 0x64
};

/**
 * @brief Points of a target shot (glfTargetPoint_00.brlyt)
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

    RPSysLayout* mpLayout;      // at 0xC
    int mState;                 // at 0x10
    RPSysLytAnmObj* mpAnm;      // at 0x14
    RPSysMessage* mpMessage;    // at 0x18
    RPSysLytTextBox* mpShadow;  // at 0x1C
    RPSysLytTextBox* mpText;    // at 0x20
};

/**
 * @brief Number of the shot (glfShotNumber_00.brlyt)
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
 * @brief Start point text (glfStartPoint_00.brlyt)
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
 * @brief Text after the last shot of a hole (glfGiveUp_00.brlyt)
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
 * @brief Lie of the ball, distance to the pin and "try again"
 * (glfLiePinTA_00.brlyt)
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

    RPSysLayout* mpLayout;           // at 0xC
    int mState;                      // at 0x10
    RPSysLytAnmObj* mpAnms[EAnm_Max]; // at 0x14
    RPSysMessage* mpMessage;         // at 0x20
    RPSysLytTextBox* mpLieTexts[2];  // at 0x24
    RPSysLytTextBox* mpPinTexts[2];  // at 0x2C
    nw4r::lyt::Pane* mpTryAgainPane; // at 0x34
};

//! @}

#endif
