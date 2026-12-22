#ifndef RP_SPORTS_COMMON_PHYSICAL_RESULT_SCENE_H
#define RP_SPORTS_COMMON_PHYSICAL_RESULT_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem/RPSysScene.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPGrpScreen;
class RPSportsLytPhysicalResult;
class RPSportsMenuBgModel;
class RPSysLayout;
class RPSysLytResAccessor;

// NOTE: Only the class name is official. The member names are guesses.

/**
 * @brief Sports Pack Wii Fitness results scene
 */
class RPSportsPhysicalResultScene : public RPSysScene {
public:
    virtual ~RPSportsPhysicalResultScene(); // at 0x8

    virtual void UserDraw(); // at 0x5C

    virtual void Configure();    // at 0x44
    virtual void LoadResource(); // at 0x48
    virtual void Reset();        // at 0x4C
    virtual void Calculate();    // at 0x50
    virtual void Exit();         // at 0x54

    /**
     * @brief Accesses the current scene
     */
    static RPSportsPhysicalResultScene* instance() {
        return spInstance;
    }

private:
    //! Results layout
    RPSportsLytPhysicalResult* mpResultLyt; // at 0x44
    //! Screen of the background and the results
    RPGrpScreen* mpScreen; // at 0x48
    //! Layout resource accessor
    RPSysLytResAccessor* mpResAccessor; // at 0x4C
    //! Menu background model
    RPSportsMenuBgModel* mpBgModel; // at 0x50
    //! Menu background layout
    RPSysLayout* mpBgLayout; // at 0x54

    //! Current scene
    static RPSportsPhysicalResultScene* spInstance;
};

//! @}

#endif
