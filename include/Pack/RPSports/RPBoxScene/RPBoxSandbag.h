#ifndef RP_SPORTS_BOX_SANDBAG_H
#define RP_SPORTS_BOX_SANDBAG_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/IRPGrpModelCallback.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPSports/RPBoxScene/RPBoxTraining.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RPUtlDohObjBase.h>

#include <nw4r/math.h>

#include <revolution/GX.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxField;
class RPBoxLifeRing;
class RPBoxSandbag;
class RPBoxSpring;
class RPGrpModel;
class RPGrpShadowTexture;

// NOTE: Only the name RPBoxSandbag is official (from the unit name). The rest
// are guesses.

/**
 * @brief Runs the sandbag training
 * @details RPBoxObjManager owns it and turns it on in RPBoxMain::EMode_Sandbag.
 * One sandbag at a time comes down on a chain. When it breaks it flies away and
 * vanishes, and the next one comes down. The score is the number of broken
 * sandbags. The more there are, the further from the center the next ones can
 * come down.
 *
 * It also picks the motion of the trainer.
 */
class RPBoxSandbag : public RPUtlDohObjBase, public RPBoxTraining {
public:
    class Bag;

    //! Number of sandbags
    static const int BAG_MAX = 4;

    enum EState {
        EState_Wait,   //!< Before the training starts
        EState_Play,
        EState_Finish, //!< The time is over
    };

    /**
     * @brief Motions of the trainer, see SANDBAG_ANMS in RPBoxGlove.cpp
     */
    enum ETrainer {
        ETrainer_Wait,
        ETrainer_Nod,    //!< After a punch that hits something
        ETrainer_Weave,  //!< After ETrainer_Shadow, when the player punches
        ETrainer_Shadow, //!< Shadow boxing, while the player does not punch
    };

public:
    RPBoxSandbag();
    virtual ~RPBoxSandbag(); // at 0x8

    virtual void Create();       // at 0xC
    virtual void LoadResource(); // at 0x10
    virtual void Reset();        // at 0x14
    virtual void Calc();         // at 0x18
    virtual void CalcPhysics();  // at 0x1C
    virtual void Entry();        // at 0x20
    virtual void Exit();         // at 0x24

    virtual void Start() { // at 0xC
        mStateMgr.ChangeState(EState_Play);
    }
    virtual void Finish() { // at 0x10
        mStateMgr.ChangeState(EState_Finish);
    }
    virtual BOOL IsFinish(); // at 0x14

    BOOL GetBagPos(nw4r::math::VEC3* pPos) const;

    /**
     * @brief Tests whether the motion of the trainer has just changed
     */
    BOOL IsTrainerChange() const {
        return 0.0f == mTrainerMgr.GetFrame();
    }

    void UserDraw();

    void CalcCollision();
    void CollideBoxer(RPBoxBoxer* pBoxer);
    void CollideField(RPBoxField* pField);
    void CollideBags();
    void ApplyCollision();

    void UpdateScore() {
        mScore = mPoints = mCount;
    }

public:
    Bag* mpBags[BAG_MAX];                // at 0x20
    Bag* mpCurrent;                      // at 0x30, bag to hit, or NULL
    GXColor mShadowColor;                // at 0x34
    RPBoxStateMgr<EState> mStateMgr;     // at 0x38
    RPBoxStateMgr<ETrainer> mTrainerMgr; // at 0x58

    // NOTE: The order of the virtual tables needs the classes nested like this,
    // each after the states of the outer class.
    /**
     * @brief One sandbag
     * @details A rigid body with four collision spheres. Two springs hold it to
     * an anchor above it. The chain between them is only for the eye. When the
     * bag breaks, the springs let go, and the chain falls down with it.
     */
    class Bag : public IRPGrpModelCallback, public RPBoxHitTarget {
    public:
        //! Number of kinds of sandbags
        static const int TYPE_MAX = 3;
        //! Number of collision spheres
        static const int SPHERE_MAX = 4;
        //! Number of springs that hold the bag
        static const int SPRING_MAX = 2;
        //! Number of points of the chain
        static const int CHAIN_MAX = 3;

        enum EState {
            EState_Hide,   //!< Free for a new start
            EState_Wait,   //!< Started, but not shown yet
            EState_Hang,   //!< Comes down and hangs on the chain
            EState_Vanish, //!< Fades out, after EState_Break
            EState_Break,  //!< Has just been broken and flies away
        };

        enum EModel {
            EModel_Opaque,
            EModel_Alpha, //!< Shown while the bag vanishes

            EModel_Max
        };

        /**
         * @brief Settings of a new bag
         */
        struct Arg {
            u16 waitFrame; // at 0x0, frames until the bag comes down
            u16 downFrame; // at 0x2, has no effect, see Calc
            f32 x;         // at 0x4
            int type;      // at 0x8, index into MODEL_NAMES
        };

        /**
         * @brief Point of the chain
         */
        struct Chain {
            nw4r::math::VEC3 pos; // at 0x0
            nw4r::math::VEC3 vel; // at 0xC
            f32 length;           // at 0x18, only set
        };

    public:
        //! Collision sphere that a punch touched last, only written. The class
        //! is a guess.
        static u16 sHitSphere;

    public:
        Bag(RPBoxSandbag* pParent, u8 no);
        virtual ~Bag() {} // at 0x8

        virtual void EditWorldMtx(RPGrpModel* pModel); // at 0x14

        virtual BOOL Hit(const RPBoxPunchHit* pPunch, f32 linRate, f32 angRate);
        virtual void GetTarget(nw4r::math::VEC3* pOffset,
                               const nw4r::math::VEC3& rPos,
                               const nw4r::math::VEC3& rDir);

        void LoadResource();
        void Reset();
        void Start(const Arg& rArg);
        void Calc();
        void CalcCollision();
        void Entry();
        void DrawShadow();
        void ApplyCollision();
        void CollideBoxer(RPBoxBoxer* pBoxer);

        void GetTopPos(nw4r::math::VEC3* pPos) const;

        // MATCH: IsFree needs the local
        EState GetState() const {
            EState state = mStateMgr.GetState();
            return state;
        }

        /**
         * @brief Tests whether the bag is drawn, moves and collides
         */
        BOOL IsShown() const {
            return mStateMgr.GetState() != EState_Hide &&
                   mStateMgr.GetState() != EState_Wait;
        }
        /**
         * @brief Tests whether the bag can start again
         */
        BOOL IsFree() const {
            return GetState() == EState_Hide &&
                   mStateMgr.GetNextState() == static_cast<EState>(-1);
        }
        bool IsAlive() const {
            return mLife > 0.0f;
        }
        /**
         * @brief Tests whether the bag is not in EState_Break
         */
        BOOL IsWhole() const {
            return mStateMgr.GetState() != EState_Break &&
                   mStateMgr.GetNextState() != EState_Break;
        }
        /**
         * @brief Tests whether the chain still holds the bag
         */
        BOOL IsHang() const {
            return IsWhole() && mStateMgr.GetState() != EState_Vanish;
        }
        /**
         * @brief Tests whether the bag is broken and off the chain
         */
        BOOL IsFall() const {
            return mStateMgr.GetState() == EState_Break ||
                   mStateMgr.GetNextState() == EState_Break ||
                   mStateMgr.GetState() == EState_Vanish;
        }

        f32 GetLifeRatio() const;
        f32 GetLastLifeRatio() const;

    public:
        u8 mNo;                                     // at 0x8
        RPBoxSandbag* mpParent;                     // at 0xC
        RPGrpModel* mpModels[TYPE_MAX][EModel_Max]; // at 0x10
        RPGrpShadowTexture* mpShadow;               // at 0x28
        RPBoxStateMgr<EState> mStateMgr;            // at 0x2C

        /**
         * @brief Members of Collider
         * @details The original sets the members before the virtual table, so
         * they are in a base class. Its own table is not in the game.
         */
        class ColliderBase : public RPUtlCollider {
        public:
            ColliderBase(RPUtlRigidCollider* pRigid, Bag* pBag, u8 no)
                : mpRigid(pRigid), mpBag(pBag), mNo(no) {}

        protected:
            RPUtlRigidCollider* mpRigid; // at 0x60
            Bag* mpBag;                  // at 0x64
            u8 mNo;                      // at 0x68, number of the sphere
        };

        /**
         * @brief Collision sphere of a sandbag
         */
        class Collider : public ColliderBase {
        public:
            Collider(RPUtlRigidCollider* pRigid, Bag* pBag, u8 no)
                : ColliderBase(pRigid, pBag, no) {}

            virtual void CreateUserData();
            virtual void OnHit(RPUtlCollider* pOther,
                               const RPUtlColliderHit* pHit, f32 step);
        };

    public:
        RPBoxSpring* mpSprings[SPRING_MAX]; // at 0x4C
        RPUtlRigid* mpAnchor;               // at 0x54, upper end of the chain
        char unk58[0x88 - 0x58];            // at 0x58, never used
        RPUtlRigidCollider* mpRigid;        // at 0x88
        Arg mArg;                           // at 0x8C
        int mModel;                         // at 0x98, see EModel
        f32 mLife;                          // at 0x9C, see LIFE_MAX
        f32 mLastLife;                      // at 0xA0, in the last frame
        f32 mDamageRate;                    // at 0xA4, always 1, see Hit
        f32 mHeight;                        // at 0xA8, 0 when it is down
        char unkAC[0xB8 - 0xAC];            // at 0xAC, never used
        f32 mAlpha;                         // at 0xB8
        Chain mChains[CHAIN_MAX];           // at 0xBC, from the anchor down
    };

public:
    int mLevel;                // at 0x78, index into LEVELS
    u16 mBreakNum;             // at 0x7C, broken bags, picks the next type
    u16 unk7E;                 // at 0x7E, set to 0, never read
    char unk80[0xA0 - 0x80];   // at 0x80, never used
    RPBoxLifeRing* mpLifeRing; // at 0xA0, life of mpCurrent
    u16 mLifeRingTimer;        // at 0xA4, frames until the ring goes away
};

typedef RPBoxSandbag::Bag RPBoxSandbagBag;
typedef RPBoxSandbag::Bag::Collider RPBoxSandbagCollider;

//! @}

#endif
