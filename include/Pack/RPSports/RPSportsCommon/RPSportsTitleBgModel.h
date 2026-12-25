#ifndef RP_SPORTS_COMMON_TITLE_BG_MODEL_H
#define RP_SPORTS_COMMON_TITLE_BG_MODEL_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlModel.h>

//! @addtogroup rp_sports
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Background model of the Wii Sports title screen
 * @details It plays the animations "sp_titleBG_00" once (3119 frames), then
 * loops "sp_titleBG_01" (2400 frames).
 */
class RPSportsTitleBgModel : public RPUtlModel {
public:
    RPSportsTitleBgModel();
    virtual ~RPSportsTitleBgModel(); // at 0x8

    void loadResource();
    void initAnm();
    void calc();
    void startAnm();
    bool isAnmEnd();

private:
    //! Animation that plays: 0 for the first one, 1 for the loop
    s32 mState; // at 0x44
};

//! @}

#endif
