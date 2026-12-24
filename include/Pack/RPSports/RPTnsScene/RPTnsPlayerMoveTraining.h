#ifndef RP_SPORTS_TNS_PLAYER_MOVE_TRAINING_H
#define RP_SPORTS_TNS_PLAYER_MOVE_TRAINING_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveWalkBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Movement of the player in the trainings on a court
 */
class RPTnsPlayerMoveTraining : public RPTnsPlayerMoveWalkBase {
public:
    enum { cStateNum = 4 };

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
        nw4r::math::VEC3 front; // at 0xC, second player, near the net
    };

public:
    RPTnsPlayerMoveTraining();
    virtual ~RPTnsPlayerMoveTraining() {} // at 0x8

    virtual void OnReset();                     // at 0xC
    virtual void OnStartPoint();                // at 0x1C
    virtual void OnEnemyShot(RPTnsBall* pBall); // at 0x20
    /**
     * @brief Saves the state of this object
     */
    virtual void SaveState(); // at 0x2C
    /**
     * @brief Loads the state of this object
     */
    virtual void LoadState();     // at 0x30
    virtual void CalcWalkSpeed(); // at 0x48
    virtual void VF_0x4C();       // at 0x4C

    /**
     * @brief Walks back to the waiting position
     */
    void Return();

public:
    static Place sPlaces[EPlace_Max];
    /**
     * @brief Positions of the current training, set by its sequence
     */
    static const Place* spPlace;

private:
    u8* mpState; // at 0x358, room for cStateNum copies of this object
};

//! @}

#endif
