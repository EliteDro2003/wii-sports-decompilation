#ifndef RP_SPORTS_BSB_MODEL_ANM_H
#define RP_SPORTS_BSB_MODEL_ANM_H
#include <Pack/types_pack.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPGrpModel;
class RPGrpModelAnm;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Joint animation player for a model
 */
class RPBsbModelAnm {
public:
    RPBsbModelAnm();
    virtual ~RPBsbModelAnm(); // at 0x8

    void SetModel(RPGrpModel* pModel);

    /**
     * @brief Gets the index of a joint of the model
     *
     * @param pName Joint name
     */
    int GetJointIndex(const char* pName);

    /**
     * @brief Updates the frame
     *
     * @param rate Frames to advance
     */
    void Calc(f32 rate);

    /**
     * @brief Starts an animation without blending
     */
    void Start(u16 idx, f32 frame);
    /**
     * @brief Starts an animation and blends it with the current one
     *
     * @param idx Animation index
     * @param blend Length of the blend
     * @param frame First frame
     */
    void StartBlend(u16 idx, f32 blend, f32 frame);
    /**
     * @brief Starts an animation and blends only if one is playing
     */
    void StartAuto(u16 idx, f32 blend, f32 frame);

    bool IsFinished() const;

    void SetRate(f32 rate) {
        mRate = rate;
    }

public:
    RPGrpModel* mpModel;  // at 0x4
    RPGrpModelAnm* mpAnm; // at 0x8
    f32 mRate;            // at 0xC
    f32 mFrame;           // at 0x10
    f32 mFrameMax;        // at 0x14
};

//! @}

#endif
