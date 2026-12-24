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
 * @brief One piece of a target model, which flies away when the target breaks
 */
class RPTnsTargetPiece {
public:
    RPTnsTargetPiece();

    void Reset();
    void Calc();
    void Break(RPTnsBall* pBall);

public:
    nw4r::math::VEC3 mPos;             // at 0x0
    nw4r::math::VEC3 mVelocity;        // at 0xC
    RPUtlDir mDir;                     // at 0x18
    nw4r::math::VEC3 mAngularVelocity; // at 0x3C, axis times speed
    u16 mJoint;                        // at 0x48, joint of the model
};

/**
 * @brief Model of a target, either whole or in pieces
 *
 * @details A whole target counts as one piece. RPTnsTargetBoard owns one model
 * of each kind.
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
    RPGrpModelAnm* LoadColorAnm(u16 handle, const char* pName);
    void Reset();
    RPGrpModelAnm* GetModelAnm() const;
    void Break(RPTnsBall* pBall);
    void CalcEffectMtx();
    void SetTransform(const nw4r::math::VEC3& rPos, const RPUtlDir& rDir);

public:
    RPTnsTargetPiece* mpPieces; // at 0x48
    int mPieceNum;              // at 0x4C
    int mState;                 // at 0x50, see EState
};

/**
 * @brief One target in front of the wall, in the pool of RPTnsTarget
 */
class RPTnsTargetBoard {
public:
    enum EState {
        EState_Idle,   //!< Waits for a ball
        EState_Active, //!< Never set. It behaves like EState_Idle
        EState_Break,  //!< The pieces fly away and fade out
    };

    enum EModel {
        EModel_Whole,
        EModel_BreakCenter, //!< Pieces after a hit near the center
        EModel_BreakEdge,   //!< Pieces after a hit further out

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
    void Calc();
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
    f32 mAlpha;                 // at 0x4, opacity of the pieces (0-1)
    int mState;                 // at 0x8, see EState
    nw4r::math::VEC3 mPos;      // at 0xC
    int mTimer;                 // at 0x18, frames until the pieces fade
    RPTnsTargetModel* mpModels; // at 0x1C, by EModel
    RPTnsTargetModel* mpModel;  // at 0x20, the visible one
};

/**
 * @brief Targets of the wall training ("Target Practice")
 *
 * @details RPTnsObjManager owns this object. RPTnsRuleKabeuchi asks for the
 * next target after a hit.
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

    void PlaceNext();
    void ReduceRange();

public:
    RPTnsObjPool<RPTnsTargetBoard>* mpPool; // at 0x8
    nw4r::math::VEC3 mPos;                  // at 0xC, of the last target
    f32 mRange;                             // at 0x18, of the X position
};

//! @}

#endif
