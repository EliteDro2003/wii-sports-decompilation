#ifndef RP_SPORTS_BSB_RESULT_2D_H
#define RP_SPORTS_BSB_RESULT_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlObject.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbLytResult;
class RPUtlLayoutSimpleInOut;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Shows the result of a game
 */
class RPBsbResult2D : public RPUtlObject {
public:
    RPBsbResult2D();
    virtual ~RPBsbResult2D(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual BOOL VF_0x18(); // at 0x18
    virtual BOOL VF_0x1C(); // at 0x1C
    virtual void VF_0x24(); // at 0x24

public:
    RPBsbLytResult* mpLyt; // at 0x14

private:
    RPUtlLayoutSimpleInOut* mpLytSimple; // at 0x18
    int mStep;                           // at 0x1C
    f32 mTimer;                          // at 0x20
    int unk24; // at 0x24
    int unk28; // at 0x28
    int unk2C; // at 0x2C
};

//! @}

#endif
