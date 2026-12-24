#ifndef RP_SPORTS_TNS_TARGET_H
#define RP_SPORTS_TNS_TARGET_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/IRPGrpModelCallback.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjPool.h>
#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RPUtlModel.h>

#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPGrpModel;
class RPGrpModelAnm;
class RPTnsBall;
class RPTnsTarget;

// NOTE: Only the class name RPTnsTarget is official (from the unit name). The
// rest are guesses.

/**
 * @brief One piece of a target model
 */
class RPTnsTargetPiece {
public:
    RPTnsTargetPiece();

    void Reset();
    /**
     * @brief Moves the piece by one ball step
     */
    void Calc();
    /**
     * @brief Makes the piece fly away from the ball
     */
    void Break(RPTnsBall* pBall);

public:
    nw4r::math::VEC3 mPos;             // at 0x0
    nw4r::math::VEC3 mVelocity;        // at 0xC
    RPUtlDir mDir;                     // at 0x18
    nw4r::math::VEC3 mAngularVelocity; // at 0x3C
    u16 mJoint;                        // at 0x48
};

/**
 * @brief Model of a target, either whole or in pieces
 */
class RPTnsTargetModel : public RPUtlModel, public IRPGrpModelCallback {
public:
    enum EState {
        EState_Init, //!< The model's pose is copied to the pieces
        EState_Move, //!< The pieces are copied to the model
    };

public:
    RPTnsTargetModel();
    virtual ~RPTnsTargetModel() {} // at 0x8

    virtual void EditWorldMtx(RPGrpModel* pModel); // at 0x14

    void Load(const char* pName);
    /**
     * @brief Creates the color animation, which fades the model out
     */
    RPGrpModelAnm* LoadColorAnm(u16 handle, const char* pName);
    void Reset();
    RPGrpModelAnm* GetModelAnm() const;
    /**
     * @brief Makes the pieces fly away from the ball
     */
    void Break(RPTnsBall* pBall);
    /**
     * @brief Fits the effect texture to the orientation
     */
    void CalcEffectMtx();
    /**
     * @brief Places the model
     */
    void SetTransform(const nw4r::math::VEC3& rPos, const RPUtlDir& rDir);

public:
    RPTnsTargetPiece* mpPieces; // at 0x48
    int mPieceNum;              // at 0x4C
    int mState;                 // at 0x50
};

/**
 * @brief One target on the wall
 */
class RPTnsTargetBoard {
public:
    enum EState {
        EState_Idle,
        EState_Active,
        EState_Break,
    };

    enum EModel {
        EModel_Whole,
        EModel_BreakCenter,
        EModel_BreakEdge,

        EModel_Max
    };

public:
    RPTnsTargetBoard();

    void LoadResource();
    void Reset();
    RPTnsTargetModel* GetModel(EModel model) const {
        return &mpModels[model];
    }
    void SetPos(const nw4r::math::VEC3& rPos);
    /**
     * @brief Updates the model, and fades the pieces out
     */
    void Calc();

    /**
     * @brief Collides a ball with the target
     *
     * @param pBall Ball
     * @param isReal Whether this is not a prediction
     */
    void CollideBall(RPTnsBall* pBall, BOOL isReal);

    /**
     * @brief Tests whether a ball can hit the target
     */
    bool IsHittable() const {
        bool isIdle = mState == EState_Idle;
        bool isActive = mState == EState_Active;
        return isIdle | isActive;
    }

private:
    void CalcState();
    void Break(RPTnsBall* pBall);

public:
    RPTnsTarget* mpOwner;       // at 0x0
    f32 mAlpha;                 // at 0x4
    int mState;                 // at 0x8
    nw4r::math::VEC3 mPos;      // at 0xC
    int mTimer;                 // at 0x18, frames until the pieces fade
    RPTnsTargetModel* mpModels; // at 0x1C
    RPTnsTargetModel* mpModel;  // at 0x20
};

/**
 * @brief Targets of the wall training
 */
class RPTnsTarget : public RPTnsObjBase {
public:
    enum { cBoardNum = 10 };

public:
    RPTnsTarget();
    virtual ~RPTnsTarget() {} // at 0x8

    virtual void OnReset();                                 // at 0xC
    virtual void LoadResource();                            // at 0x10
    virtual void SubCalc();                                 // at 0x18
    virtual void Calc();                                    // at 0x1C
    virtual void CalcModel();                               // at 0x24
    virtual void CollideBall(RPTnsBall* pBall, int isReal); // at 0x34

    /**
     * @brief Places the next target, at a random position
     */
    void PlaceNext();
    /**
     * @brief Halves the area where the next target can appear (after a miss)
     */
    void ReduceRange();

public:
    RPTnsObjPool<RPTnsTargetBoard>* mpPool; // at 0x8
    nw4r::math::VEC3 mPos;                  // at 0xC, last target
    f32 mRange;                             // at 0x18
};

//! @}

#endif
