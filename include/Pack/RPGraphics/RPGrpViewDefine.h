#ifndef RP_GRAPHICS_VIEW_DEFINE_H
#define RP_GRAPHICS_VIEW_DEFINE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_graphics
//! @{

namespace RPGrpViewDefine {

/**
 * @brief IDs of the system views, the last ones below RPGrpRenderer::MAX_VIEW
 */
enum EViewID {
    cViewID_System2D = 29,
    cViewID_System3D = 30,
    cViewID_HomeMenu = 31,
};

} // namespace RPGrpViewDefine

//! @}

#endif
