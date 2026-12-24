#ifndef RP_SPORTS_BSB_SCENE_H
#define RP_SPORTS_BSB_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbFxSetter;
class RPBsbMain;
class RPUtlObject;

/**
 * @brief Sports Pack Baseball scene
 * @details RPSportsBaseScene calls the On functions. This class only connects
 * the parts: RPBsbDrawManager has the cameras and the views, RPBsbMain has the
 * game. These two, the RPBsbSequenceManager, the cameras and the layouts are in
 * one list of RPUtlObject. The scene updates and draws the list.
 */
class RPBsbScene : public RPSportsBaseScene {
public:
    /**
     * @brief Destructor
     */
    virtual ~RPBsbScene(); // at 0x8

    virtual void OnConfigure();    // at 0x5C
    virtual void OnLoadResource(); // at 0x60
    virtual void OnReset();        // at 0x64
    virtual void OnCalculate();    // at 0x68
    virtual void OnUserDraw();     // at 0x6C
    virtual void OnDebugDraw();    // at 0x70
    virtual void OnExit();         // at 0x74

private:
    // NOTE: The member names are guesses
    RPUtlObject* mpRootObject; // at 0x9C, head of the list
    RPBsbMain* mpMain;         // at 0xA0
    RPBsbFxSetter* mpFxSetter; // at 0xA4
};

//! @}

#endif
