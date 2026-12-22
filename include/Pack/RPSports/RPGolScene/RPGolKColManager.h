#ifndef RP_SPORTS_GOL_KCOL_MANAGER_H
#define RP_SPORTS_GOL_KCOL_MANAGER_H
#include <Pack/types_pack.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Collision of the course
 */
class RPGolKColManager {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolKColManager* GetInstance() {
        return spInstance;
    }

    // TODO: not mapped yet

private:
    virtual ~RPGolKColManager(); // at 0x8

    char unk4[0x2A4 - 0x4]; // at 0x4

    static RPGolKColManager* spInstance;
};

//! @}

#endif
