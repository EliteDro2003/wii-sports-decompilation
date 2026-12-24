#ifndef RP_SPORTS_BSB_MAIN_H
#define RP_SPORTS_BSB_MAIN_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlObject.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbCameraData;
class RPBsbConfig;
class RPBsbGameText2D;
class RPBsbSequenceManager;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Root of the game objects of Baseball
 * @details RPBsbScene owns it. It creates the settings (RPBsbConfig), the
 * camera data of the two views, the texts and the sequence manager. In its
 * first update it puts the last two into the list of objects, and they do the
 * rest.
 */
class RPBsbMain : public RPUtlObject {
public:
    RPBsbMain();
    virtual ~RPBsbMain(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual BOOL OnDebugDraw();    // at 0x20
    virtual void OnExit();         // at 0x24

private:
    void InitConfig(RPBsbConfig* pConfig);

private:
    enum { cViewNum = 2 };

    /**
     * @brief Values of mStep
     */
    enum EStep {
        EStep_Insert, //!< Puts the other objects into the list
        EStep_Run,
    };

    int mStep;                               // at 0x14, EStep
    RPBsbConfig* mpConfig;                   // at 0x18
    void* unk1C;                             // at 0x1C, NULL and never read
    RPBsbCameraData* mpCameraData[cViewNum]; // at 0x20
    RPBsbGameText2D* mpGameText;             // at 0x28
    RPBsbSequenceManager* mpSequenceManager; // at 0x2C
    RPUtlObject* unk30;                      // at 0x30, NULL, never created
};

//! @}

#endif
