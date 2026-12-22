#ifndef RP_SPORTS_COMMON_LYT_PLAYER_SELECT_H
#define RP_SPORTS_COMMON_LYT_PLAYER_SELECT_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLytFrameBase.h>

#include <egg/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysMessage;
namespace nw4r {
namespace lyt {
class Pane;
}
} // namespace nw4r

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Mii selection layout on the player select screen
 * (playerSelect_00.brlyt)
 */
class RPSportsLytPlayerSelect : public RPUtlLytFrameBase {
public:
    /**
     * @brief Buttons of the layout
     */
    enum EButton {
        EButton_0,      //!< B_button_00
        EButton_1,      //!< B_button_01
        EButton_2,      //!< B_button_02
        EButton_ArrowR, //!< B_arrowR_00
        EButton_ArrowL, //!< B_arrowL_00
        EButton_Face,   //!< B_face_00 (first of ten)

        EButton_Max = EButton_Face + 10
    };

    /**
     * @brief Button states
     */
    enum EButtonState {
        EButtonState_Idle,   //!< Not pointed at
        EButtonState_Active, //!< Pointed at
        EButtonState_Push,   //!< Pressed

        // The bottom buttons play their "_01" animations in these states
        EButtonState_Idle2,
        EButtonState_Active2,
        EButtonState_Push2,

        EButtonState_None
    };

    /**
     * @brief Animations of the layout (first index of each group)
     */
    enum EAnm {
        EAnm_In = 0,
        EAnm_Out = 1,
        EAnm_ActiveArrow = 2,
        EAnm_ActivePlayer = 4,
        EAnm_PushArrow = 14,
        EAnm_PushPlayer = 16,
        EAnm_MoveArrow = 26,
        EAnm_InOutArrow = 28,
        EAnm_SlidePlayer = 30,
        EAnm_ActiveButton0 = 31,
        EAnm_PushButton0 = 34,
        EAnm_ActiveButton1 = 37,
        EAnm_PushButton1 = 40,
        EAnm_InOutText = 43,
        EAnm_MoveText = 44,
        EAnm_LoopMark = 45,

        EAnm_Max
    };

    /**
     * @brief Pane groups to show
     */
    enum EGroup {
        EGroup_All,   //!< Every group
        EGroup_Arrow, //!< Arrows only (in front of the Mii faces)
        EGroup_Back,  //!< Background only (behind the Mii faces)
    };

public:
    /**
     * @brief Constructor
     */
    RPSportsLytPlayerSelect();

    virtual void Load(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                       // at 0xC
    virtual void Calc();                        // at 0x10
    virtual void Draw();                        // at 0x14

    /**
     * @brief Draws the arrows
     */
    void DrawArrow();

    /**
     * @brief Sets up the player number text and the player color
     *
     * @param pMessage Message holder
     * @param player Player index
     * @param single Whether only one player takes part
     */
    void SetPlayer(RPSysMessage* pMessage, u32 player, bool single);

    /**
     * @brief Sets the text of the buttons and of the message window
     *
     * @param pMessage Message holder
     */
    void SetMessage(RPSysMessage* pMessage);

    /**
     * @brief Starts the out animation
     */
    void StartOut();

    /**
     * @brief Tests whether the in or out animation is playing
     */
    bool IsPlayingInOut();

    /**
     * @brief Tests whether a screen position is inside of a button
     *
     * @param button Button index
     * @param rPos Screen position
     */
    bool IsInsideButton(int button, const EGG::Vector2f& rPos);

    /**
     * @brief Changes the state of a button
     *
     * @param button Button index
     * @param state New state
     * @param force Whether to restart the current state
     */
    void SetButtonState(int button, int state, bool force);

    /**
     * @brief Gets the bounding pane of a button
     *
     * @param button Button index
     */
    nw4r::lyt::Pane* GetButtonPane(int button);

    /**
     * @brief Tests whether no push animation is playing
     */
    bool IsFinishedPush();

    /**
     * @brief Tests whether no active animation is playing
     */
    bool IsFinishedActive();

    /**
     * @brief Stops the Mii faces at one end of the slide animation
     *
     * @param first Whether to stop at the first frame
     */
    void StopSlide(bool first);

    /**
     * @brief Starts sliding the Mii faces
     *
     * @param forward Animation direction
     */
    void StartSlide(bool forward);

    /**
     * @brief Tests whether the Mii faces are sliding
     */
    bool IsPlayingSlide();

    /**
     * @brief Shows or hides an arrow
     *
     * @param side 0 for the left arrow, 1 for the right arrow
     * @param show Whether to show the arrow
     * @param force Whether to skip the test for the current state
     */
    void ShowArrow(int side, bool show, bool force);

    /**
     * @brief Shows or hides the message text
     *
     * @param out Whether to hide the text
     */
    void StartText(bool out);

    /**
     * @brief Starts moving the message text
     */
    void StartMoveText();

    /**
     * @brief Tests whether the message text is animating
     */
    bool IsPlayingText();

    /**
     * @brief Gets the pane that a Mii model follows
     *
     * @param idx Mii index
     */
    nw4r::lyt::Pane* GetModelPane(int idx);

    /**
     * @brief Gets the pane that a Mii face follows
     *
     * @param idx Mii index
     */
    nw4r::lyt::Pane* GetFacePane(int idx);

    /**
     * @brief Gets the screen position of a face button
     *
     * @param button Button index
     */
    EGG::Vector2f GetFacePos(int button);

private:
    void SetBottomButtonState(int button, int state, bool force);
    void SetFaceButtonState(int button, int state);
    void SetDrawGroup(int group);
    void StartIn();
    void ResetSlide();
    void ResetArrow();
    void SetPlayerColor(u32 player);

private:
    s32 mButtonStates[EButton_Max];   // at 0x8
    RPSysLayout* mpLayout;            // at 0x44
    RPSysLytAnmObj* mpAnms[EAnm_Max]; // at 0x48
};

//! @}

#endif
