#ifndef RP_SPORTS_COMMON_TITLE_BG_MODEL_H
#define RP_SPORTS_COMMON_TITLE_BG_MODEL_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlModel.h>

//! @addtogroup rp_sports
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Background model of the Wii Sports title screen
 * @details Plays the intro animations of "sp_titleBG_00", then loops
 * "sp_titleBG_01".
 */
class RPSportsTitleBgModel : public RPUtlModel {
public:
    RPSportsTitleBgModel();
    virtual ~RPSportsTitleBgModel(); // at 0x8

    /**
     * @brief Loads the model and its animations
     */
    void loadResource();

    /**
     * @brief Rewinds and stops the intro animations
     */
    void initAnm();

    /**
     * @brief Switches to the loop animations once the intro ends, then
     * updates the model
     */
    void calc();

    /**
     * @brief Starts the intro animations
     */
    void startAnm();

    /**
     * @brief Tests whether the intro has reached its end
     */
    bool isAnmEnd();

private:
    s32 mState; // at 0x44
};

//! @}

#endif
