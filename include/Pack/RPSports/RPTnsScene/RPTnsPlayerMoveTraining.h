#ifndef RP_SPORTS_TNS_PLAYER_MOVE_TRAINING_H
#define RP_SPORTS_TNS_PLAYER_MOVE_TRAINING_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveWalkBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Movement of the player in the training games with a trainer: Returning
 * Balls (Renzoku) and Timing Your Swing (Neraiuchi)
 *
 * @details RPTnsPlayerManager has one for each player, but only player 0 uses
 * it. In Returning Balls the player changes between the baseline and the net
 * (see RPTnsRuleRenzoku).
 */
class RPTnsPlayerMoveTraining : public RPTnsPlayerMoveWalkBase {
public:
    enum { cStateNum = 4 };

    /**
     * @brief Index of sPlaces
     */
    enum EPlace {
        EPlace_Renzoku,
        EPlace_Neraiuchi,

        EPlace_Max
    };

    /**
     * @brief Positions of a training
     */
    struct Place {
        nw4r::math::VEC3 start; // at 0x0
        nw4r::math::VEC3 front; // at 0xC, for a player at the net
    };

public:
    RPTnsPlayerMoveTraining();
    virtual ~RPTnsPlayerMoveTraining() {} // at 0x8

    virtual void OnReset();                     // at 0xC
    virtual void OnStartPoint();                // at 0x1C
    virtual void OnEnemyShot(RPTnsBall* pBall); // at 0x20
    virtual void SaveState();                   // at 0x2C
    virtual void LoadState();                   // at 0x30
    virtual void CalcWalkSpeed();               // at 0x48
    virtual void StartReturn();                 // at 0x4C

    void Return();

public:
    static Place sPlaces[EPlace_Max];
    /**
     * @brief Positions of the current training, set by its sequence
     */
    static const Place* spPlace;

private:
    // Room for cStateNum copies of this object, but only the first one is used
    u8* mpState; // at 0x358
};

//! @}

#endif
