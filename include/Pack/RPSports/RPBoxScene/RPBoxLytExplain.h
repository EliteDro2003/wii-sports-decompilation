#ifndef RP_SPORTS_BOX_LYT_EXPLAIN_H
#define RP_SPORTS_BOX_LYT_EXPLAIN_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLytBase.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Explanation of the controls (guess)
 */
class RPBoxLytExplain : public RPSportsLytBase {
public:
    virtual void Create();                        // at 0xC
    virtual void LoadResource(const char* pName); // at 0x14
    virtual void Reset();                         // at 0x18
    virtual void Draw();                          // at 0x1C
    virtual void Calc();                          // at 0x20
    virtual void Exit();                          // at 0x24

    /**
     * @brief Shows an explanation
     *
     * @param kind Explanation, 0 to 5 for the right hand and 6 to 11 for the
     * left hand (guess)
     * @param isOpen Whether to open the layout or to close it
     * @param frame Length in frames, or -1
     * @param unk44 See RPBoxLayoutArg
     */
    void Open(int kind, BOOL isOpen, int frame, int unk44);
    /**
     * @brief Fades the layout out
     */
    void Close(int kind, BOOL isOpen);

    bool IsActive() const {
        return mIsActive;
    }

private:
    enum {
        cAnm_BeltIn,
        cAnm_BeltOut,
        cAnm_PoseIn,
        cAnm_Pose0,
        cAnm_Pose1,
        cAnm_Pose2,
        cAnm_Pose3,
        cAnm_PoseOut,
        cAnmNum
    };

    enum {
        cPane_Belt,
        cPane_Pose,
        cPane_PoseR,
        cPane_PoseL,
        cPane_BeltBg0,
        cPane_BeltBg1,
        cPane_Glove,
        cPane_Text,
        cPaneNum
    };

    enum { cTextBoxNum = 2 };

    enum EState { cState_Show, cState_Fade };

    /**
     * @brief Plays the animations that open or close the layout
     */
    void PlayInOut(BOOL isIn);
    /**
     * @brief Sets the transparency from the timer
     */
    void CalcFade();
    void Hide();

private:
    int mKind;       // at 0x1C
    int mState;      // at 0x20
    bool mIsActive;  // at 0x24
    bool mIsClosing; // at 0x25
    f32 mTimer;      // at 0x28, frames until the next step
};

//! @}

#endif
