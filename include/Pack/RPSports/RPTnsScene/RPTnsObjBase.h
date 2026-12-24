#ifndef RP_SPORTS_TNS_OBJ_BASE_H
#define RP_SPORTS_TNS_OBJ_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsBall;
class RPTnsPlayerMoveWalkBase;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Base class for the objects of the tennis court
 *
 * @details RPTnsObjManager calls the virtual functions of its enabled objects.
 */
class RPTnsObjBase : public RP_DEBUG_STUB_2 {
public:
    RPTnsObjBase();
    virtual ~RPTnsObjBase() {} // at 0x8

    /**
     * @brief Resets the object
     */
    void Reset();

    /**
     * @brief Resets the state of the derived class
     */
    virtual void OnReset(); // at 0xC

    virtual void LoadResource() {} // at 0x10

    /**
     * @brief Updates the object once per frame, before the ball steps
     */
    virtual void PreCalc() {} // at 0x14
    /**
     * @brief Updates the object in each of the four ball steps of a frame
     */
    virtual void SubCalc() {} // at 0x18
    /**
     * @brief Updates the object once per frame, after the ball steps
     */
    virtual void Calc() {} // at 0x1C
    /**
     * @brief Updates the object after the cameras
     */
    virtual void CalcView() {} // at 0x20
    /**
     * @brief Updates the models of the object (also while paused)
     */
    virtual void CalcModel() {} // at 0x24

    /**
     * @brief Draws the object in the player views, before the balls
     */
    virtual void Draw() {} // at 0x28
    /**
     * @brief Draws the object in the player views, after the balls
     */
    virtual void DrawAfterBall() {} // at 0x2C
    /**
     * @brief Draws the object in the layout view
     */
    virtual void DrawLayout() {} // at 0x30

    /**
     * @brief Collides a ball with the object
     *
     * @param pBall Ball
     * @param isReal FALSE when the step is only a prediction
     */
    virtual void CollideBall(RPTnsBall* /* pBall */, int /* isReal */) {
    } // at 0x34
    /**
     * @brief Collides a player with the object
     *
     * @param pMove Movement of the player
     * @param pPos Position to check
     * @param part Part of the player, RPTnsPlayerMoveWalkBase::EPart
     * @param pArg Not NULL when the step is real, NULL when it is only a
     * prediction
     * @param radius Radius around the position
     */
    virtual void CollidePlayer(RPTnsPlayerMoveWalkBase* /* pMove */,
                               const nw4r::math::VEC3* /* pPos */,
                               int /* part */, void* /* pArg */,
                               f32 /* radius */) {} // at 0x38

    virtual void OnEnable() {}  // at 0x3C
    virtual void OnDisable() {} // at 0x40

    void Enable() {
        mIsEnable = TRUE;
        OnEnable();
    }
    void Disable() {
        mIsEnable = FALSE;
        OnDisable();
    }

    BOOL IsEnable() const {
        return mIsEnable;
    }
    void SetEnable(BOOL enable) {
        mIsEnable = enable;
    }

protected:
    BOOL mIsEnable; // at 0x4
};

//! @}

#endif
