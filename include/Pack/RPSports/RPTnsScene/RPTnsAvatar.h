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
 *
 * @details RPTnsMiiManager owns the avatars, and RPTnsPlayerManager gives one
 * of them to each player. The body, the head and the hand with the racket are
 * separate models. Each frame the avatar picks an animation for what the player
 * does, turns the head to the ball and moves the racket.
 *
 * All animations are made for a right-handed player. The body of a left-handed
 * one is mirrored.
 */
class RPTnsAvatar : public RPTnsAvatarBase {
public:
    /**
     * @brief Animations of the body, in the order they are registered
     *
     * @details The names follow the files. R and L are the sides of a
     * right-handed player. GetHandAnm swaps them for a left-handed one, because
     * the mirrored body turns every animation to the other side. The T versions
     * are the ones of a tired player, but WaitT2R and WaitT2L use the files of
     * Wait2R and Wait2L.
     */
    enum EAnm {
        EAnm_WaitR,
        EAnm_Wait2R, //!< Waits for a ball on the right side
        EAnm_Wait2L, //!< Waits for a ball on the left side
        EAnm_WalkR,
        EAnm_WalkBackR, //!< Walks right with the ball on the left side
        EAnm_WalkL,
        EAnm_WalkBackL, //!< Walks left with the ball on the right side
        EAnm_WaitTR,
        EAnm_WaitT2R,
        EAnm_WaitT2L,
        EAnm_WalkTR,
        EAnm_WalkBackTR,
        EAnm_WalkTL,
        EAnm_WalkBackTL,
        EAnm_Forehand,
        EAnm_ForehandSp, //!< Forehand for a ball that is far away
        EAnm_Backhand,
        EAnm_BackhandSp, //!< Backhand for a ball that is far away
        EAnm_Toss,
        EAnm_TossWait,
        EAnm_Serve,  //!< Serve that hits the ball high
        EAnm_Serve2, //!< Serve that hits the ball low, or misses it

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
        EMotion_TossWait, //!< After the toss, until the serve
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
        nw4r::math::VEC3 pos;    // at 0x0, on the court
        f32 height;              // at 0xC, below this it is on the ground
        nw4r::math::VEC3 offset; // at 0x10, from the joint
        u16 joint;               // at 0x1C
        BOOL isGround;           // at 0x20
    };

    /**
     * @brief Motion that is playing or fading out
     *
     * @details It mixes two animations at the same frame. The second one is for
     * example the tired version of the first. Only the newest motion advances
     * its frame.
     */
    struct Blend {
        int anm;              // at 0x0, EAnm
        int mixAnm;           // at 0x4, EAnm, the same as anm if not used
        f32 ratio;            // at 0x8, weight of anm against mixAnm
        RPTnsFrameCtrl frame; // at 0xC
        f32 weight;           // at 0x1C, against the older motions
        f32 speed;            // at 0x20, added to weight every frame
    };

public:
    RPTnsAvatar(const RPSysKokeshiGenInfo* pInfo, RPTnsPlayerData* pData);
    virtual ~RPTnsAvatar(); // at 0x8

    virtual void Reset();           // at 0xC
    virtual void Calc();            // at 0x18
    virtual void Entry();           // at 0x1C
    virtual void OnToss();          // at 0x20
    virtual void OnSwing(int type); // at 0x24
    virtual void OnSetPlayer();     // at 0x28

    void SetModel(RPGrpModel* pHead, RPGrpModel* pBody, RPGrpModel* pHand);
    void LoadResource(const RPSysKokeshiOverloadInfo* pInfo);

private:
    void CalcHead();
    void CalcRacket();
    void CalcMotion();
    void CalcBlend();
    void CalcGround();

    int GetHandAnm(int anm) const;
    void SetMotion(int motion, BOOL isForce);
    void GetMotionAnm(int motion, int* pAnm, int* pMixAnm) const;
    f32 GetServeWeight() const;

    RPTnsRacket* GetRacket() const {
        return mpRacket;
    }

public:
    RPSysKokeshi* mpKokeshi;            // at 0x48, NULL for a shade
    RPUtlModel* mpHead;                 // at 0x4C
    RPUtlModel* mpBody;                 // at 0x50
    RPUtlModel* mpHand;                 // at 0x54, the one with the racket
    f32 mHeadPitch;                     // at 0x58, in degrees
    f32 mHeadYaw;                       // at 0x5C, in degrees
    f32 mRacketBlend;                   // at 0x60, 0 is hand, 1 RPTnsSwing
    GroundPoint mGrounds[cGroundNum];   // at 0x64
    RPTnsPlayerData* mpData;            // at 0xAC
    RPSportsFaceChanger* mpFaceChanger; // at 0xB0, NULL for a shade
    f32 mRate;                          // at 0xB4, speed of the animations
    BOOL mIsDark;                       // at 0xB8, draws the player as a shade
    int mMotionTime;                    // at 0xBC, frames since the start
    u16 mRacketJoint;                   // at 0xC0
    u16 mHeadJoint;                     // at 0xC2
    f32 mPrevFrame;                     // at 0xC4, walk frame, -1 at the start
    RPSysEffect* mpSweats[cSweatNum];   // at 0xC8, weak and strong
    int mMotion;                        // at 0xD0, EMotion
    Blend mBlends[cBlendNum];           // at 0xD4, newest first
};

//! @}

#endif
