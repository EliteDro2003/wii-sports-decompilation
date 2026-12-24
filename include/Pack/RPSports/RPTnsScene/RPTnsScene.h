#ifndef RP_SPORTS_TNS_SCENE_H
#define RP_SPORTS_TNS_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsMain;

/**
 * @brief Sports Pack Tennis scene
 *
 * @details It runs the matches, the training games and the fitness tests of
 * Tennis. RPTnsMain does the work: the scene creates it, calls it for each
 * event and deletes it at the end.
 */
class RPTnsScene : public RPSportsBaseScene {
public:
    virtual ~RPTnsScene(); // at 0x8

    virtual void pauseCallBack(bool enter) override; // at 0x40

    virtual void OnConfigure() override;    // at 0x5C
    virtual void OnLoadResource() override; // at 0x60
    virtual void OnReset() override;        // at 0x64
    virtual void OnCalculate() override;    // at 0x68
    virtual void OnUserDraw() override;     // at 0x6C
    virtual void OnDebugDraw() override;    // at 0x70
    virtual void OnExit() override;         // at 0x74

private:
    RPTnsMain* mpMain; // at 0x9C, the same as RPTnsMain::GetInstance()
};

//! @}

#endif
