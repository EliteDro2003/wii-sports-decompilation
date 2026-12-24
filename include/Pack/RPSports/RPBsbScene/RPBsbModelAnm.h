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
 * @brief Plays the joint animations of the body of a player
 * @details RPBsbAvatar owns it. RPGrpModelAnm does the work. This class adds a
 * speed for all animations, and it counts the frame a second time.
 */
class RPBsbModelAnm {
public:
    RPBsbModelAnm();
    virtual ~RPBsbModelAnm(); // at 0x8

    void SetModel(RPGrpModel* pModel);

    int GetJointIndex(const char* pName);

    void Calc(f32 rate);

    void Start(u16 idx, f32 frame);
    void StartBlend(u16 idx, f32 blend, f32 frame);
    void StartAuto(u16 idx, f32 blend, f32 frame);

    bool IsFinished() const;

    void SetRate(f32 rate) {
        mRate = rate;
    }

public:
    RPGrpModel* mpModel;  // at 0x4
    RPGrpModelAnm* mpAnm; // at 0x8
    f32 mRate;            // at 0xC, speed, 1 is normal
    f32 mFrame;           // at 0x10, stays at mFrameMax at the end
    f32 mFrameMax;        // at 0x14, number of frames of the animation
};

//! @}

#endif
