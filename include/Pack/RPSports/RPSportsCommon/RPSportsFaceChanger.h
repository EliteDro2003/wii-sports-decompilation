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
 * (RPSportsFaceChanger.cpp)
 */
class RPSportsFaceChanger {
public:
    /**
     * @brief Constructor
     */
    RPSportsFaceChanger();

    /**
     * @brief Sets the Mii head model to change
     *
     * @param pModel Mii head model
     */
    void SetModel(RPGrpModel* pModel);

    /**
     * @brief Sets the expression to show
     *
     * @param expression Expression (RFLExp_Normal lets the Mii blink)
     */
    void SetExpression(RFLExpression expression);

    /**
     * @brief Updates the blink timer and applies the expression
     */
    void Calc();

    /**
     * @brief Sets how much the open-eye timer drops per frame
     *
     * @param speed Timer speed
     */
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
    //! Blink state
    s32 mState; // at 0x8
    //! Frames left in the blink state
    f32 mTimer; // at 0xC
    //! Open-eye timer speed
    f32 mSpeed; // at 0x10
};

//! @}

#endif
