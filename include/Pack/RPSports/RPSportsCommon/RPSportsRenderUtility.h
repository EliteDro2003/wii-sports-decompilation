#ifndef RP_SPORTS_COMMON_RENDER_UTILITY_H
#define RP_SPORTS_COMMON_RENDER_UTILITY_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

/**
 * @brief Renderer queries that the sports scenes share
 * @details Only the class name is official (from the unit name).
 */
class RPSportsRenderUtility {
public:
    /**
     * @brief Gets the renderer's current draw pass
     */
    static s32 GetDrawPass();

    /**
     * @brief Gets the renderer's current view
     */
    static u8 GetCurrentViewID();
};

//! @}

#endif
