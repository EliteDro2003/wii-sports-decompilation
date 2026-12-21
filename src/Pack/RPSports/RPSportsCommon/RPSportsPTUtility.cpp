#include <Pack/types_pack.h>

// NOTE: The original names of these functions are unknown. Callers
// (RPSportsPTMenuBgModel, RPPartyMenuBgModel) declare them extern "C".

//! Number of party games
#define PT_GAME_NUM 9

extern "C" s32 fn_801E7118(s32 game);
extern "C" s32 fn_801E718C(s32 slot);

/**
 * @brief Gets the party game in a menu slot
 *
 * @param slot Menu slot
 * @return Party game index, or PT_GAME_NUM for none
 */
s32 fn_801E718C(s32 slot) {
    if (slot == -1) {
        return PT_GAME_NUM;
    }

    for (s32 i = 0; i < PT_GAME_NUM; i++) {
        if (fn_801E7118(i) == slot) {
            return i;
        }
    }

    return PT_GAME_NUM;
}

/**
 * @brief Gets the menu slot of a party game
 *
 * @param game Party game index
 * @return Menu slot, or -1 for none
 */
s32 fn_801E7118(s32 game) {
    if (game == PT_GAME_NUM) {
        return -1;
    }

    s32 slots[PT_GAME_NUM] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
    return slots[game];
}
