#ifndef RP_SPORTS_BOX_SANDBAG_H
#define RP_SPORTS_BOX_SANDBAG_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/IRPGrpModelCallback.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPSports/RPBoxScene/RPBoxTraining.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_6.h>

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
 */
class RPBoxSandbag : public RP_DEBUG_STUB_6, public RPBoxTraining {
public:
    class Bag;

    //! Number of sandbags
    static const int BAG_MAX = 4;

    enum EState {
        EState_Wait,
        EState_Play,
        EState_Finish,
    };

    /**
     * @brief States of the boxer guide
     */
    enum EGuide {
        EGuide_0,
        EGuide_1,
        EGuide_2,
        EGuide_3,
    };

public:
    RPBoxSandbag();
    virtual ~RPBoxSandbag(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual void VF_0x18(); // at 0x18
    virtual void VF_0x1C(); // at 0x1C
    virtual void VF_0x20(); // at 0x20
    virtual void VF_0x24(); // at 0x24

    virtual void Start() { // at 0xC
        mStateMgr.ChangeState(EState_Play);
    }
    virtual void Finish() { // at 0x10
        mStateMgr.ChangeState(EState_Finish);
    }
    virtual BOOL IsFinish(); // at 0x14

    /**
     * @brief Gets the position of the current sandbag
     *
     * @return Whether there is one
     */
    BOOL GetBagPos(nw4r::math::VEC3* pPos) const;

    /**
     * @brief Tests whether the guide has just changed
     */
    BOOL IsGuideChange() const {
        return 0.0f == mGuideMgr.GetFrame();
    }

    void UserDraw();

    void CalcCollision();
    /**
     * @brief Checks the sandbags against a boxer
     */
    void CollideBoxer(RPBoxBoxer* pBoxer);
    /**
     * @brief Checks the sandbags against the ring
     */
    void CollideField(RPBoxField* pField);
    /**
     * @brief Checks the sandbags against each other
     */
    void CollideBags();
    void ApplyCollision();

    void UpdateScore() {
        mScore = mPoints = mCount;
    }

public:
    Bag* mpBags[BAG_MAX];             // at 0x20
    Bag* mpCurrent;                   // at 0x30
    GXColor mShadowColor;             // at 0x34
    RPBoxStateMgr<EState> mStateMgr;  // at 0x38
    RPBoxStateMgr<EGuide> mGuideMgr;  // at 0x58

    // NOTE: The order of the virtual tables needs the classes nested like this,
    // each after the states of the outer class.
    /**
     * @brief One sandbag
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
            EState_Hide,
            EState_Wait,
            EState_Hang,
            EState_Vanish,
            EState_Break,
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
            u16 waitFrame; // at 0x0
            u16 downFrame; // at 0x2
            f32 x;         // at 0x4
            int type;      // at 0x8
        };

        /**
         * @brief Point of the chain
         */
        struct Chain {
            nw4r::math::VEC3 pos; // at 0x0
            nw4r::math::VEC3 vel; // at 0xC
            f32 length;           // at 0x18
        };

    public:
        //! Number of the bag that an arm hit last, only written. The name and the
        //! class are guesses: by the order of .sbss it is in a file between
        //! RPBoxGlove and RPBoxLeg.
        static u16 sHitNo;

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

        /**
         * @brief Gets the point that hangs on the chain
         */
        void GetTopPos(nw4r::math::VEC3* pPos) const;

        // NOTE: Guessed getter, the registers in IsFree need the local
        EState GetState() const {
            EState state = mStateMgr.GetState();
            return state;
        }

        /**
         * @brief Tests whether the bag can take part
         */
        BOOL IsShown() const {
            return mStateMgr.GetState() != EState_Hide &&
                   mStateMgr.GetState() != EState_Wait;
        }
        /**
         * @brief Tests whether the bag can be used again
         */
        BOOL IsFree() const {
            return GetState() == EState_Hide &&
                   mStateMgr.GetNextState() == static_cast<EState>(-1);
        }
        bool IsAlive() const {
            return mLife > 0.0f;
        }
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
        BOOL IsFall() const {
            return mStateMgr.GetState() == EState_Break ||
                   mStateMgr.GetNextState() == EState_Break ||
                   mStateMgr.GetState() == EState_Vanish;
        }

        f32 GetLifeRatio() const;
        f32 GetLastLifeRatio() const;

    public:
        u8 mNo;                                    // at 0x8
        RPBoxSandbag* mpParent;                    // at 0xC
        RPGrpModel* mpModels[TYPE_MAX][EModel_Max]; // at 0x10
        RPGrpShadowTexture* mpShadow;              // at 0x28
        RPBoxStateMgr<EState> mStateMgr;           // at 0x2C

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
            u8 mNo;                      // at 0x68
        };

        /**
         * @brief Collision sphere of a sandbag
         */
        class Collider : public ColliderBase {
        public:
            Collider(RPUtlRigidCollider* pRigid, Bag* pBag, u8 no)
                : ColliderBase(pRigid, pBag, no) {}

            virtual void VF_0xC();
            virtual void OnHit(RPUtlCollider* pOther,
                               const RPUtlColliderHit* pHit, f32 step);
        };

    public:
        RPBoxSpring* mpSprings[SPRING_MAX];        // at 0x4C
        RPUtlRigid* mpAnchor;                      // at 0x54
        char unk58[0x88 - 0x58];
        RPUtlRigidCollider* mpRigid;               // at 0x88
        Arg mArg;                                  // at 0x8C
        int mModel;                                // at 0x98, see EModel
        f32 mLife;                                 // at 0x9C
        f32 mLastLife;                             // at 0xA0
        f32 mDamageRate;                           // at 0xA4
        f32 mHeight;                               // at 0xA8, 0 when it is down
        char unkAC[0xB8 - 0xAC];
        f32 mAlpha;                                // at 0xB8
        Chain mChains[CHAIN_MAX];                  // at 0xBC
    };

public:
    int mLevel;                       // at 0x78
    u16 mBreakNum;                    // at 0x7C
    u16 unk7E;                        // at 0x7E
    char unk80[0xA0 - 0x80];
    RPBoxLifeRing* mpLifeRing;        // at 0xA0
    u16 mLifeRingTimer;               // at 0xA4
};

typedef RPBoxSandbag::Bag RPBoxSandbagBag;
typedef RPBoxSandbag::Bag::Collider RPBoxSandbagCollider;

//! @}

#endif
