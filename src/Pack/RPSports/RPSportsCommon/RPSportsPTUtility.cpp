#include <Pack/types_pack.h>

// Order of the party games (Wii Play) in their menu. RPSportsPTMenuBgModel uses
// it. In Wii Sports the slot of a game is its index.
//
// NOTE: The names of these functions are guesses, and so is the meaning of the
// slot.

//! Number of party games, also stands for "no game"
#define PT_GAME_NUM 9

extern "C" s32 RPSportsPTUtilityGetSlot(s32 game);
extern "C" s32 RPSportsPTUtilityGetGame(s32 slot);

/**
 * @brief Gets the party game in a menu slot
 *
 * @param slot Menu slot (-1 for none)
 * @return Party game index, or PT_GAME_NUM for none
 */
s32 RPSportsPTUtilityGetGame(s32 slot) {
    if (slot == -1) {
        return PT_GAME_NUM;
    }

    for (s32 i = 0; i < PT_GAME_NUM; i++) {
        if (RPSportsPTUtilityGetSlot(i) == slot) {
            return i;
        }
    }

    return PT_GAME_NUM;
}

/**
 * @brief Gets the menu slot of a party game
 *
 * @param game Party game index (PT_GAME_NUM for none)
 * @return Menu slot, or -1 for none
 */
s32 RPSportsPTUtilityGetSlot(s32 game) {
    if (game == PT_GAME_NUM) {
        return -1;
    }

    s32 slots[PT_GAME_NUM] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
    return slots[game];
}
