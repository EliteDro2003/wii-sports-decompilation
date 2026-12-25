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
 * @brief Shows the result of a training game after a short time
 * @details RPBsbSequenceUchiwake owns it, but nothing puts it into the list of
 * objects. So the game never updates or draws it.
 */
class RPBsbResult2D : public RPUtlObject {
public:
    RPBsbResult2D();
    virtual ~RPBsbResult2D(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual BOOL OnUserDraw();     // at 0x1C
    virtual void OnExit();         // at 0x24

private:
    /**
     * @brief Values of mStep
     */
    enum EStep {
        EStep_Delay, //!< Waits for START_DELAY frames
        EStep_Show,  //!< Nothing ends this step
        EStep_Stop,  //!< Hides the result
        EStep_End,   //!< Waits for the end of the animations
    };

public:
    RPBsbLytResult* mpLyt; // at 0x14, set by the sequence

private:
    RPUtlLayoutSimpleInOut* mpLytSimple; // at 0x18, for another layout, NULL
    int mStep;                           // at 0x1C, EStep
    f32 mTimer;                          // at 0x20

    // Set to 0 and never read
    int unk24; // at 0x24
    int unk28; // at 0x28
    int unk2C; // at 0x2C
};

//! @}

#endif
