#ifndef RP_SPORTS_BOX_FIELD_H
#define RP_SPORTS_BOX_FIELD_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_6.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;
class RPBoxRope;
class RPGrpCaptureTexture;
class RPGrpModel;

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
    RPBoxRope* mpRopes[ROPE_MAX];      // at 0x38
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
};

//! @}

#endif
