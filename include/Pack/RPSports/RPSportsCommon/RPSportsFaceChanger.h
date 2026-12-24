#ifndef RP_SPORTS_COMMON_FACE_CHANGER_H
#define RP_SPORTS_COMMON_FACE_CHANGER_H
#include <Pack/types_pack.h>

#include <RVLFaceLib.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPGrpModel;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief Changes a Mii's expression and makes it blink at random intervals
 * @details Each sport creates one per avatar and calls Calc. The Mii blinks
 * only while its expression is RFLExp_Normal.
 */
class RPSportsFaceChanger {
public:
    RPSportsFaceChanger();

    void SetModel(RPGrpModel* pModel);

    void SetExpression(RFLExpression expression);

    void Calc();

    void SetSpeed(f32 speed);

private:
    /**
     * @brief Blink state
     */
    enum EState {
        EState_Open,  //!< Waiting for the next blink
        EState_Blink, //!< Eyes closed
    };

private:
    //! Mii head model
    RPGrpModel* mpModel; // at 0x0
    //! Expression to show
    RFLExpression mExpression; // at 0x4
    //! Blink state, see EState
    s32 mState; // at 0x8
    //! Frames left in the blink state
    f32 mTimer; // at 0xC
    //! How much the timer drops per frame while the eyes are open
    f32 mSpeed; // at 0x10
};

//! @}

#endif
