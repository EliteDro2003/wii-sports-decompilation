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
 * @details Size 0x30. The fitness menu, the nunchuk check and the Golf course
 * select create one.
 */
class RPSportsLytBackButton : public RPUtlLytFrameBase {
public:
    enum EState {
        EState_Hidden,  //!< Off screen
        EState_In,      //!< Sliding in
        EState_Wait,    //!< Shown, not pointed at
        EState_Focus,   //!< Pointed at
        EState_Unfocus, //!< No longer pointed at, animation still playing
        EState_Push,    //!< Pressed
        EState_Out,     //!< Sliding out
    };

public:
    /**
     * @brief Constructor
     *
     * @param message Caption message index (0 or 1)
     */
    RPSportsLytBackButton(int message);

    virtual void Load(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                      // at 0xC
    virtual void Calc();                       // at 0x10
    virtual void Draw();                       // at 0x14
    virtual void VF_0x18();                    // at 0x18

    // TODO: The original has the destructor at 0x1C. RPUtlLytFrameBase
    // declares a pure VF_0x1C there, which is really vtable padding.
    virtual ~RPSportsLytBackButton();

    /**
     * @brief Tests whether the button is shown and idle
     */
    bool IsWait() const;

    /**
     * @brief Tests whether a position is on the button
     *
     * @param rPos Screen position
     */
    bool IsInside(const EGG::Vector2f& rPos);

    /**
     * @brief Tests whether the button accepts input
     */
    bool IsActive() const;

    /**
     * @brief Slides the button in
     */
    void Open();

    /**
     * @brief Highlights the button
     *
     * @param controller Index of the controller to rumble
     */
    void Focus(int controller);

    /**
     * @brief Removes the highlight
     */
    void Unfocus();

    /**
     * @brief Plays the pressed animation
     */
    void Push();

private:
    enum EAnm {
        EAnm_Out,
        EAnm_In,
        EAnm_Active,
        EAnm_Push,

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
    int mMessageIdx;                 // at 0x8
    int mState;                      // at 0xC
    int mNextState;                  // at 0x10
    RPSysLayout* mpLayout;           // at 0x14
    RPSysLytAnmObj* mpAnms[EAnm_Max]; // at 0x18
    int mController;                 // at 0x28
    RPSysMessage* mpMessage;         // at 0x2C
};

//! @}

#endif
