#ifndef RP_SPORTS_BSB_BATTING_2D_H
#define RP_SPORTS_BSB_BATTING_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLyt.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Shows the counters of the swing control training
 */
class RPBsbBatting2D : public RPUtlLyt {
public:
    RPBsbBatting2D();
    virtual ~RPBsbBatting2D(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual BOOL VF_0x18(); // at 0x18
    virtual void VF_0x24(); // at 0x24
    virtual void VF_0x28(); // at 0x28

    void StartIn();
    void StartOut();

    /**
     * @brief Changes the number of balls that are left, with an animation
     */
    void PlayBallNum(int num);
    /**
     * @brief Changes the number of hits, with an animation
     */
    void PlayHitNum(int num);

    void StartComboIn();
    void StartComboOut();
    /**
     * @brief Changes the number of hits in a row
     */
    void PlayCombo(int num);

    void SetBallNum(int num);
    void SetHitNum(int num);

private:
    // Animate a number (0x2C and 0x30) and the hits in a row (0x34)
    RPUtlObject* unk2C; // at 0x2C
    RPUtlObject* unk30; // at 0x30
    RPUtlObject* unk34; // at 0x34
    f32 unk38;          // at 0x38
};

//! @}

#endif
