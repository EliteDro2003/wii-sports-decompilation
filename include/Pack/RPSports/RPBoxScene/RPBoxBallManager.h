#ifndef RP_SPORTS_BOX_BALL_MANAGER_H
#define RP_SPORTS_BOX_BALL_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_6.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPSports/RPBoxScene/RPBoxTraining.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;
class RPBoxField;
class RPGrpModel;
class RPSysEffect;

// NOTE: Only the class name RPBoxBallManager is official (from the unit name).
// The rest are guesses.

/**
 * @brief Runs the ball throwing training
 */
class RPBoxBallManager : public RP_DEBUG_STUB_6, public RPBoxTraining {
public:
    class Ball;
    class BallCollider;

    enum EState {
        EState_Wait,
        EState_Start,
        EState_Select,
        EState_Throw,
        EState_Rest,
        EState_Finish,
    };

    //! Number of balls
    static const int BALL_MAX = 128;
    //! Number of hands that throw
    static const int HAND_MAX = 2;
    //! Number of throws in a pattern
    static const int THROW_MAX = 4;

    /**
     * @brief One throw of a pattern
     */
    struct Throw {
        int kind;      // at 0x0
        f32 speedRate; // at 0x4
        f32 power;     // at 0x8
    };

public:
    RPBoxBallManager();
    virtual ~RPBoxBallManager(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual void VF_0x18(); // at 0x18
    virtual void VF_0x1C(); // at 0x1C
    virtual void VF_0x20(); // at 0x20

    virtual void Start() { // at 0xC
        mStateMgr.ChangeState(EState_Start);
    }
    virtual void Finish() { // at 0x10
        mStateMgr.ChangeState(EState_Finish);
    }
    virtual BOOL IsFinish(); // at 0x14

    void CalcCollision();
    /**
     * @brief Checks the balls against a boxer
     */
    void CollideBoxer(RPBoxBoxer* pBoxer);
    /**
     * @brief Checks the balls against the ring
     */
    void CollideField(RPBoxField* pField);
    /**
     * @brief Checks the balls against each other, in the last step only
     */
    void CollideBalls();
    void ApplyCollision();

    /**
     * @brief Counts a ball that nobody hit
     */
    void OnPass();

    void SetHandMtx(u8 hand, const nw4r::math::MTX34& rMtx) {
        PSMTXCopy(rMtx, mHandMtx[hand]);
    }

    bool IsFinishState() const {
        return mStateMgr.GetState() == EState_Finish;
    }

private:
    /**
     * @brief Readies a ball for each hand that throws
     */
    void StartBalls() DECOMP_DONT_INLINE;
    /**
     * @brief Selects the next throw of the pattern
     *
     * @return FALSE when the pattern is over
     */
    BOOL SelectThrow();
    void SelectPattern();

    void ResetMotion() {
        mIsMotionChange = true;
        mMotion = 0;
        mSpeed = 1.0f;
    }

public:
    u8 mFlags;                          // at 0x20
    Ball* mpBalls[BALL_MAX];       // at 0x24
    RPBoxStateMgr<EState> mStateMgr;    // at 0x224

    // NOTE: The order of the virtual tables needs these classes inside the
    // manager, after its states.
    /**
     * @brief One ball of the ball throwing training
     */
    class Ball {
    public:
        enum EState {
            EState_Hide,
            EState_Wait, // In the hand of the thrower
            EState_Fly,
        };

        enum EResult {
            EResult_None,
            EResult_Punched,
            EResult_HitBody,
            EResult_Passed,
        };

        enum EHitFlag {
            EHitFlag_Punch = 1 << 0,
            EHitFlag_Body = 1 << 1,
        };

        //! Ball types, only the first one is used
        enum EType {
            EType_Tennis,
            EType_Baseball,
            EType_Golf,
            EType_Bowling,
            EType_PingPong,
            EType_Basketball,
            EType_Max
        };

        /**
         * @brief How to throw a ball
         */
        struct Arg {
            s16 type;     // at 0x0, a random number that nothing reads, or -1
            f32 power;    // at 0x4
            u8 gridX;     // at 0x8
            u8 gridY;     // at 0x9
            u8 side;      // at 0xA
            bool canHide; // at 0xB

            void Set(f32 type_, int side_, int gridX_, int gridY_, f32 power_) {
                type = type_;
                side = side_;
                gridX = gridX_;
                gridY = gridY_;
                power = power_;
            }
        };

    public:
        Ball(RPBoxBallManager* pManager, u8 no);

        void LoadResource();
        void Reset();

        void Start(const Arg& rArg);
        void Calc();
        void Entry();

        void AddGravity();
        void CalcCollision();
        void CollideBoxer(RPBoxBoxer* pBoxer) DECOMP_DONT_INLINE;
        void ApplyCollision();

        BOOL IsShown() const {
            return mStateMgr.GetState() == EState_Wait ||
                   mStateMgr.GetState() == EState_Fly;
        }
        BOOL IsActive() const {
            return IsShown() || mStateMgr.GetNextState() == EState_Wait;
        }
        BOOL IsFly() const {
            return mStateMgr.GetState() == EState_Fly;
        }

        /**
         * @brief Tests whether the ball got past the boxer
         */
        BOOL IsBehindBoxer() const {
            return mpRigid->mPos.z >= -22.0f;
        }

        void Throw() {
            mStateMgr.ChangeState(EState_Fly);
            mHitFlags = 0;
        }

    public:
        u8 mNo;                          // at 0x0
        int mType;                       // at 0x4
        RPBoxBallManager* mpManager;     // at 0x8
        u8 mAnmFrame;                    // at 0xC
        RPGrpModel* mpModel;             // at 0x10
        RPGrpModel* mpShadow;            // at 0x14
        RPUtlRigid* mpRigid;             // at 0x18
        RPSysEffect* mpTail;             // at 0x1C
        BallCollider* mpCollider;   // at 0x20
        RPBoxStateMgr<EState> mStateMgr; // at 0x24
        Arg mArg;                        // at 0x44
        u16 mHitFlags;                   // at 0x50
        bool mIsVisible;                 // at 0x52
        bool mCanCollide;                // at 0x53
        bool mWasHit;                    // at 0x54
        int mResult;                     // at 0x58
        f32 mPunchRatio;                 // at 0x5C, how straight the punch hit
    };

    /**
     * @brief Collision sphere of a ball
     */
    class BallCollider : public RPUtlCollider {
    public:
        BallCollider(Ball* pBall);

        virtual void VF_0xC();
        virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                           f32 step);

    private:
        Ball* mpBall; // at 0x60
    };

public:
    u8 mLevel;                          // at 0x244
    Throw mThrows[THROW_MAX];           // at 0x248
    Ball::Arg mArgs[HAND_MAX];     // at 0x278
    Ball* mpHandBalls[HAND_MAX];   // at 0x290
    nw4r::math::MTX34 mHandMtx[HAND_MAX]; // at 0x298
    nw4r::math::VEC3 mHandPos[HAND_MAX]; // at 0x2F8
    nw4r::math::VEC3 mHandDir[HAND_MAX]; // at 0x310
    u8 mThrowNo;                        // at 0x328
    u16 mSelectFrame;                   // at 0x32A
    u16 mRestFrame;                     // at 0x32C
    u16 mNextBall;                      // at 0x32E
    f32 mPlayerX;                       // at 0x330, from -1 to 1
    char unk334[0x336 - 0x334];
    u16 mPassSeTimer;     // at 0x336
    f32 mSpeed;           // at 0x338, of the motion
    int mMotion;          // at 0x33C, of the thrower
    bool mIsMotionChange; // at 0x340
};

typedef RPBoxBallManager::Ball RPBoxBall;
typedef RPBoxBallManager::BallCollider RPBoxBallCollider;

//! @}

#endif
