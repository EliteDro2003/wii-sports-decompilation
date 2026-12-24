#ifndef RP_SPORTS_GOL_KCOL_MANAGER_H
#define RP_SPORTS_GOL_KCOL_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolKCol.h>

//! @addtogroup rp_gol
//! @{

extern "C" {

void fn_802AA6B0();
}

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Collision of the course, with the attributes of the ground
 * @details The ball, the player, the cameras and others ask this singleton for
 * the ground. RPGolFieldManager loads the collision file of the course into
 * it. The search functions are in RPGolKCol.
 */
class RPGolKColManager : public RPGolKCol {
public:
    //! Attributes of the prisms (the constructor names them in Japanese)
    enum EAttribute {
        EAttribute_None,
        EAttribute_Fairway,
        EAttribute_Rough,
        EAttribute_Bunker,
        EAttribute_OB,  //!< Out of bounds
        EAttribute_OB2, //!< Out of bounds, also for a ball in the air
        EAttribute_Green,
        EAttribute_Water,
        EAttribute_Forest,
        EAttribute_GreenEdge,
        EAttribute_CupSide, //!< Rim or wall of the hole (RPGolKCol::TestCup)
        EAttribute_Cup,     //!< Bottom of the hole (RPGolKCol::TestCup)
        EAttribute_Cliff,
        EAttribute_Valley,
        EAttribute_Target, //!< A target, set by RPGolBall::HitGround
        EAttribute_Tee,
        EAttribute_SandOB, //!< Sand that is out of bounds
        EAttribute_Max
    };

    // Groups of attributes, one bit each. All names are guesses.
    static const u32 MASK_GROUND;    //!< Ground for the stance of a player
    static const u32 MASK_BALL_REST; //!< Ground on which the ball can stop
    static const u32 MASK_BALL_HIT;  //!< Ground that holds up the ball

public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolKColManager* GetInstance() {
        return spInstance;
    }

    RPGolKColManager();
    virtual ~RPGolKColManager(); // at 0x8

    u16 CheckBunker(const RPGolVec3& rPos, u16 attr);

private:
    static RPGolKColManager* spInstance;
};

//! @}

#endif
