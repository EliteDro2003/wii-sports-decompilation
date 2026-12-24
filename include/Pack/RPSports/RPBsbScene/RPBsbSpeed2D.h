#ifndef RP_SPORTS_BSB_SPEED_2D_H
#define RP_SPORTS_BSB_SPEED_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlObject.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbLytCommon;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Shows the speed of a pitch
 */
class RPBsbSpeed2D : public RPUtlObject {
public:
    RPBsbSpeed2D();
    virtual ~RPBsbSpeed2D(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual BOOL OnUserDraw();     // at 0x1C
    virtual void OnExit();         // at 0x24

    /**
     * @brief Shows the speed and the name of a pitch
     *
     * @param speed Ball speed (meters per frame)
     * @param type Pitch type
     */
    void Show(f32 speed, int type);

public:
    RPBsbLytCommon* mpLyt; // at 0x14

private:
    int mStep;     // at 0x18
    int mTimer;    // at 0x1C
    f32 mAlpha;    // at 0x20
    int mSpeed;    // at 0x24
    int mType;     // at 0x28
    bool mIsFast;  // at 0x2C
};

//! @}

#endif
