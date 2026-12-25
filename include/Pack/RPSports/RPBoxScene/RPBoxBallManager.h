#ifndef RP_SPORTS_BOX_BALL_MANAGER_H
#define RP_SPORTS_BOX_BALL_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RPUtlDohObjBase.h>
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
 * @brief Runs the dodging training, where the trainer throws balls
 * @details Owned by RPBoxObjManager. The trainer is the second boxer.
 * RPBoxGlove plays mMotion for it, and the balls stay in its hands until the
 * motion throws them.
 *
 * A pattern is a list of throws. The level chooses the pattern, and rises with
 * the score. Most throws aim at the place to which the player leans. A dodged
 * ball gives a point, a ball that hits the player takes one.
 */
class RPBoxBallManager : public RPUtlDohObjBase, public RPBoxTraining {
public:
    class Ball;
    class BallCollider;

    /**
     * @brief State
     */
    enum EState {
        EState_Wait,   //!< Before the start
        EState_Start,  //!< Lasts one frame
        EState_Select, //!< Picks the next pattern
        EState_Throw,  //!< The trainer moves until it throws
        EState_Rest,   //!< Pause after the throw
        EState_Finish, //!< The time is over, no more throws and points
    };

    enum {
        EFlag_Voice = 1 << 0, //!< The voice of this throw has played
    };

    /**
     * @brief Where a throw goes, see SelectThrow
     */
    enum EThrow {
        EThrow_End,        //!< The pattern is over
        EThrow_Near,       //!< Column of the player, or one beside it
        EThrow_Again,      //!< Fast, near the last ball
        EThrow_Player,     //!< Column of the player
        EThrow_Pair,       //!< Two balls, random pair of columns
        EThrow_PairPlayer, //!< Two balls, on the side of the player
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
        int kind;      // at 0x0, see EThrow
        f32 speedRate; // at 0x4, for the motion of the trainer
        f32 power;     // at 0x8, for the ball
    };

public:
    RPBoxBallManager();
    virtual ~RPBoxBallManager(); // at 0x8

    virtual void Create();       // at 0xC
    virtual void LoadResource(); // at 0x10
    virtual void Reset();        // at 0x14
    virtual void Calc();         // at 0x18
    virtual void CalcPhysics();  // at 0x1C
    virtual void Entry();        // at 0x20

    virtual void Start() { // at 0xC
        mStateMgr.ChangeState(EState_Start);
    }
    virtual void Finish() { // at 0x10
        mStateMgr.ChangeState(EState_Finish);
    }
    virtual BOOL IsFinish(); // at 0x14

    void CalcCollision();
    void CollideBoxer(RPBoxBoxer* pBoxer);
    void CollideField(RPBoxField* pField);
    void CollideBalls();
    void ApplyCollision();

    void OnPass();

    void SetHandMtx(u8 hand, const nw4r::math::MTX34& rMtx) {
        PSMTXCopy(rMtx, mHandMtx[hand]);
    }

    bool IsFinishState() const {
        return mStateMgr.GetState() == EState_Finish;
    }

private:
    void StartBalls() DECOMP_DONT_INLINE;
    BOOL SelectThrow();
    void SelectPattern();

    void ResetMotion() {
        mIsMotionChange = true;
        mMotion = 0;
        mSpeed = 1.0f;
    }

public:
    u8 mFlags;                       // at 0x20
    Ball* mpBalls[BALL_MAX];         // at 0x24
    RPBoxStateMgr<EState> mStateMgr; // at 0x224

    // NOTE: The order of the virtual tables needs these classes inside the
    // manager, after its states.
    /**
     * @brief One ball of the training
     */
    class Ball {
    public:
        /**
         * @brief State
         */
        enum EState {
            EState_Hide,
            EState_Wait, //!< In the hand of the trainer
            EState_Fly,
        };

        /**
         * @brief What has happened to the ball since the throw
         */
        enum EResult {
            EResult_None,
            EResult_HitBoxer, //!< Hit the player
            EResult_Bounced,  //!< Hit the gym after one of the other results
            EResult_Dodged,   //!< Went past the player
        };

        /**
         * @brief What the ball touched in this frame
         */
        enum EHitFlag {
            EHitFlag_Boxer = 1 << 0, //!< Any part of the player
            EHitFlag_Gym = 1 << 1,   //!< RPBoxField or the wall at the back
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
            //! -1 for a hand without a ball. Any other number means the same
            s16 type;     // at 0x0
            f32 power;    // at 0x4
            u8 gridX;     // at 0x8, column, 0 to 4 along X of the trainer
            u8 gridY;     // at 0x9, row, always 0
            u8 side;      // at 0xA, hand of the trainer
            bool canHide; // at 0xB, flies on and disappears, or comes back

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

        /**
         * @brief Lets the ball go
         */
        void Throw() {
            mStateMgr.ChangeState(EState_Fly);
            mHitFlags = 0;
        }

    public:
        u8 mNo;                          // at 0x0
        int mType;                       // at 0x4, always EType_Tennis
        RPBoxBallManager* mpManager;     // at 0x8
        u8 mAnmFrame;                    // at 0xC, frame that picks a texture
        RPGrpModel* mpModel;             // at 0x10
        RPGrpModel* mpShadow;            // at 0x14
        RPUtlRigid* mpRigid;             // at 0x18
        RPSysEffect* mpTail;             // at 0x1C
        BallCollider* mpCollider;        // at 0x20
        RPBoxStateMgr<EState> mStateMgr; // at 0x24
        Arg mArg;                        // at 0x44
        u16 mHitFlags;                   // at 0x50, see EHitFlag
        bool mIsVisible;                 // at 0x52
        bool mCanCollide;                // at 0x53, with the player
        bool mWasHit;                    // at 0x54, has touched something
        int mResult;                     // at 0x58, see EResult
        //! How straight it hit the player, 1 is straight, 0 does not count
        f32 mHitRatio;                   // at 0x5C
    };

    /**
     * @brief Collision sphere of a ball
     */
    class BallCollider : public RPUtlCollider {
    public:
        BallCollider(Ball* pBall);

        virtual void CreateUserData();
        virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                           f32 step);

    private:
        Ball* mpBall; // at 0x60
    };

public:
    u8 mLevel;                            // at 0x244
    Throw mThrows[THROW_MAX];             // at 0x248, pattern
    Ball::Arg mArgs[HAND_MAX];            // at 0x278, balls of this throw
    Ball* mpHandBalls[HAND_MAX];          // at 0x290
    nw4r::math::MTX34 mHandMtx[HAND_MAX]; // at 0x298, hands of the trainer
    nw4r::math::VEC3 mHandPos[HAND_MAX];  // at 0x2F8
    //! Z axis of each hand, turned around for the left one
    nw4r::math::VEC3 mHandDir[HAND_MAX];  // at 0x310
    u8 mThrowNo;                          // at 0x328, next one of mThrows
    u16 mSelectFrame;                     // at 0x32A, 0 whenever it is read
    //! Pause after the throw, without LevelParam::restFrame
    u16 mRestFrame;                       // at 0x32C
    u16 mNextBall;                        // at 0x32E, first one to try
    f32 mPlayerX;                         // at 0x330, player's lean, -1 to 1
    char unk334[0x336 - 0x334];           // at 0x334, unused
    u16 mPassSeTimer;                     // at 0x336, frames to the next sound
    f32 mSpeed;                           // at 0x338, of the motion
    //! Motion of the trainer: 0 waits, 1 to 5 throw one ball, 6 and 7 throw two
    int mMotion;                          // at 0x33C
    bool mIsMotionChange;                 // at 0x340, starts in this frame
};

typedef RPBoxBallManager::Ball RPBoxBall;
typedef RPBoxBallManager::BallCollider RPBoxBallCollider;

//! @}

#endif
