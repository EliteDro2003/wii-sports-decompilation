#ifndef RP_SPORTS_GOL_KCOL_MANAGER_H
#define RP_SPORTS_GOL_KCOL_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolKCol.h>

//! @addtogroup rp_gol
//! @{

extern "C" {

// Empty function that the ball and the clubs call. Most likely a debug helper.
void fn_802AA6B0();
}

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Collision of the course
 */
class RPGolKColManager : public RPGolKCol {
public:
    //! Attributes of the prisms (the constructor names them in Japanese)
    enum EAttribute {
        EAttribute_None,
        EAttribute_Fairway,
        EAttribute_Rough,
        EAttribute_Bunker,
        EAttribute_OB,
        EAttribute_OB2,
        EAttribute_Green,
        EAttribute_Water,
        EAttribute_Forest,
        EAttribute_GreenEdge,
        EAttribute_CupSide,
        EAttribute_Cup,
        EAttribute_Cliff,
        EAttribute_Valley,
        EAttribute_Target,
        EAttribute_Tee,
        EAttribute_SandOB,
        EAttribute_Max
    };

    // Groups of attributes, one bit each. All names are guesses.
    static const u32 MASK_GROUND;    //!< Ground a player can stand on
    static const u32 MASK_BALL;      //!< Ground that stops the ball
    static const u32 MASK_BALL_MOVE; //!< Ground the ball moves on

public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolKColManager* GetInstance() {
        return spInstance;
    }

    RPGolKColManager();
    virtual ~RPGolKColManager(); // at 0x8

    /**
     * @brief Checks whether a bunker is close to the edge
     *
     * @param attr Attribute at the point
     * @return New attribute
     */
    u16 CheckBunker(const RPGolVec3& rPos, u16 attr);

private:
    static RPGolKColManager* spInstance;
};

//! @}

#endif
