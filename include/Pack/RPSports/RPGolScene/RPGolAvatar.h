#ifndef RP_SPORTS_GOL_AVATAR_H
#define RP_SPORTS_GOL_AVATAR_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPKernel/RPSysKokeshi.h>
#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolEffect.h>

#include <nw4r/math.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolModel;
class RPSportsFaceChanger;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Body of a golf player, built from a Mii
 * @details RPGolPlayer owns it. The Mii gives the body, the head and the left
 * hand as separate models. Calc sets the pose of the body, and CalcModel places
 * the head, the hand and the club at its joints.
 *
 * The body blends six animations: the swing and the wait, each for a high, a
 * middle and a low posture. The player sets the frame of the swing.
 */
class RPGolAvatar : public RPGolDebugObject,
                    public RPSysKokeshi,
                    public IRPGrpModelCallback {
public:
    /**
     * @brief Slots of the blended animations
     * @details The animations of the putter have the same order. They come
     * EBlend_Max after those of the other clubs.
     */
    enum EBlend {
        EBlend_SwingH,
        EBlend_SwingM,
        EBlend_SwingL,
        EBlend_WaitH,
        EBlend_WaitM,
        EBlend_WaitL,

        EBlend_Max
    };

public:
    explicit RPGolAvatar(const RPSysKokeshiGenInfo* pGenInfo);
    virtual ~RPGolAvatar() {} // at 0x8

    virtual void EditWorldMtx(RPGrpModel* pModel); // at 0x14

    void LoadModel();
    void Calc(const RPGolPose& rPose, BOOL fade);
    void CalcModel(RPGolModel* pClub, BOOL mirror);

    void StartReadySe();
    void StartUnreadySe();

    void SetFootMtx(const nw4r::math::MTX34& rMtx);
    void SetSwingFrame(f32 frame);
    void SetBlendWeight(f32 high, f32 middle, f32 low);
    void ResetBlend();
    void SetReverseCulling(BOOL reverse);

    void SetStanceRate(f32 rate) {
        mStanceRate = rate;
    }

private:
    void SetDrawGroup(int group);
    void SetBlend(int slot, f32 weight);
    static int GetAnmOffset();

    RPGolModel* mpBody;                 // at 0xBC
    RPGolModel* mpHead;                 // at 0xC0
    RPGolModel* mpHand;                 // at 0xC4
    RPSportsFaceChanger* mpFaceChanger; // at 0xC8
    f32 mStanceRate;                    // at 0xCC, share of the wait animations
    nw4r::math::MTX34 mFootMtx;         // at 0xD0, rotation of both ankles

    // Joints of the body
    static u16 sWristL; // Never read
    static u16 sAnkleL;
    static u16 sAnkleR;
};

//! @}

#endif
