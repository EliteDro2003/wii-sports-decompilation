#ifndef RP_SPORTS_BOX_FIELD_H
#define RP_SPORTS_BOX_FIELD_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/IRPGrpModelCallback.h>
#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelRecord.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_6.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;
class RPGrpCaptureTexture;

// NOTE: Only the class name RPBoxField is official (from the unit name). The
// rest are guesses.

/**
 * @brief Boxing ring and its surroundings
 */
class RPBoxField : public RP_DEBUG_STUB_6 {
public:
    /**
     * @brief Place of the match
     */
    enum EType {
        EType_Ring,
        EType_Gym, //!< Training modes
    };

    /**
     * @brief Models, in the order of mpModels
     */
    enum EModel {
        EModel_Ring,
        EModel_Hall,
        EModel_Light,
        EModel_CornerB,
        EModel_CornerR,
        EModel_CornerW1,
        EModel_CornerW2,
        EModel_Gym,

        EModel_Max
    };

    /**
     * @brief What the big screen of the hall shows
     */
    enum EScreen {
        EScreen_Capture, //!< View of the ring
        EScreen_Movie,   //!< Animation
    };

    /**
     * @brief Bits of mFlags
     */
    enum {
        EFlag_Capture = 1 << 2, //!< The big screen needs a view of the ring
    };

    //! Sides of the ring
    static const int ROPE_MAX = 4;
    //! Walls of the gym, with the ceiling
    static const int WALL_MAX = 5;
    //! Corners of the ring
    static const int CORNER_MAX = 4;
    //! Animations of the big screen
    static const int MOVIE_MAX = 5;

public:
    class Collider;
    class Rope;

public:
    RPBoxField();
    virtual ~RPBoxField(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual void VF_0x18(); // at 0x18
    virtual void VF_0x1C(); // at 0x1C
    virtual void VF_0x20(); // at 0x20
    virtual void VF_0x24(); // at 0x24

    /**
     * @brief Stores the ropes in the replay buffers
     */
    void StoreReplay(u16 index);
    /**
     * @brief Takes the ropes from the replay buffers
     */
    void ApplyReplay(f32 index);

    /**
     * @brief Draws the field in the user draw pass
     */
    void UserDraw();

    /**
     * @brief Tests whether the view that shows every second frame is needed
     */
    BOOL IsDrawCapture() const;

    /**
     * @brief Checks the ropes against the boxers
     */
    void CalcCollision();
    void ApplyCollision();
    /**
     * @brief Checks a rigid body against the floor and the ropes
     */
    void CollideRigid(RPUtlRigidCollider* pRigid);
    /**
     * @brief Checks a sphere against the floor and the walls
     */
    void CollideSphere(RPUtlCollider* pCollider);
    /**
     * @brief Checks a boxer against the floor and the ropes
     */
    void CollideBoxer(RPBoxBoxer* pBoxer);

private:
    /**
     * @brief Updates the big screen of the hall
     */
    void CalcScreen();
    /**
     * @brief Hides what is between the camera and the ring
     */
    void HideNear();

    inline void SetRopeVisible(bool visible);
    inline void SetCornerVisible(bool visible);
    inline void CollideRope(RPUtlCollider* pCollider);

public:
    f32 unk10;                         // at 0x10
    f32 unk14;                         // at 0x14
    RPGrpModel* mpModels[EModel_Max];  // at 0x18
    Rope* mpRopes[ROPE_MAX];           // at 0x38
    RPGrpHandle mHandles[2];           // at 0x48, by EType
    nw4r::math::VEC3 mCornerPos[CORNER_MAX]; // at 0x4C
    char unk7C[0x88 - 0x7C];
    EType mType;                       // at 0x88
    RPUtlCollider* mpFloor;            // at 0x8C
    RPUtlCollider* mpWalls[WALL_MAX];  // at 0x90
    RPGrpCaptureTexture* mpCapture;    // at 0xA4
    u8 mFlags;                         // at 0xA8
    RPBoxStateMgr<EScreen> mScreenMgr; // at 0xAC
    u8 mMovie;                         // at 0xCC
    f32 mMovieFrame;                   // at 0xD0
    char unkD4[0xD8 - 0xD4];

public:
    // NOTE: These classes come after the members because their vtables come
    // before the one of the state manager.
    /**
     * @brief Collider of the floor and the walls
     */
    class Collider : public RPUtlCollider {
    public:
        Collider(RPBoxField* pField, u8 kind)
            : mpField(pField), mKind(kind) {}
        virtual ~Collider() {} // at 0x8

        virtual void VF_0xC();   // at 0xC
        virtual void ClearHit(); // at 0x10
        virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                           f32 step); // at 0x1C

        void SetPlane(const nw4r::math::VEC3& rNormal) {
            mType = EType_Plane;
            GetPlaneNormal()->x = rNormal.x;
            GetPlaneNormal()->y = rNormal.y;
            GetPlaneNormal()->z = rNormal.z;

            if (!(mFlags & EFlag_FixedExtent)) {
                mExtent.x = mExtent.y = mExtent.z = 1e20f;
            }
        }

    private:
        RPBoxField* mpField; // at 0x60
        u8 mKind;            // at 0x64, 0 for the floor, 1 for the walls
    };

    /**
     * @brief Ropes on one side of the ring
     */
    class Rope : public IRPGrpModelCallback {
    public:
        //! Joints of the model
        static const int NODE_MAX = 9;
        //! Rope and shadow
        static const int MODEL_MAX = 2;

        /**
         * @brief Point of the rope
         */
        struct Node {
            nw4r::math::VEC3 pos;     // at 0x0
            nw4r::math::VEC3 vel;     // at 0xC
            nw4r::math::VEC3 pushMin; // at 0x18
            nw4r::math::VEC3 pushMax; // at 0x24

            Node() {
                ClearPush();
            }
            ~Node() {}

            void ClearPush() {
                pushMin.x = pushMin.y = pushMin.z = pushMax.x = pushMax.y =
                    pushMax.z = 0.0f;
            }
            void AddPush(const nw4r::math::VEC3& rPush) {
                f32 z = rPush.z;
                f32 y = rPush.y;
                f32 x = rPush.x;

                if (x < pushMin.x) {
                    pushMin.x = x;
                } else if (x > pushMax.x) {
                    pushMax.x = x;
                }

                if (y < pushMin.y) {
                    pushMin.y = y;
                } else if (y > pushMax.y) {
                    pushMax.y = y;
                }

                if (z < pushMin.z) {
                    pushMin.z = z;
                } else if (z > pushMax.z) {
                    pushMax.z = z;
                }
            }
            void GetPush(nw4r::math::VEC3* pPush) const {
                pPush->x = pushMin.x + pushMax.x;
                pPush->y = pushMin.y + pushMax.y;
                pPush->z = pushMin.z + pushMax.z;
            }
        };

    private:
        static void AddScaled(nw4r::math::VEC3* pOut,
                              const nw4r::math::VEC3* pVec, f32 scale) {
            pOut->x += pVec->x * scale;
            pOut->y += pVec->y * scale;
            pOut->z += pVec->z * scale;
        }

    public:
        Rope(u8 no);
        virtual ~Rope() {} // at 0x8

        virtual void EditWorldMtx(RPGrpModel* pModel); // at 0x14

        void Collide(RPUtlCollider* pCollider);
        void Calc();
        void Reset();
        void Update();

        void ApplyCollision() {
            nw4r::math::VEC3 up;
            nw4r::math::VEC3Cross(&up, &mAxis, &mNormal);

            for (int i = 1; i < NODE_MAX - 1; i++) {
                nw4r::math::VEC3 push;
                mNodes[i].GetPush(&push);

                if (nw4r::math::VEC3Len(&push) > 0.0f) {
                    nw4r::math::VEC3Add(&mNodes[i].pos, &mNodes[i].pos, &push);

                    f32 rate = -0.004f * RP_DEBUG_STUB_7::GetFrameStep();
                    push.x += up.x * rate;
                    push.y += up.y * rate;
                    push.z += up.z * rate;

                    AddScaled(&mNodes[i].vel, &push, 5.0f);
                }
            }
        }

        void SetVisible(bool visible) {
            for (int i = 0; i < MODEL_MAX; i++) {
                mpModels[i]->SetVisible(visible);
            }
        }
        void StoreReplay(u16 index) {
            for (int i = 0; i < MODEL_MAX; i++) {
                mpModels[i]->GetRecord()->SetRecord(index);
            }
        }
        void ApplyReplay(f32 index) {
            for (int i = 0; i < MODEL_MAX; i++) {
                mpModels[i]->GetRecord()->SetPlay(index);
            }
        }
        void AddModel() {
            for (int i = 0; i < MODEL_MAX; i++) {
                mpModels[i]->Calc();
                RP_DEBUG_STUB_7::AddModel(mpModels[i]);
            }
        }

    public:
        u8 mNo;                          // at 0x4
        RPGrpModel* mpModels[MODEL_MAX]; // at 0x8
        Node mNodes[NODE_MAX];           // at 0x10
        nw4r::math::VEC3 mAxis;          // at 0x1C0
        nw4r::math::VEC3 mNormal;        // at 0x1CC, away from the ring
    };
};

//! @}

#endif
