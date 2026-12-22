#ifndef RP_SPORTS_TNS_AVATAR_H
#define RP_SPORTS_TNS_AVATAR_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsAvatarBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsFrameCtrl.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPGrpModel;
class RPSportsFaceChanger;
class RPSysEffect;
class RPSysKokeshi;
class RPSysKokeshiGenInfo;
class RPSysKokeshiOverloadInfo;
class RPTnsPlayerData;
class RPTnsRacket;
class RPUtlModel;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Body of a player, built from a Mii
 */
class RPTnsAvatar : public RPTnsAvatarBase {
public:
    /**
     * @brief Animations of the body, in the order they are registered
     *
     * @details The names follow the files. R and L are the hands of a
     * right-handed player: GetHandAnm swaps them for a left-handed one. The T
     * versions hold the racket back, ready to swing.
     */
    enum EAnm {
        EAnm_WaitR,
        EAnm_Wait2R,
        EAnm_Wait2L,
        EAnm_WalkR,
        EAnm_WalkBackR,
        EAnm_WalkL,
        EAnm_WalkBackL,
        EAnm_WaitTR,
        EAnm_WaitT2R,
        EAnm_WaitT2L,
        EAnm_WalkTR,
        EAnm_WalkBackTR,
        EAnm_WalkTL,
        EAnm_WalkBackTL,
        EAnm_Forehand,
        EAnm_ForehandSp,
        EAnm_Backhand,
        EAnm_BackhandSp,
        EAnm_Toss,
        EAnm_TossWait,
        EAnm_Serve,
        EAnm_Serve2,

        EAnm_Max
    };

    /**
     * @brief What the body is doing
     */
    enum EMotion {
        EMotion_Wait,
        EMotion_WalkR,
        EMotion_WalkL,
        EMotion_Forehand,
        EMotion_Backhand,
        EMotion_Toss,
        EMotion_TossWait,
        EMotion_Serve,
    };

    enum {
        cBlendNum = 4,
        cGroundNum = 2,
        cSweatNum = 2,
    };

private:
    /**
     * @brief Part of the body that makes smoke when it falls to the court
     */
    struct GroundPoint {
        nw4r::math::VEC3 pos;    // at 0x0
        f32 height;              // at 0xC, below this it is on the ground
        nw4r::math::VEC3 offset; // at 0x10, from the joint
        u16 joint;               // at 0x1C
        BOOL isGround;           // at 0x20
    };

    /**
     * @brief Motion that is playing or fading out
     */
    struct Blend {
        int anm;               // at 0x0
        int readyAnm;          // at 0x4
        f32 ratio;             // at 0x8, weight of anm against readyAnm
        RPTnsFrameCtrl frame;  // at 0xC
        f32 weight;            // at 0x1C
        f32 speed;             // at 0x20, added to weight every frame
    };

public:
    RPTnsAvatar(const RPSysKokeshiGenInfo* pInfo, RPTnsPlayerData* pData);
    virtual ~RPTnsAvatar(); // at 0x8

    virtual void Reset();           // at 0xC
    virtual void Calc();            // at 0x18
    virtual void Entry();           // at 0x1C
    virtual void VF_0x20();         // at 0x20
    virtual void OnSwing(int type); // at 0x24
    virtual void OnSetPlayer();     // at 0x28

    /**
     * @brief Sets the models of an avatar that has no Mii of its own
     */
    void SetModel(RPGrpModel* pHead, RPGrpModel* pBody, RPGrpModel* pHand);
    /**
     * @brief Loads the models, the animations and the effects
     */
    void LoadResource(const RPSysKokeshiOverloadInfo* pInfo);

private:
    /**
     * @brief Turns the head to the ball
     */
    void CalcHead();
    /**
     * @brief Moves the racket with the hand, or with the remote in a swing
     */
    void CalcRacket();
    /**
     * @brief Picks the next motion and advances the animations
     */
    void CalcMotion();
    /**
     * @brief Sets the blend weights of the body model
     */
    void CalcBlend();
    /**
     * @brief Makes smoke when the player falls to the court
     */
    void CalcGround();

    /**
     * @brief Gets the animation for the player's hand
     */
    int GetHandAnm(int anm) const;
    /**
     * @brief Starts a motion
     *
     * @param motion Motion (EMotion)
     * @param isForce Whether to start again if the animation is the same
     */
    void SetMotion(int motion, BOOL isForce);
    void GetMotionAnm(int motion, int* pAnm, int* pReadyAnm) const;
    f32 GetServeWeight() const;

    // TODO unk8 of RPTnsAvatarBase should have this type
    RPTnsRacket* GetRacket() const {
        return reinterpret_cast<RPTnsRacket*>(unk8);
    }

public:
    RPSysKokeshi* mpKokeshi;            // at 0x48
    RPUtlModel* mpHead;                 // at 0x4C
    RPUtlModel* mpBody;                 // at 0x50
    RPUtlModel* mpHand;                 // at 0x54, the one without the racket
    f32 mHeadPitch;                     // at 0x58, in degrees
    f32 mHeadYaw;                       // at 0x5C, in degrees
    f32 mRacketBlend;                   // at 0x60, 0 for the hand, 1 for the remote
    GroundPoint mGrounds[cGroundNum];   // at 0x64
    RPTnsPlayerData* mpData;            // at 0xAC
    RPSportsFaceChanger* mpFaceChanger; // at 0xB0
    f32 mRate;                          // at 0xB4, speed of the animations
    BOOL mIsDark;                       // at 0xB8, draws the player as a shade
    int mMotionTime;                    // at 0xBC
    u16 mRacketJoint;                   // at 0xC0
    u16 mHeadJoint;                     // at 0xC2
    f32 mPrevFrame;                     // at 0xC4
    RPSysEffect* mpSweats[cSweatNum];   // at 0xC8
    int mMotion;                        // at 0xD0
    Blend mBlends[cBlendNum];           // at 0xD4, newest first
};

//! @}

#endif
