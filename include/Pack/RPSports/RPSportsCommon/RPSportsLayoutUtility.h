#ifndef RP_SPORTS_COMMON_LAYOUT_UTILITY_H
#define RP_SPORTS_COMMON_LAYOUT_UTILITY_H
#include <Pack/types_pack.h>

#include <egg/math.h>

#include <nw4r/lyt.h>
#include <nw4r/math.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief Layout position helpers
 * (RPSportsLayoutUtility.cpp)
 */
class RPSportsLayoutUtility {
public:
    /**
     * @brief Gets the center of a pane in screen coordinates
     *
     * @param pPane Pane
     */
    static nw4r::math::VEC2 GetPaneCenter(const nw4r::lyt::Pane* pPane);

    /**
     * @brief Divides a screen position by half the screen size
     *
     * @param pos Position in pixels from the screen center
     */
    static EGG::Vector2f ToScreenRatio(EGG::Vector2f pos);
};

//! @}

#endif
