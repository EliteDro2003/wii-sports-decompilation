#ifndef RP_SPORTS_GOL_CLUB_MANAGER_H
#define RP_SPORTS_GOL_CLUB_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the clubs of every player
 */
class RPGolClubManager : public RPGolDebugObject {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolClubManager* GetInstance() {
        return spInstance;
    }

    void LoadResource();
    void Reset();
    void SetupShot();

private:
    virtual ~RPGolClubManager(); // at 0x8

    // TODO: not mapped yet
    char unk4[0x1878 - 0x4]; // at 0x4

    static RPGolClubManager* spInstance;
};

//! @}

#endif
