#ifndef RP_SPORTS_GOL_GLOBAL_H
#define RP_SPORTS_GOL_GLOBAL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Golf constants
 */
class RPGolGlobal : public RPGolDebugObject {
public:
    static const f32 STEP_TIME;     //!< Length of a ball step, in frames
    static const f32 MAX_POWER;     //!< Limit of the shot power
    static const f32 KCOL_DISTANCE; //!< Distance used by the collision checks

public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolGlobal* GetInstance() {
        return spInstance;
    }

    void LoadResource();

private:
    virtual ~RPGolGlobal(); // at 0x8

    static RPGolGlobal* spInstance;
};

//! @}

#endif
