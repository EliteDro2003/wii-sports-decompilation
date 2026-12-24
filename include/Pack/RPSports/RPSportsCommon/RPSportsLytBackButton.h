#ifndef RP_SPORTS_COMMON_LYT_BACK_BUTTON_H
#define RP_SPORTS_COMMON_LYT_BACK_BUTTON_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLytFrameBase.h>

#include <egg/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysMessage;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Back button bar at the bottom of a menu (backCommon_00.brlyt)
 * @details The fitness test menu, the nunchuk check and the Golf course select
 * own one. The owner compares the pointer with the button (IsInside) and reads
 * the remotes. Open, Focus, Unfocus and Push ask for a state, and the next Calc
 * enters it.
 */
class RPSportsLytBackButton : public RPUtlLytFrameBase {
public:
    /**
     * @brief Button state
     */
    enum EState {
        EState_Hidden,  //!< Off screen
        EState_In,      //!< Sliding in
        EState_Wait,    //!< Shown, not pointed at
        EState_Focus,   //!< Pointed at
        EState_Unfocus, //!< No longer pointed at, highlight going back
        EState_Push,    //!< Playing the pressed animation
        EState_Out,     //!< Sliding out. Nothing asks for it
    };

public:
    RPSportsLytBackButton(int message);

    virtual void Load(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                      // at 0xC
    virtual void Calc();                       // at 0x10
    virtual void Draw();                       // at 0x14
    virtual void VF_0x18();                    // at 0x18, does nothing

    virtual ~RPSportsLytBackButton(); // at 0x1C

    bool IsWait() const;
    bool IsInside(const EGG::Vector2f& rPos);
    bool IsActive() const;

    void Open();
    void Focus(int controller);
    void Unfocus();
    void Push();

private:
    /**
     * @brief Animation, see sAnmNames
     */
    enum EAnm {
        EAnm_Out,    //!< The bar slides out
        EAnm_In,     //!< The bar slides in
        EAnm_Active, //!< Highlight, played backward to remove it
        EAnm_Push,   //!< Pressed

        EAnm_Max
    };

private:
    void EnterHidden();
    void EnterIn();
    void EnterWait();
    void EnterFocus();
    void EnterUnfocus();
    void EnterPush();
    void EnterOut();

private:
    int mMessageIdx;                  // at 0x8, see sCaptionMsgs
    int mState;                       // at 0xC, see EState
    int mNextState;                   // at 0x10, entered in the next Calc
    RPSysLayout* mpLayout;            // at 0x14
    RPSysLytAnmObj* mpAnms[EAnm_Max]; // at 0x18
    int mController;                  // at 0x28, remote that rumbles
    RPSysMessage* mpMessage;          // at 0x2C, common_message.bmg
};

//! @}

#endif
