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
 */
class RPGolAvatar : public RPGolDebugObject,
                    public RPSysKokeshi,
                    public IRPGrpModelCallback {
public:
    /**
     * @brief Slots of the blended animations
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

    /**
     * @brief Turns the feet
     */
    virtual void EditWorldMtx(RPGrpModel* pModel); // at 0x14

    void LoadModel();
    /**
     * @brief Updates the pose and the draw group
     *
     * @param rPose Orientation and position of the body
     * @param fade Whether to make the body translucent
     */
    void Calc(const RPGolPose& rPose, BOOL fade);
    /**
     * @brief Updates the models, and puts the club into the hand
     *
     * @param pClub Model of the club
     * @param mirror Whether the models are mirrored (left-handed player)
     */
    void CalcModel(RPGolModel* pClub, BOOL mirror);

    /**
     * @brief Starts the sound of a player that gets ready
     */
    void StartReadySe();
    /**
     * @brief Starts the sound of a player that is no longer ready
     */
    void StartUnreadySe();

    /**
     * @brief Sets the rotation of the feet
     */
    void SetFootMtx(const nw4r::math::MTX34& rMtx);
    /**
     * @brief Sets the frame of the swing animations of the current club
     */
    void SetSwingFrame(f32 frame);
    /**
     * @brief Blends the animations for a high, middle and low posture
     */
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
    nw4r::math::MTX34 mFootMtx;         // at 0xD0

    static u16 sWristL;
    static u16 sAnkleL;
    static u16 sAnkleR;
};

//! @}

#endif
