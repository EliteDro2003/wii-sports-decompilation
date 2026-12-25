#ifndef RP_SPORTS_COMMON_PHYSICAL_PREVIEW_SCENE_H
#define RP_SPORTS_COMMON_PHYSICAL_PREVIEW_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem/RPSysScene.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPGrpScreen;
class RPSportsLytPhysicalExplain;
class RPSportsMenuBgModel;
class RPSysLayout;
class RPSysSystemWinMgr;

// NOTE: Only the class name is official. The member names are guesses.

/**
 * @brief Sports Pack Wii Fitness game preview scene
 * (RPSportsPhysicalExplainScene.cpp)
 */
class RPSportsPhysicalPreviewScene : public RPSysScene {
public:
    virtual ~RPSportsPhysicalPreviewScene(); // at 0x8

    virtual void UserDraw(); // at 0x5C

    virtual void Configure();    // at 0x44
    virtual void LoadResource(); // at 0x48
    virtual void Reset();        // at 0x4C
    virtual void Calculate();    // at 0x50
    virtual void Exit();         // at 0x54

private:
    /**
     * @brief Scene state
     * @details The scene stays in EState_Explain. Nothing sets states 2 to 5,
     * so it does not reach EState_ChangeScene either.
     */
    enum EState {
        EState_Explain = 1, //!< Showing the explanation
        EState_2,           //!< Goes on to EState_ChangeScene (not used)
        EState_3,           //!< Does nothing (not used)
        EState_4,           //!< Does nothing (not used)
        EState_5,           //!< Does nothing (not used)
        EState_ChangeScene, //!< Changing to the sport's scene (not used)
    };

private:
    /**
     * @brief Gets the index of the current event's explanation
     */
    int GetEventIndex();

private:
    //! Number of the current event, starting from one
    s32 mEventNo; // at 0x44
    //! Explanation layout
    RPSportsLytPhysicalExplain* mpExplainLyt; // at 0x48
    //! Screen of the background and the explanation
    RPGrpScreen* mpScreen; // at 0x4C
    //! Scene state
    s32 mState; // at 0x50
    //! System window
    RPSysSystemWinMgr* mpSystemWinMgr; // at 0x54
    //! Menu background model
    RPSportsMenuBgModel* mpBgModel; // at 0x58
    //! Menu background layout
    RPSysLayout* mpBgLayout; // at 0x5C
};

//! @}

#endif
